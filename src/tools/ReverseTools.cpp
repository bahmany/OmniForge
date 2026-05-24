#include "tools/ReverseTools.h"
#include "tools/FileTools.h"

#include <windows.h>
#include <dbghelp.h>

#include <fstream>
#include <vector>

namespace omniforge {

static std::string machineName(WORD m) {
    switch (m) {
        case IMAGE_FILE_MACHINE_I386:  return "x86";
        case IMAGE_FILE_MACHINE_AMD64: return "x64";
        case IMAGE_FILE_MACHINE_ARM64: return "ARM64";
        default: return "0x" + [&]{ char b[8]; wsprintfA(b, "%04X", m); return std::string(b); }();
    }
}

ToolResult DumpStaticAssetsTool::execute(const nlohmann::json& p) {
    if (!p.contains("path")) return ToolResult::failure("missing 'path'");
    std::string path = p["path"].get<std::string>();

    std::ifstream f(path, std::ios::binary);
    if (!f) return ToolResult::failure("cannot open: " + path);
    std::vector<uint8_t> buf((std::istreambuf_iterator<char>(f)),
                             std::istreambuf_iterator<char>());
    if (buf.size() < sizeof(IMAGE_DOS_HEADER))
        return ToolResult::failure("file too small for PE");

    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(buf.data());
    if (dos->e_magic != IMAGE_DOS_SIGNATURE)
        return ToolResult::failure("not an MZ image");
    // Determine if this is PE32 or PE32+ by checking the optional header magic.
    if ((size_t)dos->e_lfanew + sizeof(IMAGE_NT_HEADERS32) > buf.size())
        return ToolResult::failure("bad e_lfanew or file truncated");

    auto* fileHdr = reinterpret_cast<IMAGE_FILE_HEADER*>(buf.data() + dos->e_lfanew + 4);
    if ((size_t)dos->e_lfanew + 4 + sizeof(IMAGE_FILE_HEADER) + fileHdr->SizeOfOptionalHeader > buf.size())
        return ToolResult::failure("optional header exceeds file size");

    WORD optMagic = *reinterpret_cast<WORD*>(buf.data() + dos->e_lfanew + 4 + sizeof(IMAGE_FILE_HEADER));

    bool isPE32Plus = (optMagic == IMAGE_NT_OPTIONAL_HDR64_MAGIC);
    bool isPE32     = (optMagic == IMAGE_NT_OPTIONAL_HDR32_MAGIC);
    if (!isPE32 && !isPE32Plus)
        return ToolResult::failure("unknown optional header magic: 0x" + std::to_string(optMagic));

    DWORD numSections = fileHdr->NumberOfSections;
    DWORD entryPoint = 0;
    ULONGLONG imageBase = 0;
    DWORD sizeOfHeaders = 0;
    WORD  subsystem = 0;

    if (isPE32Plus) {
        auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(buf.data() + dos->e_lfanew);
        entryPoint = nt->OptionalHeader.AddressOfEntryPoint;
        imageBase  = nt->OptionalHeader.ImageBase;
        sizeOfHeaders = nt->OptionalHeader.SizeOfHeaders;
        subsystem  = nt->OptionalHeader.Subsystem;
    } else {
        auto* nt = reinterpret_cast<IMAGE_NT_HEADERS32*>(buf.data() + dos->e_lfanew);
        entryPoint = nt->OptionalHeader.AddressOfEntryPoint;
        imageBase  = nt->OptionalHeader.ImageBase;
        sizeOfHeaders = nt->OptionalHeader.SizeOfHeaders;
        subsystem  = nt->OptionalHeader.Subsystem;
    }

    std::string out;
    char line[512];
    wsprintfA(line, "Format:   %s\nMachine:  %s\nSections: %lu\nEntryPoint RVA: 0x%08X\nImageBase: 0x%016llX\nSizeOfHeaders: 0x%08X\nSubsystem: %u\n",
              isPE32Plus ? "PE32+ (64-bit)" : "PE32 (32-bit)",
              machineName(fileHdr->Machine).c_str(),
              numSections,
              entryPoint,
              (unsigned long long)imageBase,
              sizeOfHeaders,
              subsystem);
    out += line;

    out += "\n-- Sections --\n";
    // Compute section header pointer from e_lfanew + signature(4) + fileHdr + optionalHdr
    size_t secHdrOffset = dos->e_lfanew + 4 + sizeof(IMAGE_FILE_HEADER) + fileHdr->SizeOfOptionalHeader;
    if (secHdrOffset + numSections * sizeof(IMAGE_SECTION_HEADER) > buf.size())
        return ToolResult::failure("section headers exceed file size");
    auto* sec = reinterpret_cast<IMAGE_SECTION_HEADER*>(buf.data() + secHdrOffset);
    for (WORD i = 0; i < numSections; ++i) {
        char nameBuf[9] = {0};
        memcpy(nameBuf, sec[i].Name, 8);
        wsprintfA(line, "  %-8s VA=0x%08X  RawSize=%u  Characteristics=0x%08X\n", nameBuf,
                  sec[i].VirtualAddress, sec[i].SizeOfRawData, sec[i].Characteristics);
        out += line;
    }
    return ToolResult::success(out);
}

ToolResult DumpMemoryProcessTool::execute(const nlohmann::json& p) {
    if (!p.contains("pid")) return ToolResult::failure("missing 'pid'");
    DWORD pid = p["pid"].get<DWORD>();

    bool ok = false;
    std::string dumpPath =
        resolveInWorkspace(ws_, "dump_" + std::to_string(pid) + ".dmp", &ok);
    if (!ok) return ToolResult::failure("path escapes workspace");

    HANDLE proc = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ,
                              FALSE, pid);
    if (!proc) return ToolResult::failure("OpenProcess failed (need Admin?): " +
                                          std::to_string(GetLastError()));

    HANDLE file = CreateFileA(dumpPath.c_str(), GENERIC_WRITE, 0, nullptr,
                              CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        CloseHandle(proc);
        return ToolResult::failure("cannot create dump file");
    }

    BOOL wrote = MiniDumpWriteDump(proc, pid, file, MiniDumpWithFullMemory,
                                   nullptr, nullptr, nullptr);
    CloseHandle(file);
    CloseHandle(proc);

    if (!wrote)
        return ToolResult::failure("MiniDumpWriteDump failed: " +
                                   std::to_string(GetLastError()));
    return ToolResult::success("dump written: " + dumpPath);
}

} // namespace omniforge
