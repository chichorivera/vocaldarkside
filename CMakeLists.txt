cmake_minimum_required(VERSION 3.22)

# Mac: binario universal (Intel + Apple Silicon) compatible desde macOS 10.13
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "Mac architectures")

# Windows: runtime de Visual C++ incluido en el plugin (no hace falta instalar el Redistributable)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(VocalDarkSide VERSION 1.4.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(VOCALDARKSIDE_BUILD_TESTS "Compilar la herramienta de prueba offline" OFF)

# JUCE: usa una copia local si se pasa -DJUCE_PATH=..., si no la descarga
if(DEFINED JUCE_PATH)
    add_subdirectory(${JUCE_PATH} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(VOCALDARKSIDE_FORMATS AU VST3 Standalone)
elseif(WIN32)
    set(VOCALDARKSIDE_FORMATS VST3 Standalone)
else()
    set(VOCALDARKSIDE_FORMATS VST3)
endif()

juce_add_plugin(VocalDarkSide
    COMPANY_NAME "JJRC"
    COMPANY_WEBSITE "https://jjrc.dev"
    BUNDLE_ID "dev.jjrc.vocaldarkside"
    PLUGIN_MANUFACTURER_CODE Jjrc
    # Mvox: código heredado de MoonVox. No cambiarlo: así Logic/MainStage abren los proyectos anteriores.
    PLUGIN_CODE Mvox
    FORMATS ${VOCALDARKSIDE_FORMATS}
    PRODUCT_NAME "VocalDarkSide"
    DESCRIPTION "Vocal channel strip: EQ, compresor, tape/ADT, delay y plate"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Dynamics EQ Delay Reverb
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(VocalDarkSide PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/presets/FactoryPresets.cpp
    Source/presets/PresetManager.cpp)

target_include_directories(VocalDarkSide PRIVATE Source)

target_compile_definitions(VocalDarkSide PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(VocalDarkSide
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Herramienta de prueba: carga el VST3 compilado, renderiza cada preset y saca captura de la interfaz
if(VOCALDARKSIDE_BUILD_TESTS)
    juce_add_console_app(VocalDarkSideTest PRODUCT_NAME "VocalDarkSideTest")
    target_sources(VocalDarkSideTest PRIVATE tools/RenderTest.cpp)
    target_compile_definitions(VocalDarkSideTest PRIVATE
        JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(VocalDarkSideTest PRIVATE
        juce::juce_audio_processors juce::juce_audio_formats juce::juce_gui_basics
        juce::juce_recommended_config_flags)
endif()

if(VOCALDARKSIDE_BUILD_TESTS)
    juce_add_console_app(VocalDarkSideUISnap PRODUCT_NAME "VocalDarkSideUISnap")
    target_sources(VocalDarkSideUISnap PRIVATE tools/UISnapshot.cpp
        Source/PluginProcessor.cpp Source/PluginEditor.cpp
        Source/presets/FactoryPresets.cpp Source/presets/PresetManager.cpp)
    target_include_directories(VocalDarkSideUISnap PRIVATE Source)
    target_compile_definitions(VocalDarkSideUISnap PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1
        JucePlugin_Name="VocalDarkSide" JucePlugin_VersionString="${PROJECT_VERSION}" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(VocalDarkSideUISnap PRIVATE juce::juce_audio_utils juce::juce_dsp
        juce::juce_recommended_config_flags)
endif()

# Pruebas de los módulos de DSP con señales de prueba (no carga el plugin)
if(VOCALDARKSIDE_BUILD_TESTS)
    juce_add_console_app(VocalDarkSideDSPTest PRODUCT_NAME "VocalDarkSideDSPTest")
    target_sources(VocalDarkSideDSPTest PRIVATE tools/DSPTest.cpp)
    target_include_directories(VocalDarkSideDSPTest PRIVATE Source)
    target_compile_definitions(VocalDarkSideDSPTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(VocalDarkSideDSPTest PRIVATE juce::juce_dsp
        juce::juce_recommended_config_flags)
endif()
