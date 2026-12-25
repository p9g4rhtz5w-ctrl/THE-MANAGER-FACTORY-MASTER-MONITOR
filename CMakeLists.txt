cmake_minimum_required(VERSION 3.22)
project(StudioMaster VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(DEFINED JUCE_PATH)
  add_subdirectory(${JUCE_PATH} juce)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(StudioMaster
  COMPANY_NAME "The Manager Factory Studios"
  PLUGIN_MANUFACTURER_CODE Tmfs
  PLUGIN_CODE Tmsm
  FORMATS VST3
  VST3_CATEGORIES Fx Analyzer
  PRODUCT_NAME "THE MANAGER FACTORY STUDIO MASTER")

target_sources(StudioMaster PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(StudioMaster PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(StudioMaster PRIVATE juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

option(BUILD_TESTS "Prueba de medicion" OFF)
if(BUILD_TESTS)
  add_executable(smtest tests/test.cpp)
  target_link_libraries(smtest PRIVATE StudioMaster juce::juce_audio_utils juce::juce_dsp)
  target_compile_definitions(smtest PRIVATE $<TARGET_PROPERTY:StudioMaster,COMPILE_DEFINITIONS>)
  target_include_directories(smtest PRIVATE $<TARGET_PROPERTY:StudioMaster,INCLUDE_DIRECTORIES>)
endif()
