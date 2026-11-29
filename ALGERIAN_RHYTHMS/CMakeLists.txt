cmake_minimum_required(VERSION 3.22)
project(ALGERIAN_RHYTHMS VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE: local clone with -DFETCHCONTENT_SOURCE_DIR_JUCE=<dir>, else downloaded.
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

# Embedded content: the sample library (Samples/, built by tools/build_samples.py from the CC0 VCSL
# recordings), the rhythm book (Data/styles.json, built by tools/gen_styles.py), fonts and logo.
file(GLOB AR_SAMPLES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/Samples/*.flac)
juce_add_binary_data(AlgerianRhythmsData
    HEADER_NAME ArData.h
    NAMESPACE ArData
    SOURCES ${AR_SAMPLES}
        Samples/sounds.json
        Data/styles.json
        Assets/CinzelBold.ttf Assets/CinzelRegular.ttf Assets/InterBold.ttf Assets/InterRegular.ttf
        Assets/logo.png)

set(AR_SOURCES
    Source/Library.cpp Source/DrumEngine.cpp Source/Player.cpp Source/MidiExport.cpp
    Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/LookAndFeel.cpp)

juce_add_plugin(AlgerianRhythms
    COMPANY_NAME "HUMPIRE PLUGINS"
    PLUGIN_MANUFACTURER_CODE Hmpr
    PLUGIN_CODE Algr
    FORMATS VST3 AU Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    PRODUCT_NAME "ALGERIAN RHYTHMS"
    BUNDLE_ID com.humpireplugins.algerianrhythms
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Drum
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(AlgerianRhythms PRIVATE ${AR_SOURCES})
target_compile_definitions(AlgerianRhythms PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_USE_WINDOWS_MEDIA_FORMAT=0
    JUCE_USE_FLAC=1 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(AlgerianRhythms PRIVATE AlgerianRhythmsData
    juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

# Common Controls v6 manifest inside the VST3 DLL (MinGW; MSVC gets it from ALL_PLUGINS/cmake/comctl6.cmake
# or the #pragma in PluginProcessor.cpp): without it Ableton Live cannot load the plug-in.
if(MINGW)
    target_sources(AlgerianRhythms_VST3 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Source/win/plugin_manifest.rc)
endif()

option(ALGERIAN_RHYTHMS_BUILD_TESTS "Build the offline test tool" ON)
if(ALGERIAN_RHYTHMS_BUILD_TESTS)
    juce_add_console_app(ArTest PRODUCT_NAME "ArTest")
    target_sources(ArTest PRIVATE Tests/ArTest.cpp ${AR_SOURCES})
    target_compile_definitions(ArTest PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_USE_WINDOWS_MEDIA_FORMAT=0
        JUCE_USE_FLAC=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_include_directories(ArTest PRIVATE Source)
    target_link_libraries(ArTest PRIVATE AlgerianRhythmsData juce::juce_audio_utils juce::juce_dsp
        juce::juce_recommended_config_flags)
    if(WIN32)
        add_executable(ArLoadTest Tests/LoadTest.c)
        if(MINGW)
            target_link_options(ArLoadTest PRIVATE -municode)
        endif()
    endif()
endif()
