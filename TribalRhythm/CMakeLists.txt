cmake_minimum_required(VERSION 3.22)
project(TribalRhythm VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

include(FetchContent)
FetchContent_Declare(juce
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG        8.0.8
  GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(juce)

file(GLOB SAMPLE_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/Assets/Samples/*.wav)
juce_add_binary_data(TribalAssets SOURCES
  ${SAMPLE_FILES}
  Assets/Images/hero.jpg
  Assets/Images/header.jpg)
set_target_properties(TribalAssets PROPERTIES POSITION_INDEPENDENT_CODE ON)

juce_add_plugin(TribalRhythm
  COMPANY_NAME                "DJ Narsingh"
  PRODUCT_NAME                "Tribal Rhythm VST"
  PLUGIN_MANUFACTURER_CODE    Djns
  PLUGIN_CODE                 Trrh
  IS_SYNTH                    TRUE
  NEEDS_MIDI_INPUT            TRUE
  NEEDS_MIDI_OUTPUT           FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD     FALSE
  FORMATS                     VST3 Standalone
  VST3_CATEGORIES             Instrument Sampler)

target_sources(TribalRhythm PRIVATE
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp
  Source/SampleBanks.cpp)

target_compile_definitions(TribalRhythm PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)

juce_generate_juce_header(TribalRhythm)

target_link_libraries(TribalRhythm
  PRIVATE
    TribalAssets
    juce::juce_audio_utils
    juce::juce_dsp
  PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags)

# Optional developer test (offline render + UI snapshot):  -DTRIBAL_BUILD_TESTS=ON
option(TRIBAL_BUILD_TESTS "Build the offline render test" OFF)
if(TRIBAL_BUILD_TESTS)
  juce_add_console_app(TribalTest PRODUCT_NAME TribalTest)
  juce_generate_juce_header(TribalTest)
  target_sources(TribalTest PRIVATE Tests/RenderTest.cpp Source/PluginProcessor.cpp
                 Source/PluginEditor.cpp Source/SampleBanks.cpp)
  target_compile_definitions(TribalTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
  target_link_libraries(TribalTest PRIVATE TribalAssets juce::juce_audio_utils juce::juce_dsp
                        juce::juce_recommended_config_flags)
endif()
