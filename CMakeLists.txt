cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "Oldest macOS to support")
project(ThisLucidShell VERSION 2.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE is downloaded automatically, or point JUCE_DIR at a local copy
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.7
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

if(APPLE)
    set(FORMATS AU Standalone)
else()
    set(FORMATS Standalone)
endif()

juce_add_plugin(ThisLucidShell
    PRODUCT_NAME "This Lucid Shell"
    COMPANY_NAME "Personal"
    BUNDLE_ID com.personal.thislucidshell
    PLUGIN_MANUFACTURER_CODE Pers
    PLUGIN_CODE Tlsh
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    FORMATS ${FORMATS})

target_sources(ThisLucidShell PRIVATE Source/Plugin.cpp Source/Editor.cpp)

target_compile_definitions(ThisLucidShell PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(ThisLucidShell
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags)
