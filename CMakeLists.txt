cmake_minimum_required(VERSION 3.20)

project(VoiceAutotune VERSION 1.0.0)

# Incluir JUCE (directo desde ZIP para evitar fallas de Git en Windows)
include(FetchContent)
FetchContent_Declare(
    juce
    URL https://github.com/juce-framework/JUCE/archive/refs/tags/8.0.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP true
)
FetchContent_MakeAvailable(juce)

# Definir el plugin de Audio
juce_add_plugin(VoiceAutotune
    COMPANY_NAME "BenjaStudio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE Benj
    PLUGIN_CODE OpTu
    FORMATS Standalone VST3 AU
    PRODUCT_NAME "OpenTune"
    ICON_BIG "opentune_icono.png"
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
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
