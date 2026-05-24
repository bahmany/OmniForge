#include "tools/SystemTools.h"

#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <shellapi.h>

#include <array>
#include <string>

namespace omniforge {

static bool isCommandInjectionRisky(const std::string& cmd) {
    // Reject commands with shell metacharacters that could enable injection
    const std::string risky = "&|<>;`$()";
    for (char c : risky) {
        if (cmd.find(c) != std::string::npos) return true;
    }
    return false;
}

static std::string escapeCmdArg(const std::string& arg) {
    // Escape the argument for cmd.exe by wrapping in quotes and doubling internal quotes
    if (arg.find_first_of(" \t\"&|<>;`~!%^*()[]{}\\'") == std::string::npos)
        return arg;
    std::string out = "\"";
    for (char c : arg) {
        if (c == '"') out += "\\\"";
        else out += c;
    }
    out += '"';
    return out;
}

static ToolResult runCaptured(const std::string& command) {
    if (isCommandInjectionRisky(command)) {
        return ToolResult::failure(
            "Command rejected: contains shell metacharacters (&|<>;`$()). "
            "Use separate 'program' and 'args' parameters if supported.");
    }

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE rd = nullptr, wr = nullptr;
    if (!CreatePipe(&rd, &wr, &sa, 0))
        return ToolResult::failure("CreatePipe failed");
    SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOA si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = wr;
    si.hStdError = wr;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    PROCESS_INFORMATION pi{};
    // Wrap command in quotes so cmd.exe treats it as a single argument
    std::string cmd = "cmd.exe /c \"" + command + "\"";
    std::vector<char> mutableCmd(cmd.begin(), cmd.end());
    mutableCmd.push_back('\0');

    BOOL ok = CreateProcessA(nullptr, mutableCmd.data(), nullptr, nullptr, TRUE,
                             CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
    CloseHandle(wr);
    if (!ok) {
        CloseHandle(rd);
        return ToolResult::failure("CreateProcess failed: " +
                                   std::to_string(GetLastError()));
    }

    std::string out;
    std::array<char, 4096> buf{};
    DWORD n = 0;
    while (ReadFile(rd, buf.data(), (DWORD)buf.size(), &n, nullptr) && n > 0) {
        out.append(buf.data(), n);
        if (out.size() > 256 * 1024) { out += "\n...truncated...\n"; break; }
    }
    CloseHandle(rd);

    WaitForSingleObject(pi.hProcess, 120000);
    DWORD code = 0;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    out += "\n[exit code " + std::to_string(code) + "]";
    return {code == 0, out};
}

static ToolResult runElevated(const std::string& command) {
    std::string params = "/c " + command;
    SHELLEXECUTEINFOA sei{};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS;
    sei.lpVerb = "runas";
    sei.lpFile = "cmd.exe";
    sei.lpParameters = params.c_str();
    sei.nShow = SW_HIDE;
    if (!ShellExecuteExA(&sei))
        return ToolResult::failure("ShellExecuteEx(runas) failed: " +
                                   std::to_string(GetLastError()));
    if (sei.hProcess) {
        WaitForSingleObject(sei.hProcess, 120000);
        DWORD code = 0;
        GetExitCodeProcess(sei.hProcess, &code);
        CloseHandle(sei.hProcess);
        return ToolResult::success("elevated command finished, exit " +
                                   std::to_string(code));
    }
    return ToolResult::success("elevated command launched");
}

ToolResult ExecuteTool::execute(const nlohmann::json& p) {
    if (!p.contains("command")) return ToolResult::failure("missing 'command'");
    std::string cmd = p["command"].get<std::string>();
    return admin_ ? runElevated(cmd) : runCaptured(cmd);
}

// Query working set (RAM) and user-mode CPU time for one PID.
static void queryProcessStats(DWORD pid, SIZE_T& wsMB, double& cpuSec) {
    wsMB = 0; cpuSec = 0.0;
    HANDLE h = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
    if (!h) return;
    PROCESS_MEMORY_COUNTERS pmc{};
    pmc.cb = sizeof(pmc);
    if (GetProcessMemoryInfo(h, &pmc, sizeof(pmc)))
        wsMB = pmc.WorkingSetSize / (1024 * 1024);
    FILETIME ct, et, kt, ut;
    if (GetProcessTimes(h, &ct, &et, &kt, &ut)) {
        ULARGE_INTEGER u; u.LowPart = ut.dwLowDateTime; u.HighPart = ut.dwHighDateTime;
        cpuSec = u.QuadPart / 1e7;
    }
    CloseHandle(h);
}

ToolResult ListProcessesTool::execute(const nlohmann::json&) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE)
        return ToolResult::failure("snapshot failed");
    PROCESSENTRY32 pe{};
    pe.dwSize = sizeof(pe);
    // Header
    std::string out = "   PID  RAM(MB)  CPU(s)   Name\n";
    out            += "------  -------  -------  ----------------------------\n";
    if (Process32First(snap, &pe)) {
        do {
            SIZE_T wsMB = 0; double cpuSec = 0.0;
            queryProcessStats(pe.th32ProcessID, wsMB, cpuSec);
            char line[256];
            wsprintfA(line, "%6lu  %7zu  %7.1f  %s\n",
                      pe.th32ProcessID, wsMB, (float)cpuSec, pe.szExeFile);
            out += line;
        } while (Process32Next(snap, &pe));
    }
    CloseHandle(snap);
    return ToolResult::success(out);
}

// Validate PID exists in the current process snapshot before termination.
static bool pidExists(DWORD pid) {
    if (pid == 0 || pid == 4) return false; // System Idle / System
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32 pe{};
    pe.dwSize = sizeof(pe);
    bool found = false;
    if (Process32First(snap, &pe)) {
        do {
            if (pe.th32ProcessID == pid) { found = true; break; }
        } while (Process32Next(snap, &pe));
    }
    CloseHandle(snap);
    return found;
}

ToolResult KillProcessTool::execute(const nlohmann::json& p) {
    if (!p.contains("pid")) return ToolResult::failure("missing 'pid'");
    DWORD pid = 0;
    try {
        pid = p["pid"].get<uint32_t>();
    } catch (...) {
        return ToolResult::failure("'pid' must be a positive integer");
    }
    if (pid == 0) return ToolResult::failure("cannot terminate PID 0 (System Idle)");
    if (pid == 4) return ToolResult::failure("cannot terminate PID 4 (System)");
    if (!pidExists(pid))
        return ToolResult::failure("PID " + std::to_string(pid) + " not found in process list");

    HANDLE h = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
    if (!h) return ToolResult::failure("OpenProcess failed: " +
                                       std::to_string(GetLastError()));
    BOOL ok = TerminateProcess(h, 1);
    CloseHandle(h);
    return ok ? ToolResult::success("terminated " + std::to_string(pid))
              : ToolResult::failure("TerminateProcess failed");
}

std::string hostStateSummary() {
    MEMORYSTATUSEX ms{};
    ms.dwLength = sizeof(ms);
    GlobalMemoryStatusEx(&ms);
    SYSTEM_INFO si{};
    GetSystemInfo(&si);
    char buf[256];
    wsprintfA(buf,
              "Host: %lu logical CPUs, RAM %llu MB total / %llu MB free (%lu%% used)",
              si.dwNumberOfProcessors,
              (unsigned long long)(ms.ullTotalPhys / (1024 * 1024)),
              (unsigned long long)(ms.ullAvailPhys / (1024 * 1024)),
              ms.dwMemoryLoad);
    return buf;
}

} // namespace omniforge
