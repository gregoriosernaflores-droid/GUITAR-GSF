cmake_minimum_required(VERSION 3.22)
project(GuitarGSF VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.8)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(GuitarGSF COMPANY_NAME "SERNA" PRODUCT_NAME "GUITAR GSF"
  PLUGIN_MANUFACTURER_CODE Srna PLUGIN_CODE Ggsf FORMATS VST3
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE VST3_CATEGORIES Instrument)
juce_generate_juce_header(GuitarGSF)
target_sources(GuitarGSF PRIVATE Source/PluginProcessor.cpp)
target_compile_definitions(GuitarGSF PUBLIC JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(GuitarGSF PRIVATE juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
