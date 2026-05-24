cmake_minimum_required(VERSION 3.20)
project(OmniForge LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8 /MP /bigobj)
    add_compile_definitions(NOMINMAX _CRT_SECURE_NO_WARNINGS _USE_MATH_DEFINES)
endif()

include(FetchContent)

# ---------------------------------------------------------------------------
# Third-party dependencies (FetchContent). For air-gapped builds, set
# FETCHCONTENT_SOURCE_DIR_<NAME> to a local mirror checkout.
# ---------------------------------------------------------------------------
FetchContent_Declare(json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz)

FetchContent_Declare(httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG v0.15.3)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4)

FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.90.9)

FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(json httplib glfw googletest)

# Fix cmath macro conflicts in httplib on Windows
if(WIN32 AND MSVC)
    get_target_property(httplib_alias httplib ALIASED_TARGET)
    if(httplib_alias)
        target_compile_options(${httplib_alias} PUBLIC /D_USE_MATH_DEFINES)
    endif()
endif()

# Dear ImGui ships no CMakeLists; build it ourselves with the GLFW/OpenGL3 backends.
FetchContent_GetProperties(imgui)
if(NOT imgui_POPULATED)
    FetchContent_Populate(imgui)
endif()

find_package(OpenGL REQUIRED)

add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
target_include_directories(imgui PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PUBLIC glfw OpenGL::GL)
if(WIN32 AND MSVC)
    target_compile_definitions(imgui PUBLIC _USE_MATH_DEFINES)
endif()

# ---------------------------------------------------------------------------
# Core library (no GUI deps) so it can be unit-tested in isolation.
# ---------------------------------------------------------------------------
add_library(omniforge_core STATIC
    src/core/Settings.cpp
    src/core/JsonReActParser.cpp
    src/core/RoleOrchestrator.cpp
    src/core/AgentLoop.cpp
    src/llm/OllamaClient.cpp
    src/llm/Base64.cpp
    src/llm/ClipboardCapture.cpp
    src/llm/MultiModelOrchestrator.cpp
    src/bridge/ObsidianBridge.cpp
    src/tools/ToolRegistry.cpp
    src/tools/FileTools.cpp
    src/tools/SystemTools.cpp
    src/tools/ReverseTools.cpp
    src/tools/NetworkTools.cpp)
target_include_directories(omniforge_core PUBLIC src)
target_link_libraries(omniforge_core PUBLIC
    nlohmann_json::nlohmann_json
    httplib::httplib)

if(WIN32)
    target_link_libraries(omniforge_core PUBLIC Dbghelp Shell32 Ws2_32 Psapi Gdiplus)
    if(MSVC)
        target_compile_definitions(omniforge_core PUBLIC _USE_MATH_DEFINES)
    endif()
endif()

# ---------------------------------------------------------------------------
# Main executable (GUI).
# ---------------------------------------------------------------------------
add_executable(OmniForge
    src/main.cpp
    src/gui/App.cpp)
target_link_libraries(OmniForge PRIVATE omniforge_core imgui)

# ---------------------------------------------------------------------------
# Unit tests (Google Test).
# ---------------------------------------------------------------------------
enable_testing()
add_executable(omniforge_tests
    tests/test_json_parser.cpp
    tests/test_role_orchestrator.cpp
    tests/test_tool_dispatcher.cpp
    tests/test_webdriver.cpp
    tests/test_base64.cpp
    tests/test_multimodel.cpp)
target_link_libraries(omniforge_tests PRIVATE omniforge_core gtest gtest_main)

include(GoogleTest)
gtest_discover_tests(omniforge_tests)
