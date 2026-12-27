cmake_minimum_required(VERSION 3.22)
project(NionDouble VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()
option(NION_FAST_MATH "Activar -ffast-math / /fp:fast" ON)

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_Declare(clapext
  GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
  GIT_TAG main)
FetchContent_MakeAvailable(JUCE clapext)

juce_add_plugin(NionDouble
  PRODUCT_NAME "Nion Double"
  COMPANY_NAME "Nion"
  PLUGIN_MANUFACTURER_CODE Nion
  PLUGIN_CODE Ndbl
  FORMATS VST3 LV2 Standalone
  LV2URI "urn:nion:niondouble"
  VST3_CATEGORIES Fx Delay Modulation
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_WEB_BROWSER FALSE
  NEEDS_CURL FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE)

clap_juce_extensions_plugin(TARGET NionDouble
  CLAP_ID "com.nion.niondouble"
  CLAP_FEATURES audio-effect delay chorus stereo)

target_sources(NionDouble PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)

target_compile_definitions(NionDouble PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(NionDouble
  PRIVATE juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

if(MSVC)
  target_compile_options(NionDouble PUBLIC $<$<CONFIG:Release>:/O2>)
  if(NION_FAST_MATH)
    target_compile_options(NionDouble PUBLIC /fp:fast)
  endif()
else()
  target_compile_options(NionDouble PUBLIC $<$<CONFIG:Release>:-O3>)
  if(NION_FAST_MATH)
    target_compile_options(NionDouble PUBLIC -ffast-math)
  endif()
endif()
