cmake_minimum_required(VERSION 3.24)
project(kawai VERSION 0.1.0 LANGUAGES C CXX)
if(IOS)
    enable_language(OBJC)
    set(BUILD_TESTING OFF CACHE BOOL "")  # the rules are tested on Windows
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
include(CTest)

# Game rules only: no SDL, no files, no clock.
add_library(kawai_core STATIC
    src/core/board.cpp
    src/core/game.cpp
    src/core/mode.cpp
    src/core/record.cpp
    src/core/vb_random.cpp)
target_include_directories(kawai_core PUBLIC src)
target_compile_options(kawai_core PRIVATE -Wall -Wextra)

# --- SDL, linked statically so that the game is one file (docs/adr/0002) ---

set(BUILD_SHARED_LIBS OFF)
set(SDL_SHARED OFF CACHE INTERNAL "")
set(SDL_STATIC ON CACHE INTERNAL "")
set(SDL_TEST OFF CACHE INTERNAL "")
if(IOS)
    # Not needed, and game controllers would ask for Bluetooth.
    foreach(feature HAPTIC HIDAPI JOYSTICK SENSOR)
        set(SDL_${feature} OFF CACHE INTERNAL "")
    endforeach()
endif()

set(SDL2IMAGE_SAMPLES OFF CACHE INTERNAL "")
set(SDL2IMAGE_BACKEND_IMAGEIO OFF CACHE INTERNAL "")  # decode the same way everywhere
foreach(format AVIF BMP JXL LBM PCX PNM QOI SVG TGA TIF WEBP XCF XPM XV)
    set(SDL2IMAGE_${format} OFF CACHE INTERNAL "")
endforeach()

# WAV, and MIDI through the synthesizer of Windows. iOS has no instruments for
# MIDI, so there the music is FLAC, made by ios/render_midi.c.
set(SDL2MIXER_SAMPLES OFF CACHE INTERNAL "")
if(IOS)
    set(SDL2MIXER_MIDI OFF CACHE INTERNAL "")
else()
    set(SDL2MIXER_MIDI_NATIVE ON CACHE INTERNAL "")
    set(SDL2MIXER_FLAC OFF CACHE INTERNAL "")
endif()
set(SDL2MIXER_VORBIS OFF CACHE INTERNAL "")
foreach(format CMD GME MIDI_FLUIDSYNTH MIDI_TIMIDITY MOD MP3 OPUS WAVPACK)
    set(SDL2MIXER_${format} OFF CACHE INTERNAL "")
endforeach()

set(SDL2TTF_SAMPLES OFF CACHE INTERNAL "")
set(SDL2TTF_VENDORED ON CACHE INTERNAL "")
# The bundled FreeType asks for a CMake version that CMake 4 no longer knows.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

set(libsdl https://github.com/libsdl-org)
FetchContent_Declare(SDL2
    URL ${libsdl}/SDL/releases/download/release-2.30.12/SDL2-2.30.12.tar.gz
    URL_HASH SHA256=ac356ea55e8b9dd0b2d1fa27da40ef7e238267ccf9324704850d5d47375b48ea)
FetchContent_Declare(SDL2_image
    URL ${libsdl}/SDL_image/releases/download/release-2.8.12/SDL2_image-2.8.12.tar.gz
    URL_HASH SHA256=393f5efb50536ec13ca4f4affb69cc9966d3c3f969e6c5e701faddf9f9785381)
FetchContent_Declare(SDL2_mixer
    URL ${libsdl}/SDL_mixer/releases/download/release-2.8.2/SDL2_mixer-2.8.2.tar.gz
    URL_HASH SHA256=938dff531d00ace2296557a6599abe6f34599e2f34f0a4a08a397e2ccac8b8f7)
FetchContent_Declare(SDL2_ttf
    URL ${libsdl}/SDL_ttf/releases/download/release-2.24.0/SDL2_ttf-2.24.0.tar.gz
    URL_HASH SHA256=0b2bf1e7b6568adbdbc9bb924643f79d9dedafe061fa1ed687d1d9ac4e453bfd)
FetchContent_MakeAvailable(SDL2 SDL2_image SDL2_mixer SDL2_ttf)

# --- The game ---

add_library(kawai_view STATIC src/app/name_field.cpp src/app/saved_game.cpp src/app/screen.cpp src/app/settings.cpp src/app/view.cpp)
target_compile_options(kawai_view PRIVATE -Wall -Wextra)
target_link_libraries(kawai_view PUBLIC
    kawai_core
    SDL2_image::SDL2_image-static
    SDL2_mixer::SDL2_mixer-static
    SDL2_ttf::SDL2_ttf-static
    SDL2::SDL2-static)

if(IOS)
    enable_language(OBJCXX)
    add_executable(kawai src/app/main.cpp src/app/audio.cpp src/app/ios.mm src/app/record_file.cpp)
    set_target_properties(kawai PROPERTIES MACOSX_BUNDLE ON MACOSX_BUNDLE_INFO_PLIST ${CMAKE_SOURCE_DIR}/ios/Info.plist)
    # SDL uses it for keyboards and mice from iOS 14.
    target_link_libraries(kawai PRIVATE SDL2::SDL2main kawai_view "-weak_framework GameController")
    add_executable(kawai_install ios/install.m)
    set_target_properties(kawai_install PROPERTIES MACOSX_BUNDLE OFF COMPILE_OPTIONS -fobjc-arc)
    target_link_libraries(kawai_install PRIVATE "-framework Foundation" "-framework MobileCoreServices")
    return()
endif()

add_executable(kawai WIN32 src/app/main.cpp src/app/audio.cpp src/app/record_file.cpp)
target_compile_options(kawai PRIVATE -Wall -Wextra)
target_link_libraries(kawai PRIVATE SDL2::SDL2main kawai_view)
target_link_options(kawai PRIVATE -static)
add_custom_target(kawai_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets ${CMAKE_BINARY_DIR}/assets)

if(BUILD_TESTING)
    FetchContent_Declare(doctest
        URL https://github.com/doctest/doctest/archive/refs/tags/v2.4.12.tar.gz
        URL_HASH SHA256=73381c7aa4dee704bd935609668cf41880ea7f19fa0504a200e13b74999c2d70
        SOURCE_SUBDIR none)  # header only; skip its own build files
    FetchContent_MakeAvailable(doctest)
    add_executable(kawai_tests
        tests/main.cpp
        tests/board_test.cpp
        tests/game_test.cpp
        tests/mode_test.cpp
        tests/record_test.cpp
        tests/saved_game_test.cpp
        tests/settings_test.cpp
        src/app/name_field.cpp
        src/app/saved_game.cpp
        src/app/settings.cpp)
    target_include_directories(kawai_tests PRIVATE ${doctest_SOURCE_DIR})
    target_compile_definitions(kawai_tests PRIVATE KAWAI_TEST_DATA="${CMAKE_SOURCE_DIR}/tests/data")
    target_compile_options(kawai_tests PRIVATE -Wall -Wextra)
    target_link_libraries(kawai_tests PRIVATE kawai_core)
    target_link_options(kawai_tests PRIVATE -static)
    add_test(NAME kawai_tests COMMAND kawai_tests)

    add_executable(kawai_snapshot tests/snapshot.cpp)
    target_compile_definitions(kawai_snapshot PRIVATE
        SDL_MAIN_HANDLED KAWAI_SHARED_ASSETS="${CMAKE_SOURCE_DIR}/assets")
    target_link_libraries(kawai_snapshot PRIVATE kawai_view)
    target_link_options(kawai_snapshot PRIVATE -static)
endif()
