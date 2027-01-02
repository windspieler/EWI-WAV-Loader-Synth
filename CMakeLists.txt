cmake_minimum_required(VERSION 3.22)
project(EWIWavLoader VERSION 0.9.2 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(EWI_BUILD_PLUGIN "Build the JUCE VST3 plugin" ON)
option(EWI_BUILD_TESTS "Build DSP tests" ON)
if(EWI_BUILD_TESTS)
  enable_testing()
  add_executable(ewi_dsp_tests Tests/EngineTests.cpp)
  target_include_directories(ewi_dsp_tests PRIVATE Source)
  if(MSVC)
    target_link_options(ewi_dsp_tests PRIVATE /STACK:4194304)
  endif()
  add_test(NAME dsp COMMAND ewi_dsp_tests "${CMAKE_CURRENT_SOURCE_DIR}/Presets/Meister Wind 1.ewibank")
endif()
if(EWI_BUILD_PLUGIN)
  # Use a locally supplied copy (e.g. extracted from the official JUCE release),
  # otherwise CMake retrieves the pinned version on the build computer.
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
  else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
  endif()
  juce_add_plugin(EWIWavLoader
      COMPANY_NAME "EWI Instruments"
      BUNDLE_ID org.ewi.wavloadersynth
      PLUGIN_MANUFACTURER_CODE EwIs
      PLUGIN_CODE EwV3
      FORMATS VST3
      PRODUCT_NAME "EWI WAV Loader Synth (Meister Wind)"
      VST3_CATEGORIES Instrument Synth
      IS_SYNTH TRUE
      NEEDS_MIDI_INPUT TRUE
      NEEDS_MIDI_OUTPUT FALSE
      IS_MIDI_EFFECT FALSE
      COPY_PLUGIN_AFTER_BUILD FALSE)
  juce_generate_juce_header(EWIWavLoader)
  target_sources(EWIWavLoader PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
  target_compile_definitions(EWIWavLoader PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
  target_link_libraries(EWIWavLoader PRIVATE juce::juce_audio_utils juce::juce_dsp
      PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
  if(EWI_BUILD_TESTS)
    target_compile_definitions(EWIWavLoader PRIVATE EWI_UI_SMOKE=1)
    add_executable(ewi_ui_smoke Tests/UiSmokeMain.cpp)
    target_link_libraries(ewi_ui_smoke PRIVATE EWIWavLoader)
    add_test(NAME ewi_ui_smoke COMMAND ewi_ui_smoke "${CMAKE_BINARY_DIR}/ui-preview")
  endif()
endif()
