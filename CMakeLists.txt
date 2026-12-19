cmake_minimum_required(VERSION 3.22)
project(HybridPolySynth VERSION 0.2.0)

set(CMAKE_CXX_STANDARD 17)
option(HPS_BUILD_TESTS "Build headless test tools" OFF)
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/../JUCE/CMakeLists.txt)
    add_subdirectory(../JUCE JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.15 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(HPS_FORMATS VST3 AU Standalone)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
else()
    set(HPS_FORMATS VST3 Standalone)
endif()

juce_add_plugin(HybridPolySynth
    COMPANY_NAME "Newgen Circuits"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    PLUGIN_MANUFACTURER_CODE Ngcr
    PLUGIN_CODE Rdeo
    FORMATS ${HPS_FORMATS}
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    PRODUCT_NAME "Rodeo"
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(HpsAssets SOURCES Assets/Manrope-Medium.ttf Assets/Manrope-SemiBold.ttf Assets/JetBrainsMono-Medium.ttf Assets/Sancreek-Regular.ttf
    Assets/motifs/ace.png
    Assets/motifs/bfly1.png
    Assets/motifs/bfly2.png
    Assets/motifs/boot.png
    Assets/motifs/boots.png
    Assets/motifs/bottle.png
    Assets/motifs/cactus.png
    Assets/motifs/comet.png
    Assets/motifs/dagger.png
    Assets/motifs/eagle1.png
    Assets/motifs/eagle2.png
    Assets/motifs/hat.png
    Assets/motifs/heart.png
    Assets/motifs/horseshoe.png
    Assets/motifs/orn1.png
    Assets/motifs/orn10.png
    Assets/motifs/orn11.png
    Assets/motifs/orn2.png
    Assets/motifs/orn3.png
    Assets/motifs/orn4.png
    Assets/motifs/orn5.png
    Assets/motifs/orn6.png
    Assets/motifs/orn7.png
    Assets/motifs/orn8.png
    Assets/motifs/orn9.png
    Assets/motifs/saloon.png
    Assets/motifs/sheriff.png
    Assets/motifs/shot.png
    Assets/motifs/skull.png
    Assets/motifs/snake.png
    Assets/motifs/st1.png
    Assets/motifs/st10.png
    Assets/motifs/st11.png
    Assets/motifs/st12.png
    Assets/motifs/st2.png
    Assets/motifs/st3.png
    Assets/motifs/st4.png
    Assets/motifs/st5.png
    Assets/motifs/st6.png
    Assets/motifs/st7.png
    Assets/motifs/st8.png
    Assets/motifs/st9.png)

target_sources(HybridPolySynth PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(HybridPolySynth PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0 HPS_VERSION="${PROJECT_VERSION}")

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
