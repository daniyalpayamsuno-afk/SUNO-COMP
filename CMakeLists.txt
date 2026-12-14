cmake_minimum_required(VERSION 3.22)
project(SunoComp VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
enable_testing()
add_executable(EngineTests Tests/Engine.cpp)
add_test(NAME signals COMMAND EngineTests)
option(TESTS_ONLY "Build independent DSP tests only" OFF)
if(TESTS_ONLY)
    return()
endif()
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 51a8a6d7aeae7326956d747737ccf1575e61e209)
FetchContent_MakeAvailable(JUCE)
if(APPLE)
    set(formats AU)
elseif(WIN32)
    set(formats VST3)
else()
    message(FATAL_ERROR "Use Windows or macOS, or configure -DTESTS_ONLY=ON")
endif()
juce_add_plugin(SunoComp
    COMPANY_NAME "D.A PRODUCTION"
    BUNDLE_ID "com.daproduction.sunocomp"
    PLUGIN_MANUFACTURER_CODE Dapr
    PLUGIN_CODE Sncp
    FORMATS ${formats}
    PRODUCT_NAME "SUNO COMP"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Fx Dynamics
    COPY_PLUGIN_AFTER_BUILD FALSE)
file(GLOB artwork CONFIGURE_DEPENDS Graphics/Assets/*.png)
juce_add_binary_data(SolarAssets SOURCES ${artwork})
target_sources(SunoComp PRIVATE Source/Plugin.cpp Source/Compressor.h)
target_compile_definitions(SunoComp PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_REPORT_APP_USAGE=0)
target_link_libraries(SunoComp PRIVATE SolarAssets juce::juce_audio_processors
    PUBLIC juce::juce_recommended_config_flags)
if(MSVC)
    target_compile_options(SunoComp PRIVATE /bigobj /utf-8)
endif()



