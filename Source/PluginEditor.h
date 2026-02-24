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

    // ---- Splash ----
    juce::Image logoImage;
    juce::Image splashImage;
    float splashAlpha     = 0.0f;
    float animPhase       = 0.0f;
    bool  showSplash      = true;
    int   splashTimerCount= 0;

    // ---- Look & Feel ----
    ModernLookAndFeel modernLF;

    // ---- Tab actual ----
    int activeTab = 0;  // 0 = Autotune, 1 = Voice Changer
    juce::TextButton tabAutotuneBtn { "AUTOTUNE" };
    juce::TextButton tabVoiceBtn    { "VOICE CHANGER" };

    // ====================================================
    //  TAB 0: AUTOTUNE
    // ====================================================
    juce::Slider retuneSlider;
    juce::Slider humanizeSlider;
    juce::Slider reverbSlider;
    juce::Slider delaySlider;

    juce::ToggleButton bypassButton { "ON / OFF" };
    juce::Slider gainSlider;
    juce::Label gainLabel { "GainLabel", "Volumen" };

    juce::ComboBox scaleComboBox;
    juce::ComboBox keyComboBox;
    juce::ComboBox themeComboBox;

    juce::Label retuneLabel   { "", "Retune Speed" };
    juce::Label humanizeLabel { "", "Humanize" };
    juce::Label reverbLabel   { "", "Reverb" };
    juce::Label delayLabel    { "", "Delay" };
    juce::Label keyLabel      { "", "Key" };
    juce::Label scaleLabel    { "", "Scale" };
    juce::Label themeLabel    { "", "Theme" };

    // ====================================================
    //  TAB 1: VOICE CHANGER
    // ====================================================
    // 20 botones de preset de voz
    juce::OwnedArray<juce::TextButton> voiceButtons;
    int selectedVoice = 0;

    // Pitch Shift slider
    juce::Slider pitchShiftSlider;
    juce::Label  pitchShiftLabel { "", "Pitch Shift" };

    // Virtual Mic button
    juce::TextButton virtualMicButton { "ACTIVAR VIRTUAL MIC" };
    juce::Label virtualMicStatusLabel;
    bool virtualMicActive = false;

    // ====================================================
    //  Attachments DSP <-> GUI
    // ====================================================
    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<SliderAttachment>   retuneAttachment;
    std::unique_ptr<SliderAttachment>   humanizeAttachment;
    std::unique_ptr<SliderAttachment>   reverbAttachment;
    std::unique_ptr<SliderAttachment>   delayAttachment;
    std::unique_ptr<SliderAttachment>   gainAttachment;
    std::unique_ptr<SliderAttachment>   pitchShiftAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    std::unique_ptr<ComboBoxAttachment> keyAttachment;
    std::unique_ptr<ComboBoxAttachment> scaleAttachment;
    std::unique_ptr<ComboBoxAttachment> themeAttachment;

    void endSplash();
    void activateVirtualMic();
    void setTab(int tab);
    void selectVoicePreset(int index);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VozTuneAudioProcessorEditor)
};
