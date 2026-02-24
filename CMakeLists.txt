cmake_minimum_required(VERSION 3.20)

project(VoiceAutotune VERSION 1.0.0)

# Disable VST2 backward compatibility globally to fix VST3 build error
add_compile_definitions(JUCE_VST3_CAN_REPLACE_VST2=0)

set(JUCE_VST3_CAN_REPLACE_VST2 0)

# Deshabilitar verificaciones de iteradores de MSVC en Debug
# JUCE usa std::vector internamente de formas que disparan falsos positivos
# _ITERATOR_DEBUG_LEVEL=0 desactiva esas verificaciones costosas
if(MSVC)
    add_compile_definitions($<$<CONFIG:Debug>:_ITERATOR_DEBUG_LEVEL=0>)
endif()

# Incluir JUCE (directo desde ZIP para evitar fallas de Git en Windows)
include(FetchContent)
FetchContent_Declare(
    juce
    URL https://github.com/juce-framework/JUCE/archive/refs/tags/8.0.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP true
)
FetchContent_MakeAvailable(juce)

# Dummy include to avoid VST2 missing SDK error (includes pluginterfaces)
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

# Definir el plugin de Audio
juce_add_plugin(VoiceAutotune
    COMPANY_NAME "BenjaStudio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Benj
    PLUGIN_CODE OpTu
    FORMATS Standalone VST3 AU
    PRODUCT_NAME "OpenTune"
    ICON_BIG "Source/assets/opentune_icono.png"
)

# Embeber las imagenes en código fuente para evadir el bug de memoria (imagenes pequenas)
juce_add_binary_data(VoiceAutotune_BinaryData
    HEADER_NAME "BinaryData.h"
    NAMESPACE BinaryData
    SOURCES
        "Source/assets/opentune_icono.png"
        "Source/assets/opentune_banner.png"
        "Source/assets/opentune.gif"
)

# Activar la generación del archivo JuceHeader.h (requerido por JUCE)
juce_generate_juce_header(VoiceAutotune)

# Agregar los archivos fuente
target_sources(VoiceAutotune
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/ModernLookAndFeel.h
)

# Ligar JUCE y otras librerías necesarias
target_link_libraries(VoiceAutotune
    PRIVATE
        VoiceAutotune_BinaryData
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
)

# Aplicar la redefinición al wrapper específico VST3 ya que JUCE no lo hereda siempre
if (TARGET VoiceAutotune_VST3)
    target_compile_definitions(VoiceAutotune_VST3 PRIVATE JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
endif()
