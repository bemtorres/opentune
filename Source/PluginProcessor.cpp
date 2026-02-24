#include "PluginProcessor.h"
#include "PluginEditor.h"

#ifdef _WIN32
#include <crtdbg.h>
#endif

// ============================================================
VozTuneAudioProcessor::VozTuneAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
       apvts (*this, nullptr, "Parameters", createParameterLayout())
#endif
{
#ifdef _WIN32
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE | _CRTDBG_MODE_DEBUG);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
#endif
    std::fill(std::begin(analysisBuffer), std::end(analysisBuffer), 0.0f);
    std::fill(std::begin(ringBuffer),     std::end(ringBuffer),     0.0f);
    std::fill(std::begin(scopeData),      std::end(scopeData),      0.0f);
}

VozTuneAudioProcessor::~VozTuneAudioProcessor() {}

// ============================================================
void VozTuneAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    ringWritePos = 0;
    ringReadPos  = 0.0f;
    pitchRatio   = 1.0f;
    robotPhase   = 0.0f;
    vibratoPhase = 0.0f;

    analysisWritePos    = 0;
    analysisFrameCount  = 0;
    detectedPitchHz     = 0.0f;
    targetPitchHz       = 0.0f;

    echoBuffer.clearQuick();
    echoBuffer.insertMultiple(0, 0.0f, (int)(sampleRate * 2.0));
    echoWriteIndex = 0;

    reverb.setSampleRate(sampleRate);
    juce::ignoreUnused(samplesPerBlock);
}

void VozTuneAudioProcessor::releaseResources() {}

// ============================================================
//  Autocorrelacion normalizada (YIN-simple)
// ============================================================
float VozTuneAudioProcessor::detectPitchAutocorrelation()
{
    int lagMin = (int)(currentSampleRate / 800.0);
    int lagMax = (int)(currentSampleRate / 70.0);
    lagMin = juce::jmax(2, lagMin);
    lagMax = juce::jmin(kAnalysisSize / 2, lagMax);

    // Energia RMS para noise gate
    float energy = 0.0f;
    for (int i = 0; i < kAnalysisSize; ++i)
        energy += analysisBuffer[i] * analysisBuffer[i];
    if (energy / (float)kAnalysisSize < 0.0002f)
        return 0.0f;

    float bestCorr = -1.0f;
    int   bestLag  = lagMin;

    for (int lag = lagMin; lag <= lagMax; ++lag)
    {
        double num = 0.0, d1 = 0.0, d2 = 0.0;
        int n = kAnalysisSize - lag;
        for (int i = 0; i < n; ++i)
        {
            float x = analysisBuffer[(analysisWritePos + i) % kAnalysisSize];
            float y = analysisBuffer[(analysisWritePos + i + lag) % kAnalysisSize];
            num += (double)x * y;
            d1  += (double)x * x;
            d2  += (double)y * y;
        }
        double denom = std::sqrt(d1 * d2);
        float corr = (denom > 0.0) ? (float)(num / denom) : 0.0f;
        if (corr > bestCorr) { bestCorr = corr; bestLag = lag; }
    }

    if (bestCorr < 0.6f) return 0.0f;
    return (float)(currentSampleRate / (double)bestLag);
}

// ============================================================
//  Ring buffer lectura con interpolacion lineal
// ============================================================
float VozTuneAudioProcessor::readRingLinear(float pos) const
{
    int i0 = (int)pos & (kRingSize - 1);
    int i1 = (i0 + 1) & (kRingSize - 1);
    float frac = pos - std::floor(pos);
    return ringBuffer[i0] * (1.0f - frac) + ringBuffer[i1] * frac;
}

// ============================================================
//  Snap a la escala
// ============================================================
float VozTuneAudioProcessor::snapToScale(float hz, int key, int scale)
{
    static const int major[]     = {0,2,4,5,7,9,11};
    static const int minor[]     = {0,2,3,5,7,8,10};
    static const int chromatic[] = {0,1,2,3,4,5,6,7,8,9,10,11};

    const int* pat = chromatic;
    int len = 12;
    if (scale == 0) { pat = major; len = 7; }
    if (scale == 1) { pat = minor; len = 7; }

    double midi = freqToMidi(hz);
    double best = std::round(midi);
    double bestDist = std::abs(midi - best);

    for (int oct = -2; oct <= 2; ++oct)
        for (int si = 0; si < len; ++si)
        {
            double cand = (double)key + pat[si] + oct * 12.0;
            double dist = std::abs(midi - cand);
            if (dist < bestDist) { bestDist = dist; best = cand; }
        }

    return (float)midiToFreq(best);
}

