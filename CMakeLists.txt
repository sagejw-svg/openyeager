cmake_minimum_required(VERSION 3.24)
project(open_yeager VERSION 0.5.12 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
    SDL3
    URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.20/SDL3-3.4.20.tar.gz
    URL_HASH SHA256=f3bb06f55bed9557227a700af2ea62e49497ebdf58037732a731a5fb3ef8581f
)

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
set(SDL_AUDIO ON CACHE BOOL "" FORCE)
set(SDL_GPU OFF CACHE BOOL "" FORCE)
set(SDL_RENDER OFF CACHE BOOL "" FORCE)
set(SDL_CAMERA OFF CACHE BOOL "" FORCE)
set(SDL_HAPTIC OFF CACHE BOOL "" FORCE)
set(SDL_DIALOG OFF CACHE BOOL "" FORCE)
set(SDL_TRAY OFF CACHE BOOL "" FORCE)
set(SDL_VULKAN OFF CACHE BOOL "" FORCE)
set(SDL_OPENGLES OFF CACHE BOOL "" FORCE)
set(SDL_WAYLAND OFF CACHE BOOL "" FORCE)
set(SDL_ALSA OFF CACHE BOOL "" FORCE)
set(SDL_PULSEAUDIO OFF CACHE BOOL "" FORCE)
set(SDL_JACK OFF CACHE BOOL "" FORCE)
set(SDL_PIPEWIRE OFF CACHE BOOL "" FORCE)
set(SDL_SNDIO OFF CACHE BOOL "" FORCE)
set(SDL_LIBUDEV OFF CACHE BOOL "" FORCE)
set(SDL_X11_XSCRNSAVER OFF CACHE BOOL "" FORCE)
set(SDL_X11_XTEST OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(SDL3)
find_package(OpenGL REQUIRED)

add_library(yeager_core STATIC
    src/Sha256.cpp
    src/LibArchive.cpp
    src/Aircraft.cpp
    src/FlightModel.cpp
    src/Install.cpp
    src/Mesh.cpp
    src/HudFont.cpp
    src/Lzss.cpp
    src/FlightFiles.cpp
    src/Scenario.cpp
    src/MissionScript.cpp
    src/Points.cpp
    src/Skirmish.cpp
    src/StickConfig.cpp
    src/World.cpp
    src/UserPaths.cpp
    src/Audio.cpp
    src/Playtest.cpp
    src/Campaign.cpp
    src/Replay.cpp
)
target_include_directories(yeager_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(open-yeager
    src/main.cpp
    src/Game.cpp
    src/Input.cpp
    src/Renderer.cpp
    src/AppIcon.cpp
    src/AudioOut.cpp
)
target_link_libraries(open-yeager PRIVATE yeager_core SDL3::SDL3 OpenGL::GL)
target_sources(open-yeager PRIVATE src/DataFolderDialog.cpp)
if(WIN32)
    target_sources(open-yeager PRIVATE assets/icon/openyeager.rc)
    target_link_libraries(open-yeager PRIVATE ole32 shell32 uuid)
endif()

add_executable(open-yeager-unlib src/unlib.cpp)
target_link_libraries(open-yeager-unlib PRIVATE yeager_core)

add_executable(yeager_tests tests/tests.cpp)
target_link_libraries(yeager_tests PRIVATE yeager_core)
target_compile_definitions(yeager_tests PRIVATE YEAGER_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

function(yeager_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

yeager_warnings(yeager_core)
yeager_warnings(open-yeager)
yeager_warnings(open-yeager-unlib)
yeager_warnings(yeager_tests)

add_custom_command(TARGET open-yeager POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/data
            $<TARGET_FILE_DIR:open-yeager>/data
    COMMENT "Copy sandbox aircraft data next to open-yeager")

enable_testing()
add_test(NAME yeager_tests COMMAND yeager_tests)
