#pragma once

#include <JuceHeader.h>

class VozTuneAudioProcessor  : public juce::AudioProcessor
{
public:
    VozTuneAudioProcessor();
    ~VozTuneAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Nuestro gestor de parámetros (botones y perillas sincronizados)
    juce::AudioProcessorValueTreeState apvts;

    // Buffer visual para el Osciloscopio (512 muestras)
    float scopeData[512] { 0.0f };
    std::atomic<int> scopeIndex { 0 };

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    
    // ------ VARIABLES PARA EL AUTOTUNE DSP ------ //
    double currentSampleRate = 44100.0;
    
    // Detector de Pitch (Zero Crossing ultrarrápido)
    int framesSinceZero = 0;
    float currentPitchHz = 0.0f;
    float targetPitchHz = 0.0f;
    float lastSample = 0.0f;
    
    // Pitch Shifter (Granular Delay Line)
    juce::Array<float> delayBuffer;
    int writeIndex = 0;
    float readIndex1 = 0.0f;
    float readIndex2 = 0.0f;
    float grainSizeSamples = 2000.0f; // Tamaño del "grano" de voz
    
    // Funciones matemáticas auxiliares
    float snapToScale(float detectedHz, int currentKey, int currentScale);
    double midiToFreq(double midiNote) { return 440.0 * std::pow(2.0, (midiNote - 69.0) / 12.0); }
    double freqToMidi(double freq) { return 69.0 + 12.0 * std::log2(freq / 440.0); }

    // Efectos Post-Procesamiento (Reverb y Delay)
    juce::Reverb reverb;
    juce::Reverb::Parameters reverbParams;
    
    juce::Array<float> echoBuffer;
    int echoWriteIndex = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VozTuneAudioProcessor)
};