// ============================================================
#ifndef JucePlugin_PreferredChannelConfigurations
bool VozTuneAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused(l); return true;
  #else
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::mono() &&
        l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
   #if ! JucePlugin_IsSynth
    if (l.getMainOutputChannelSet() != l.getMainInputChannelSet())
        return false;
   #endif
    return true;
  #endif
}
#endif

// ============================================================
//  PROCESS BLOCK
// ============================================================
void VozTuneAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                           juce::MidiBuffer& /*midi*/)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalIn  = getTotalNumInputChannels();
    auto totalOut = getTotalNumOutputChannels();
    int  N = buffer.getNumSamples();

    for (int i = totalIn; i < totalOut; ++i)
        buffer.clear(i, 0, N);

    if (totalIn == 0) return;

    // ── Leer parametros del APVTS ────────────────────────────
    float gainDB     = apvts.getRawParameterValue("GAIN")->load();
    bool  bypass     = apvts.getRawParameterValue("BYPASS")->load() > 0.5f;
    int   key        = (int)apvts.getRawParameterValue("KEY")->load();
    int   scale      = (int)apvts.getRawParameterValue("SCALE")->load();
    float retune     = apvts.getRawParameterValue("RETUNE")->load();
    float gainLinear = juce::Decibels::decibelsToGain(gainDB);

    // Voice Changer
    int   voiceModel     = (int)apvts.getRawParameterValue("VOICE_MODEL")->load();
    float pitchShiftSemi = apvts.getRawParameterValue("PITCH_SHIFT")->load();

    // Cargar preset de voz
    const VoicePreset& preset = kVoicePresets[juce::jlimit(0, kNumVoicePresets-1, voiceModel)];

    // Semitones totales = pitch shift manual + preset offset
    float totalSemiOffset = pitchShiftSemi + preset.pitchSemitones;
    float pitchOffsetRatio = std::pow(2.0f, totalSemiOffset / 12.0f);

    auto* inData  = buffer.getReadPointer(0);
    auto* outData = buffer.getWritePointer(0);

    // ── 1. Alimentar buffer de analisis ──────────────────────
    for (int s = 0; s < N; ++s)
    {
        analysisBuffer[analysisWritePos] = inData[s];
        analysisWritePos = (analysisWritePos + 1) % kAnalysisSize;
    }
    analysisFrameCount += N;

    // ── 2. Deteccion de pitch (cada 256 muestras) ────────────
    if (!bypass && voiceModel == 0 && analysisFrameCount >= 256)
    {
        // Solo activar autotune en modo Normal (voice model 0)
        // En otros modos el pitch shift es fijo del preset
        analysisFrameCount = 0;
        float raw = detectPitchAutocorrelation();

        if (raw > 60.0f && raw < 800.0f)
        {
            if (detectedPitchHz < 60.0f)
                detectedPitchHz = raw;
            else
                detectedPitchHz = detectedPitchHz * 0.3f + raw * 0.7f;

            float ideal = snapToScale(detectedPitchHz, key, scale);
            float alpha = (retune < 1.0f) ? 1.0f :
                1.0f - std::exp(-1.0f / (retune * 0.001f * (float)currentSampleRate / 256.0f));
            targetPitchHz = targetPitchHz + alpha * (ideal - targetPitchHz);

            if (detectedPitchHz > 60.0f && targetPitchHz > 60.0f)
            {
                float r = juce::jlimit(0.5f, 2.0f, targetPitchHz / detectedPitchHz);
                pitchRatio = pitchRatio * 0.85f + r * 0.15f;
            }
            else pitchRatio = pitchRatio * 0.95f + 1.0f * 0.05f;
        }
        else
        {
            detectedPitchHz = 0.0f;
            pitchRatio = pitchRatio * 0.98f + 1.0f * 0.02f;
        }
    }
    else if (voiceModel != 0)
    {
        analysisFrameCount = 0;
        // Sin autotune - pitch ratio = 1 (el offset se aplica separado)
        pitchRatio = 1.0f;
    }

    // ── 3. Pitch Shift via ring buffer resampling ─────────────
    const float kLook = (float)(currentSampleRate * 0.020f);
    if (ringReadPos < 1.0f && ringWritePos == 0)
        ringReadPos = (float)(kRingSize - (int)kLook);

    // Ratio final = autotune ratio * preset/manual pitch offset
    float effectivePitchRatio = pitchRatio * pitchOffsetRatio;

    for (int s = 0; s < N; ++s)
    {
        float input = inData[s] * gainLinear;
        ringBuffer[ringWritePos & (kRingSize-1)] = input;
        ringWritePos = (ringWritePos + 1) & (kRingSize-1);

        float out = input;

        if (!bypass)
        {
            // ── Vibrato LFO ──────────────────────
            float vibratoMult = 1.0f;
            if (preset.vibratoRate > 0.0f && preset.vibratoDepth > 0.0f)
            {
                vibratoPhase += preset.vibratoRate / (float)currentSampleRate;
                if (vibratoPhase >= 1.0f) vibratoPhase -= 1.0f;
                float lfo = std::sin(vibratoPhase * juce::MathConstants<float>::twoPi);
                vibratoMult = std::pow(2.0f, lfo * preset.vibratoDepth / 12.0f);
            }
            else vibratoPhase = 0.0f;

            float finalRatio = effectivePitchRatio * vibratoMult;

            // ── Leer ring buffer (pitch shift) ───
            out = readRingLinear(ringReadPos);
            ringReadPos += finalRatio;
            if (ringReadPos >= (float)kRingSize) ringReadPos -= (float)kRingSize;

            // Control de distancia read-write
            float dist = (float)ringWritePos - ringReadPos;
            if (dist < 0.0f) dist += (float)kRingSize;
            if (dist < kLook * 0.5f) ringReadPos -= 2.0f;
            else if (dist > kLook * 2.5f) ringReadPos += 2.0f;
            if (ringReadPos < 0.0f) ringReadPos += (float)kRingSize;
            if (ringReadPos >= (float)kRingSize) ringReadPos -= (float)kRingSize;

            // ── Ring Modulator (efecto robot) ────
            if (preset.robotFreq > 0.0f && preset.robotAmount > 0.0f)
            {
                robotPhase += preset.robotFreq / (float)currentSampleRate;
                if (robotPhase >= 1.0f) robotPhase -= 1.0f;
                float ringMod = std::sin(robotPhase * juce::MathConstants<float>::twoPi);
                out = out * (1.0f - preset.robotAmount) + out * ringMod * preset.robotAmount;
            }
            else robotPhase = 0.0f;

            // ── Distorsion suave (tanh) ───────────
            if (preset.distortion > 0.0f)
            {
                float drive = 1.0f + preset.distortion * 12.0f;
                float denom = std::tanh(drive);
                out = std::tanh(out * drive) / (denom > 0.001f ? denom : 0.001f);
            }
        }
        else
        {
            out = input;
        }

        outData[s] = out;

        // Osciloscopio
        int idx = scopeIndex.load(std::memory_order_relaxed);
        scopeData[idx] = out;
        scopeIndex.store((idx + 1) % 512, std::memory_order_relaxed);
    }

    // Replicar mono → todos los canales
    for (int ch = 1; ch < totalOut; ++ch)
        buffer.copyFrom(ch, 0, buffer, 0, 0, N);

    // ── 4. Echo ───────────────────────────────────────────────
    float delayMixParam = apvts.getRawParameterValue("DELAY_MIX")->load();
    // Mezcla: si hay preset activo, usar el mas alto de los dos
    float delayMixVal = (voiceModel > 0)
        ? juce::jmax(delayMixParam, preset.echoMix)
        : delayMixParam;

    if (!bypass && delayMixVal > 0.5f && echoBuffer.size() > 0)
    {
        int es = echoBuffer.size();
        float dt = (float)currentSampleRate * 0.35f;
        float dm = delayMixVal / 100.0f;

        for (int s = 0; s < N; ++s)
        {
            int ri = echoWriteIndex - (int)dt;
            while (ri < 0) ri += es;
            float delayed = echoBuffer[ri % es];
            float dry = outData[s];
            echoBuffer.set(echoWriteIndex % es, dry + delayed * 0.4f);
            outData[s] = dry + delayed * dm;
            echoWriteIndex = (echoWriteIndex + 1) % es;
        }
        for (int ch = 1; ch < totalOut; ++ch)
            buffer.copyFrom(ch, 0, buffer, 0, 0, N);
    }

    // ── 5. Reverb ─────────────────────────────────────────────
    float reverbParam = apvts.getRawParameterValue("REVERB_MIX")->load();
    float reverbVal = (voiceModel > 0)
        ? juce::jmax(reverbParam, preset.reverbMix)
        : reverbParam;

    if (!bypass && reverbVal > 0.5f)
    {
        reverbParams.roomSize  = 0.8f;
        reverbParams.damping   = 0.5f;
        reverbParams.wetLevel  = reverbVal / 100.0f;
        reverbParams.dryLevel  = 1.0f - reverbParams.wetLevel * 0.5f;
        reverb.setParameters(reverbParams);

        float* const* ch = buffer.getArrayOfWritePointers();
        if (totalOut == 1) reverb.processMono(ch[0], N);
        else    reverb.processStereo(ch[0], ch[1], N);
    }
}

