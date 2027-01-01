cmake_minimum_required(VERSION 3.20)
project(Sortarium VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Static MSVC runtime everywhere (SDL included), so the release zip runs on a
# clean Windows without the Visual C++ redistributable.
set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# --- SDL2, fetched and built statically inside the build folder -------------
include(FetchContent)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL_FORCE_STATIC_VCRT ON CACHE BOOL "" FORCE)
FetchContent_Declare(SDL2
    URL https://github.com/libsdl-org/SDL/releases/download/release-2.30.9/SDL2-2.30.9.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(SDL2)

# --- Core logic: no SDL, fully unit-testable --------------------------------
add_library(sortarium_core STATIC
    src/core/algorithms.cpp
    src/core/font.cpp
    src/core/keyscript.cpp
    src/core/lineup.cpp
    src/core/session.cpp
    src/core/rainbow.cpp
    src/core/shuffle.cpp
    src/core/track.cpp)
target_include_directories(sortarium_core PUBLIC src)

# --- Rendering: draws into any SDL_Renderer, saves PNGs ---------------------
add_library(sortarium_render STATIC
    src/render/panel.cpp
    src/render/offscreen.cpp
    src/render/png.cpp
    src/render/text.cpp)
target_include_directories(sortarium_render PUBLIC src PRIVATE third_party)
target_link_libraries(sortarium_render PUBLIC sortarium_core SDL2::SDL2-static)
target_compile_definitions(sortarium_render PUBLIC SDL_MAIN_HANDLED)

# --- The app ----------------------------------------------------------------
# On Windows there are two builds of the same source:
#   sortarium.exe  windowed: started from Explorer it opens no console window
#   sortarium.com  console: terminals try .com before .exe, so typing
#                  `sortarium ...` in cmd or PowerShell gets this one, which
#                  prints, waits, and returns an exit code
# Elsewhere it is one ordinary program. Tests use sortarium_cli.
add_executable(sortarium_cli src/main.cpp)
target_link_libraries(sortarium_cli PRIVATE sortarium_render)
if(WIN32)
    set_target_properties(sortarium_cli PROPERTIES OUTPUT_NAME sortarium SUFFIX .com PDB_NAME sortarium_cli)

    add_executable(sortarium WIN32 src/main.cpp)
    target_link_libraries(sortarium PRIVATE sortarium_render)
    target_compile_definitions(sortarium PRIVATE SORTARIUM_GUI)
    if(MSVC)
        target_link_options(sortarium PRIVATE /ENTRY:mainCRTStartup) # keep main(), no WinMain
    endif()
else()
    set_target_properties(sortarium_cli PROPERTIES OUTPUT_NAME sortarium)
endif()

# --- Tests ------------------------------------------------------------------
enable_testing()
add_executable(sortarium_tests
    tests/test_main.cpp
    tests/test_algorithms.cpp
    tests/test_font.cpp
    tests/test_lineup.cpp
    tests/test_rainbow.cpp
    tests/test_session.cpp
    tests/test_shuffle.cpp
    tests/test_track.cpp)
target_include_directories(sortarium_tests PRIVATE third_party)
target_link_libraries(sortarium_tests PRIVATE sortarium_core)
add_test(NAME unit COMMAND sortarium_tests)
add_test(NAME check COMMAND sortarium_cli --check)
if(WIN32)
    # The windowed build's output must still reach a pipe or file.
    add_test(NAME check_windowed COMMAND sortarium --check)
    set_tests_properties(check_windowed PROPERTIES PASS_REGULAR_EXPRESSION "Sortarium check OK")
endif()

# The window loop, driven by a key script, on SDL's invisible offscreen video
# driver. It must never fall back to a real window: the test only passes if
# the program reports the offscreen driver.
add_test(NAME window COMMAND sortarium_cli --keys ${CMAKE_SOURCE_DIR}/tests/window_smoke.keys --size 320x240)
set_tests_properties(window PROPERTIES
    ENVIRONMENT "SDL_VIDEODRIVER=offscreen"
    PASS_REGULAR_EXPRESSION "video driver: offscreen"
    FAIL_REGULAR_EXPRESSION "cannot open|SDL_Init failed")

# The same script through PNG output.
add_test(NAME keys_frames COMMAND sortarium_cli --frames ${CMAKE_BINARY_DIR}/test_key_frames
    --keys ${CMAKE_SOURCE_DIR}/tests/window_smoke.keys --size 320x240)
