cmake_minimum_required(VERSION 3.22)
project(WindInstrumentLab VERSION 0.4.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(BUILD_PLUGINS "Build VST3 instruments" ON)
include(CTest)
if(BUILD_TESTING)
    add_executable(engine_tests tests/engine_tests.cpp)
    target_include_directories(engine_tests PRIVATE Source)
    add_test(NAME engine_tests COMMAND engine_tests)
    add_executable(param_tests tests/param_tests.cpp)
    target_include_directories(param_tests PRIVATE Source)
    add_test(NAME param_tests COMMAND param_tests)
endif()
if(BUILD_PLUGINS)
    # Optionally use a local JUCE source checkout; otherwise fetch the pinned release.
    set(JUCE_SOURCE_DIR "" CACHE PATH "Local JUCE source directory")
    if(NOT JUCE_SOURCE_DIR AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE/CMakeLists.txt")
        set(JUCE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE")
    endif()
    if(JUCE_SOURCE_DIR)
        add_subdirectory("${JUCE_SOURCE_DIR}" juce)
    else()
        include(FetchContent)
        FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
            GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(JUCE)
    endif()
    function(wind_plugin target product code)
        set(plugin_version ${PROJECT_VERSION})
        juce_add_plugin(${target}
            COMPANY_NAME "Wind Instrument Lab"
            BUNDLE_ID "org.windinstrumentlab.${target}"
            PLUGIN_MANUFACTURER_CODE WLab
            PLUGIN_CODE ${code}
            PRODUCT_NAME "${product}"
            VERSION ${plugin_version}
            FORMATS VST3
            IS_SYNTH TRUE
            NEEDS_MIDI_INPUT TRUE
            NEEDS_MIDI_OUTPUT FALSE
            IS_MIDI_EFFECT FALSE
            VST3_CATEGORIES Instrument Synth
            COPY_PLUGIN_AFTER_BUILD FALSE
            EDITOR_WANTS_KEYBOARD_FOCUS FALSE)
        target_sources(${target} PRIVATE Source/Plugin.cpp)
        target_compile_definitions(${target} PUBLIC
            JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
        target_link_libraries(${target} PRIVATE
            juce::juce_audio_utils juce::juce_recommended_config_flags)
    endfunction()
    wind_plugin(AeroHarmonic "Meister Wind Synth" ArHm)
    if(BUILD_TESTING)
        target_compile_definitions(AeroHarmonic PRIVATE AERO_UI_SMOKE_TEST=1)
        add_executable(aero_ui_smoke tests/ui_smoke_main.cpp)
        target_link_libraries(aero_ui_smoke PRIVATE AeroHarmonic)
        add_test(NAME aero_ui_smoke COMMAND aero_ui_smoke "${CMAKE_BINARY_DIR}/ui-preview")
    endif()
endif()
