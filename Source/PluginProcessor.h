#pragma once

#include <JuceHeader.h>

// ============================================================
//  Preset de voz: configuracion DSP completa para cada modelo
// ============================================================
struct VoicePreset
{
    const char* name;
    float pitchSemitones;   // Desplazamiento de pitch en semitonos (-24 a +24)
    float robotFreq;         // Frecuencia del ring modulator Hz (0 = desactivado)
    float robotAmount;       // Mezcla del ring mod (0-1)
    float distortion;        // Distorsion suave tanh (0-1)
    float reverbMix;         // Reverb automatica (0-100)
    float echoMix;           // Echo automatico (0-100)
    float vibratoRate;       // Hz del LFO de vibrato (0 = desactivado)
    float vibratoDepth;      // Profundidad vibrato en semitonos
};

static const VoicePreset kVoicePresets[20] = {
//   Nombre             pitch  robFreq  robAmt dist  rev  echo vibRate vibDep
    { "Normal",              0,    0,    0.0f, 0.0f,  0,   0,   0.0f,  0.0f },
    { "Darth Vader",         -8,   50,   0.5f, 0.3f,  60,  20,  0.0f,  0.0f },
    { "Helio",               +10,  0,    0.0f, 0.0f,  0,   0,   0.0f,  0.0f },
    { "Robot",               0,    200,  0.8f, 0.0f,  20,  0,   0.0f,  0.0f },
    { "Voz Profunda",        -5,   0,    0.0f, 0.0f,  15,  0,   0.0f,  0.0f },
    { "Ardilla",             +10,  0,    0.0f, 0.0f,  5,   0,   5.0f,  0.5f },
    { "Monstruo",            -10,  80,   0.4f, 0.6f,  40,  10,  0.0f,  0.0f },
    { "Alien",               +4,   150,  0.6f, 0.0f,  25,  15,  3.0f,  1.5f },
    { "Radio Antigua",       0,    0,    0.0f, 0.5f,  0,   0,   0.0f,  0.0f },
    { "Fantasma",            +2,   0,    0.0f, 0.0f,  70,  30,  1.0f,  2.0f },
    { "Demonio",             -12,  60,   0.7f, 0.8f,  50,  25,  0.0f,  0.0f },
    { "Angel",               +5,   0,    0.0f, 0.0f,  50,  10,  5.0f,  0.3f },
    { "Caricatura",          +8,   0,    0.0f, 0.0f,  10,  5,   8.0f,  1.0f },
    { "Anciano",             -3,   0,    0.0f, 0.2f,  20,  0,   6.0f,  0.5f },
    { "Gigante",             -12,  0,    0.0f, 0.0f,  30,  20,  0.0f,  0.0f },
    { "Submarino",           -2,   300,  0.3f, 0.0f,  60,  0,   0.5f,  0.5f },
    { "Cueva",               0,    0,    0.0f, 0.0f,  85,  40,  0.0f,  0.0f },
    { "Cibernetico",         0,    120,  0.9f, 0.4f,  30,  20,  2.0f,  1.0f },
    { "Narrador Epico",      -4,   0,    0.0f, 0.1f,  55,  30,  0.0f,  0.0f },
    { "Extraterrestre",      +7,   220,  0.7f, 0.2f,  35,  40,  4.0f,  2.0f }
};

static const int kNumVoicePresets = 20;

// ============================================================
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

    juce::AudioProcessorValueTreeState apvts;

    // Buffer visual para el osciloscopio
    float scopeData[512] { 0.0f };
    std::atomic<int> scopeIndex { 0 };

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // ====================================================
    //  DSP CORE
    // ====================================================
    double currentSampleRate = 44100.0;

    // --- Autocorrelacion pitch detection ---
    static constexpr int kAnalysisSize = 2048;
    float analysisBuffer[kAnalysisSize] { 0.0f };
    int   analysisWritePos  = 0;
    int   analysisFrameCount= 0;

    float detectedPitchHz = 0.0f;
    float targetPitchHz   = 0.0f;
    float pitchRatio      = 1.0f;    // Autotune ratio

    float detectPitchAutocorrelation();

    // --- Ring buffer resampling ---
    static constexpr int kRingSize = 65536;
    float ringBuffer[kRingSize] { 0.0f };
    int   ringWritePos = 0;
    float ringReadPos  = 0.0f;

    float readRingLinear(float pos) const;

    // --- Escala ---
    float snapToScale(float hz, int key, int scale);
    static double midiToFreq(double m) { return 440.0 * std::pow(2.0,(m-69.0)/12.0); }
    static double freqToMidi(double f)  { return 69.0  + 12.0 * std::log2(f/440.0); }

    // --- Voice Model DSP state ---
    float robotPhase   = 0.0f;  // Ring modulator phase
    float vibratoPhase = 0.0f;  // LFO vibrato phase

    // --- Efectos ---
    juce::Reverb reverb;
    juce::Reverb::Parameters reverbParams;

    juce::Array<float> echoBuffer;
    int echoWriteIndex = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VozTuneAudioProcessor)
};
