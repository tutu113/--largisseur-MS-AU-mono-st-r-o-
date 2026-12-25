cmake_minimum_required(VERSION 3.22)
project(ElargisseurMS VERSION 1.1.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.8)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(ElargisseurMS
  PRODUCT_NAME "Elargisseur MS"
  PLUGIN_MANUFACTURER_CODE Mnwd
  PLUGIN_CODE Mswd
  FORMATS AU Standalone
  AU_MAIN_TYPE kAudioUnitType_Effect
  MICROPHONE_PERMISSION_ENABLED TRUE
  COPY_PLUGIN_AFTER_BUILD TRUE)

target_sources(ElargisseurMS PRIVATE Source/PluginProcessor.cpp)
target_compile_definitions(ElargisseurMS PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ElargisseurMS
  PRIVATE juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
