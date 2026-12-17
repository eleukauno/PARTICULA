cmake_minimum_required(VERSION 3.22)

project(LOUDMASTERZ VERSION 2.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "macOS minimo")

# JUCE se descarga solo (para usar una copia local: -DFETCHCONTENT_SOURCE_DIR_JUCE=/ruta/a/JUCE)
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

set(PARTICULA_FORMATS VST3)
if(APPLE)
    list(APPEND PARTICULA_FORMATS AU)
endif()

juce_add_plugin(Particula
    PRODUCT_NAME "LOUDMASTERZ"
    COMPANY_NAME "eleukauno"
    BUNDLE_ID "com.eleukauno.particula"
    PLUGIN_MANUFACTURER_CODE Eleu
    PLUGIN_CODE Prt1
    FORMATS ${PARTICULA_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Mastering Dynamics
    AU_MAIN_TYPE kAudioUnitType_Effect)

target_sources(Particula PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

# tipografia serif embebida (Crimson Text, licencia OFL)
juce_add_binary_data(LMFonts SOURCES Source/fonts/CrimsonText-SemiBold.ttf Source/fonts/CrimsonText-Regular.ttf)
set_target_properties(LMFonts PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_compile_definitions(Particula PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Particula
    PRIVATE
        LMFonts
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Test interno (no hace falta para usar el plugin)
option(PARTICULA_BUILD_TESTS "Compilar test del plugin" OFF)
if(PARTICULA_BUILD_TESTS)
    juce_add_console_app(ParticulaTest PRODUCT_NAME "ParticulaTest")
    target_sources(ParticulaTest PRIVATE tests/plugin_test.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(ParticulaTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="LOUDMASTERZ" JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(ParticulaTest PRIVATE LMFonts juce::juce_audio_utils juce::juce_dsp juce::juce_gui_basics)
endif()