// ============================================================
//  Boilerplate
// ============================================================
bool VozTuneAudioProcessor::hasEditor() const  { return true; }
juce::AudioProcessorEditor* VozTuneAudioProcessor::createEditor() { return new VozTuneAudioProcessorEditor(*this); }
const juce::String VozTuneAudioProcessor::getName() const { return JucePlugin_Name; }
bool VozTuneAudioProcessor::acceptsMidi()  const { return false; }
bool VozTuneAudioProcessor::producesMidi() const { return false; }
bool VozTuneAudioProcessor::isMidiEffect() const { return false; }
double VozTuneAudioProcessor::getTailLengthSeconds() const { return 0.0; }
int VozTuneAudioProcessor::getNumPrograms()    { return 1; }
int VozTuneAudioProcessor::getCurrentProgram() { return 0; }
void VozTuneAudioProcessor::setCurrentProgram(int) {}
const juce::String VozTuneAudioProcessor::getProgramName(int) { return {}; }
void VozTuneAudioProcessor::changeProgramName(int, const juce::String&) {}

void VozTuneAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto xml = apvts.copyState().createXml();
    copyXmlToBinary(*xml, dest);
}
void VozTuneAudioProcessor::setStateInformation(const void* data, int size)
{
    auto xml = getXmlFromBinary(data, size);
    if (xml && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

// ============================================================
//  Parametros
// ============================================================
juce::AudioProcessorValueTreeState::ParameterLayout VozTuneAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add(std::make_unique<juce::AudioParameterBool> ("BYPASS",    "Bypass",      false));
    layout.add(std::make_unique<juce::AudioParameterFloat>("GAIN",      "Volumen",     -24.0f, 12.0f, 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("RETUNE",    "Retune Speed",0.0f, 200.0f, 30.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("HUMANIZE",  "Humanize",    0.0f, 100.0f, 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("REVERB_MIX","Reverb",      0.0f, 100.0f, 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("DELAY_MIX", "Delay",       0.0f, 100.0f, 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("PITCH_SHIFT","Pitch Shift",-24.0f, 24.0f, 0.0f));

    layout.add(std::make_unique<juce::AudioParameterChoice>("SCALE", "Scale",
        juce::StringArray{"Mayor", "Menor", "Cromatica"}, 0));
    layout.add(std::make_unique<juce::AudioParameterChoice>("KEY", "Key",
        juce::StringArray{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}, 0));
    layout.add(std::make_unique<juce::AudioParameterChoice>("THEME", "Theme",
        juce::StringArray{"Tech / Audio Digital","Sobria / Tecnologica","Premium / Musical"}, 0));

    // 20 Voice Models
    juce::StringArray voiceNames;
    for (int i = 0; i < kNumVoicePresets; ++i)
        voiceNames.add(kVoicePresets[i].name);
    layout.add(std::make_unique<juce::AudioParameterChoice>("VOICE_MODEL","Voice Model", voiceNames, 0));

    return layout;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VozTuneAudioProcessor();
}
