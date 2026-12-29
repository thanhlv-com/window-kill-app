cmake_minimum_required(VERSION 3.20)

project(window-kill-app VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# Portable core logic (zero <windows.h> dependencies; testable on any host OS)
add_library(window_kill_core STATIC
    src/core/startup_policy.cpp
    src/core/screenshot_naming.cpp
    src/core/protected_processes.cpp
    src/core/process_tree.cpp
    src/core/process_selector.cpp
    src/core/capture_destination.cpp
    src/core/readme_content.cpp
)

target_include_directories(window_kill_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if(MSVC)
    target_compile_options(window_kill_core PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(window_kill_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Native Windows standalone GUI executable (.exe)
if(WIN32)
    enable_language(RC)

    add_executable(window-kill-app WIN32
        src/win32/main.cpp
        src/win32/system/executable_path.cpp
        src/win32/lifecycle/single_instance.cpp
        src/win32/lifecycle/elevation.cpp
        src/win32/lifecycle/hotkey_listener.cpp
        src/win32/lifecycle/readme_writer.cpp
        src/win32/capture/desktop_resolver.cpp
        src/win32/capture/wic_png_writer.cpp
        src/win32/capture/screenshot_capture.cpp
        src/win32/termination/window_enumerator.cpp
        src/win32/termination/tray_refresh.cpp
        src/win32/termination/process_terminator.cpp
        resources/app.rc
    )

    target_include_directories(window-kill-app PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/resources
    )

    target_compile_definitions(window-kill-app PRIVATE
        UNICODE
        _UNICODE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        _WIN32_WINNT=0x0A00
        WINVER=0x0A00
    )

    target_link_libraries(window-kill-app PRIVATE
        window_kill_core
        user32
        gdi32
        shell32
        advapi32
        ole32
        uuid
        windowscodecs
        dwmapi
    )

    if(MSVC)
        target_compile_options(window-kill-app PRIVATE
            $<$<COMPILE_LANGUAGE:CXX>:/W4 /permissive- /utf-8>)
        # Manifest is embedded directly via resources/app.rc
        target_link_options(window-kill-app PRIVATE /MANIFEST:NO /SUBSYSTEM:WINDOWS)
    elseif(MINGW)
        target_compile_options(window-kill-app PRIVATE
            $<$<COMPILE_LANGUAGE:CXX>:-Wall -Wextra -Wpedantic -municode>)
        target_link_options(window-kill-app PRIVATE
            -municode
            -mwindows
            -static
            -static-libgcc
            -static-libstdc++
        )
    endif()
endif()

# Portable host unit tests (macOS / Linux / Windows)
include(CTest)
if(BUILD_TESTING AND NOT CMAKE_CROSSCOMPILING)
    add_executable(unit_tests
        tests/unit/test_main.cpp
        tests/unit/test_startup_policy.cpp
        tests/unit/test_screenshot_naming.cpp
        tests/unit/test_protected_processes.cpp
        tests/unit/test_process_selector_windows.cpp
        tests/unit/test_process_selector_tray_and_freeze.cpp
        tests/unit/test_capture_destination.cpp
        tests/unit/test_readme_content.cpp
    )

    target_link_libraries(unit_tests PRIVATE window_kill_core)

    if(MSVC)
        target_compile_options(unit_tests PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(unit_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME core_unit_tests COMMAND unit_tests)
endif()
