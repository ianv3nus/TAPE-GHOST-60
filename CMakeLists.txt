cmake_minimum_required(VERSION 3.22)
project(PROJECTTAPEGHOST60 VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.4
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

set(PF_FORMATS VST3)

juce_add_plugin(PROJECTTAPEGHOST60
  COMPANY_NAME "PluginForge"
  PRODUCT_NAME "PROJECT TAPE GHOST 60"
  BUNDLE_ID "com.pluginforge.projecttapeghost60x265fo"
  PLUGIN_MANUFACTURER_CODE Pfrg
  PLUGIN_CODE Aooe
  FORMATS ${PF_FORMATS}
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(PROJECTTAPEGHOST60)

file(GLOB_RECURSE PF_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.h")
target_sources(PROJECTTAPEGHOST60 PRIVATE ${PF_SOURCES})
target_include_directories(PROJECTTAPEGHOST60 PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")

target_compile_definitions(PROJECTTAPEGHOST60 PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(PROJECTTAPEGHOST60
  PRIVATE juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags)

option(PTG60_BUILD_TESTS "Build automated parameter and DSP tests" ON)
if(PTG60_BUILD_TESTS)
  enable_testing()
  juce_add_console_app(PROJECTTAPEGHOST60_Tests
    PRODUCT_NAME "PROJECT TAPE GHOST 60 Tests")
  juce_generate_juce_header(PROJECTTAPEGHOST60_Tests)
  target_sources(PROJECTTAPEGHOST60_Tests PRIVATE
    ${PF_SOURCES}
    "${CMAKE_CURRENT_SOURCE_DIR}/Tests/PluginAutomationTests.cpp")
  target_include_directories(PROJECTTAPEGHOST60_Tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Source")
  target_compile_definitions(PROJECTTAPEGHOST60_Tests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JucePlugin_Name="PROJECT TAPE GHOST 60")
  target_link_libraries(PROJECTTAPEGHOST60_Tests
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags)
  add_test(NAME ProjectTapeGhost60AutomationTests COMMAND PROJECTTAPEGHOST60_Tests)
endif()