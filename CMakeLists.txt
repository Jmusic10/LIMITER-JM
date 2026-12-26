cmake_minimum_required(VERSION 3.22)
project(LimiterJM VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# Usa -DJUCE_DIR_LOCAL=C:/ruta/JUCE si ya lo tienes; si no, se descarga solo (requiere Git).
if(JUCE_DIR_LOCAL)
  add_subdirectory("${JUCE_DIR_LOCAL}" JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                            GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(LimiterJM
  PRODUCT_NAME "Limiter JM"
  COMPANY_NAME "Jezoar Martinez"
  BUNDLE_ID com.jezoarmartinez.limiterjm
  PLUGIN_MANUFACTURER_CODE Jzmt
  PLUGIN_CODE Ljm1
  FORMATS VST3 Standalone
  VST3_CATEGORIES Fx Dynamics
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(LimiterJM PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)

target_compile_definitions(LimiterJM PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(LimiterJM
  PRIVATE juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

if(MSVC)
  target_compile_options(LimiterJM PUBLIC /utf-8)
endif()

option(LIMITERJM_TESTS "Compilar pruebas" OFF)
if(LIMITERJM_TESTS)
  add_executable(dsp_test Tests/dsp_test.cpp)
endif()
