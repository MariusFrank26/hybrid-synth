cmake_minimum_required(VERSION 3.22)
project(HybridPolySynth VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
option(HPS_BUILD_TESTS "Build headless test tools" OFF)
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/../JUCE/CMakeLists.txt)
    add_subdirectory(../JUCE JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.15 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(HybridPolySynth
    COMPANY_NAME "Marius"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    PLUGIN_MANUFACTURER_CODE Mrus
    PLUGIN_CODE Hps1
    FORMATS VST3 Standalone
    PRODUCT_NAME "Hybrid Poly Synth"
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(HpsAssets SOURCES Assets/Outfit-SemiBold.ttf Assets/Outfit-Regular.ttf)

target_sources(HybridPolySynth PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(HybridPolySynth PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0)

target_link_libraries(HybridPolySynth PRIVATE
    HpsAssets
    juce::juce_audio_utils
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

if(HPS_BUILD_TESTS)

  # headless DSP sanity test (optional): cmake --build . --target DspTest
  juce_add_console_app(DspTest PRODUCT_NAME "DspTest")
  target_sources(DspTest PRIVATE Tests/dsp_test.cpp)
  target_link_libraries(DspTest PRIVATE juce::juce_audio_formats juce::juce_audio_processors juce::juce_recommended_config_flags)
  
  juce_add_console_app(UiShot PRODUCT_NAME "UiShot")
  target_sources(UiShot PRIVATE Tests/ui_shot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
  target_link_libraries(UiShot PRIVATE HpsAssets juce::juce_audio_utils juce::juce_recommended_config_flags)
  target_compile_definitions(UiShot PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1)
  
endif()
