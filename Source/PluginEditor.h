#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "ModernLookAndFeel.h"
#include <BinaryData.h>

class VozTuneAudioProcessorEditor  : public juce::AudioProcessorEditor,
                                     private juce::Timer
{
public:
    VozTuneAudioProcessorEditor (VozTuneAudioProcessor&);
    ~VozTuneAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;
    void mouseDown(const juce::MouseEvent& e) override;

private:
    VozTuneAudioProcessor& audioProcessor;

    // ---- Splash Screen Animada ----
    juce::Image logoImage;
    juce::Image splashImage;          // Banner PNG de presentacion
    float splashAlpha    = 0.0f;      // Fade-in/fade-out
    float animPhase      = 0.0f;      // Fase para particulas y grid
    bool  showSplash     = true;
    int   splashTimerCount = 0;

    // Look And Feel Premium
    ModernLookAndFeel modernLF;

    // Componentes de la interfaz
    juce::Slider retuneSlider;
    juce::Slider humanizeSlider;
    juce::Slider reverbSlider;
    juce::Slider delaySlider;
    
    // NUEVOS CONTROLES
    juce::ToggleButton bypassButton { "ON / OFF" };
    juce::Slider gainSlider;
    juce::Label gainLabel { "GainLabel", "Volumen" };
    
    juce::ComboBox scaleComboBox;
    juce::ComboBox keyComboBox;
    juce::ComboBox themeComboBox;

    juce::Label retuneLabel { "RetuneLabel", "Retune Speed" };
    juce::Label humanizeLabel { "HumanizeLabel", "Humanize" };
    juce::Label reverbLabel { "ReverbLabel", "Reverb" };
    juce::Label delayLabel { "DelayLabel", "Delay" };
    juce::Label keyLabel { "KeyLabel", "Key (Tono)" };
    juce::Label scaleLabel { "ScaleLabel", "Scale" };
    juce::Label themeLabel { "ThemeLabel", "Color Theme" };

    // Para vincular la interfaz grafica con las variables del DSP
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<SliderAttachment> retuneAttachment;
    std::unique_ptr<SliderAttachment> humanizeAttachment;
    std::unique_ptr<SliderAttachment> reverbAttachment;
    std::unique_ptr<SliderAttachment> delayAttachment;
    
    std::unique_ptr<SliderAttachment> gainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    
    std::unique_ptr<ComboBoxAttachment> keyAttachment;
    std::unique_ptr<ComboBoxAttachment> scaleAttachment;
    std::unique_ptr<ComboBoxAttachment> themeAttachment;

    void endSplash();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VozTuneAudioProcessorEditor)
};
