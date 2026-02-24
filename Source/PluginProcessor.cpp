#include "PluginProcessor.h"
#include "PluginEditor.h"

#ifdef _WIN32
#include <crtdbg.h>
#endif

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
    // Redirigir todos los asertos de MSVC a STDERR y evitar que congelen el programa con un Popup.
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE | _CRTDBG_MODE_DEBUG);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
#endif

    juce::Logger::writeToLog("VozTuneAudioProcessor::VozTuneAudioProcessor() finished successfully");
}

VozTuneAudioProcessor::~VozTuneAudioProcessor() {}

const juce::String VozTuneAudioProcessor::getName() const { return JucePlugin_Name; }
bool VozTuneAudioProcessor::acceptsMidi() const { return false; }
bool VozTuneAudioProcessor::producesMidi() const { return false; }
bool VozTuneAudioProcessor::isMidiEffect() const { return false; }
double VozTuneAudioProcessor::getTailLengthSeconds() const { return 0.0; }
int VozTuneAudioProcessor::getNumPrograms() { return 1; }
int VozTuneAudioProcessor::getCurrentProgram() { return 0; }
void VozTuneAudioProcessor::setCurrentProgram (int index) {}
const juce::String VozTuneAudioProcessor::getProgramName (int index) { return {}; }
void VozTuneAudioProcessor::changeProgramName (int index, const juce::String& newName) {}

void VozTuneAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    
    // Configurar Buffer del Granulador a 1 Segundo (Sobrado)
    delayBuffer.clearQuick();
    delayBuffer.insertMultiple(0, 0.0f, (int)sampleRate);
    writeIndex = 0;
    
    // Inicializar cabezas lectoras espaciadas por el tamaño del grano
    grainSizeSamples = sampleRate * 0.08f; // 80 ms de ventana de voz
    readIndex1 = 0;
    readIndex2 = grainSizeSamples * 0.5f; // Desfasada a la mitad para crossfade

    // Instanciar Echo Buffer y Reverb
    echoBuffer.clearQuick();
    echoBuffer.insertMultiple(0, 0.0f, (int)(sampleRate * 2.0)); // 2 Segundos Máximos
    echoWriteIndex = 0;

    reverb.setSampleRate(sampleRate);
}

void VozTuneAudioProcessor::releaseResources()
{
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool VozTuneAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif
    return true;
  #endif
}
#endif

void VozTuneAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    // Limpiar salidas inactivas
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());
        
    // Protección de seguridad para buffers aún no inicializados
    if (delayBuffer.isEmpty() || echoBuffer.isEmpty() || currentSampleRate <= 0.0)
        return;

    // --- LEER NUESTROS BOTONES ---
    float gainDB = apvts.getRawParameterValue("GAIN")->load();
    bool bypass = apvts.getRawParameterValue("BYPASS")->load() > 0.5f;
    float gainLinear = juce::Decibels::decibelsToGain(gainDB);

    // Canal Mono de Micrófono (Asumiremos que todo entra por Input 0)
    if (totalNumInputChannels > 0)
    {
        auto* channelData = buffer.getWritePointer(0);

        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            float currentSample = channelData[sample];

            // Aplicar Autotune / Ganancia si NO estamos Bypass (Apagados)
            if (!bypass && currentSampleRate > 0.0) 
            {
                currentSample *= gainLinear;
                
                // --- 1. DETECTOR DE PITCH (Mejorado con Noise Gate) ---
                if (std::abs(currentSample) > 0.005f) // Noise Gate: Ignorar silencio/ruido bajo, previene AutoTune Random
                {
                    if (lastSample <= 0.0f && currentSample > 0.0f) // Subida de onda (Zero Crossing)
                    {
                        if (framesSinceZero > 0)
                        {
                            float estimatedHz = currentSampleRate / (float)framesSinceZero;
                            // Rango de voz humana aproximado estricto (60hz a 800hz) para evitar errores del algoritmo
                            if (estimatedHz > 60.0f && estimatedHz < 800.0f) {
                                // Simple Low-Pass filtro mental para no saltar bruscamente si el medidor se equivoca
                                currentPitchHz = (currentPitchHz * 0.2f) + (estimatedHz * 0.8f);
                            }
                        }
                        framesSinceZero = 0;
                    }
                    else {
                        framesSinceZero++;
                        if (framesSinceZero > currentSampleRate) framesSinceZero = 0; // Prevenir desbordamiento si hay pausas
                    }
                }
                lastSample = currentSample;

                // --- 2. SNAP A LA NOTA / ESCALA ---
                int currentKey = apvts.getRawParameterValue("KEY")->load();
                int currentScale = apvts.getRawParameterValue("SCALE")->load();
                float retuneSpeed = apvts.getRawParameterValue("RETUNE")->load(); // 0 a 100ms
                
                if (currentPitchHz > 60.0f) {
                    float idealPitch = snapToScale(currentPitchHz, currentKey, currentScale);
                    
                    // Suavizado del Retune Speed con decaimiento exponencial correcto
                    float smoothing = std::pow(0.5f, 100.0f / (retuneSpeed + 1.0f)); 
                    if (retuneSpeed < 1.0f) smoothing = 0.0f; // T-Pain instantáneo
                    
                    targetPitchHz = (targetPitchHz * smoothing) + (idealPitch * (1.0f - smoothing));
                }

                // --- 3. PITCH SHIFTER GRANULAR ---
                float pitchShiftRatio = 1.0f;
                // Limitar el Ratio para que la voz no "Rompa" (Glitches excesivos si desafinas por mucho)
                if (currentPitchHz > 60.0f && targetPitchHz > 60.0f) {
                     pitchShiftRatio = targetPitchHz / currentPitchHz;
                     if(pitchShiftRatio > 1.5f) pitchShiftRatio = 1.5f; // Limite Capping
                     if(pitchShiftRatio < 0.6f) pitchShiftRatio = 0.6f;
                }
                
                // Guardar voz original en el delay buffer circular
                size_t bs = delayBuffer.size();
                delayBuffer.set(writeIndex % bs, currentSample);

                // Leer de cabezal 1
                size_t r1_int = ((size_t)readIndex1) % bs;
                float frag1 = delayBuffer[r1_int];
                
                // Leer de cabezal 2
                size_t r2_int = ((size_t)readIndex2) % bs;
                float frag2 = delayBuffer[r2_int];
                
                // Calcular envolvente (Windowing hanning invertido) para evitar clicks
                float phase1 = std::fmod((float)writeIndex - readIndex1 + (float)bs, (float)bs) / grainSizeSamples;
                float phase2 = std::fmod((float)writeIndex - readIndex2 + (float)bs, (float)bs) / grainSizeSamples;
                if (phase1 > 1.0f) phase1 = 1.0f;
                if (phase2 > 1.0f) phase2 = 1.0f;
                
                float window1 = std::sin(phase1 * juce::MathConstants<float>::pi);
                float window2 = std::sin(phase2 * juce::MathConstants<float>::pi);

                // Mezcla de grains (Voz Shifteada)
                currentSample = (frag1 * window1) + (frag2 * window2);

                // Avanzar punteros de lectura basados en el Ratio
                readIndex1 += pitchShiftRatio;
                readIndex2 += pitchShiftRatio;

                int bufferSize = (int)bs;
                
                // Reciclar granos si la cabeza se aleja o alcanza al grabador
                while (readIndex1 >= bufferSize) readIndex1 -= bufferSize;
                while (readIndex2 >= bufferSize) readIndex2 -= bufferSize;

                // Avanzar escirtura
                writeIndex++;
                if (writeIndex >= bufferSize) writeIndex = 0;

                // --- 4. EFECTOS (DELAY Y REVERB) ---
                float delayMixVal = apvts.getRawParameterValue("DELAY_MIX")->load();
                float reverbMixVal = apvts.getRawParameterValue("REVERB_MIX")->load();

                // DELAY SIMPLE (Ping Pong/Echo de un cuarto de segundo)
                if (delayMixVal > 0.0f) {
                    size_t es = echoBuffer.size();
                    float delayTimeSamples = currentSampleRate * 0.35f; // Eco a 350ms
                    int echoReadIndex = echoWriteIndex - (int)delayTimeSamples;
                    while (echoReadIndex < 0) echoReadIndex += es;

                    float delayedSample = echoBuffer[echoReadIndex % es];
                    float delayMixLinear = delayMixVal / 100.0f;

                    // Agregar señal original al buffer para repetir, con feedback al 40%
                    echoBuffer.set((int)(echoWriteIndex % es), currentSample + (delayedSample * 0.4f));
                    
                    // Mezclar retraso al principal
                    currentSample += (delayedSample * delayMixLinear);

                    echoWriteIndex++;
                    if (echoWriteIndex >= (int)es) echoWriteIndex = 0;
                }

                // REVERBERACION
                if (reverbMixVal > 0.0f) {
                    reverbParams.roomSize = 0.8f;
                    reverbParams.damping = 0.5f;
                    reverbParams.wetLevel = reverbMixVal / 100.0f;
                    reverbParams.dryLevel = 1.0f - (reverbParams.wetLevel * 0.5f);
                    reverb.setParameters(reverbParams);
                    // (La reverb la aplicaremos en el estéreo al final para evitar arruinar el osciloscopio 1 canal Mono)
                }

            }

            // Capturar la onda para que el Visualizador (Osciloscopio) pueda dibujarla
            int index = scopeIndex.load(std::memory_order_relaxed);
            scopeData[index] = currentSample;
            scopeIndex.store((index + 1) % 512, std::memory_order_relaxed);

            // Replicar nuestra voz Mono a Sterero (Izquierda y Derecha de los audífonos)
            for (int channel = 0; channel < totalNumInputChannels; ++channel)
            {
                buffer.getWritePointer(channel)[sample] = currentSample;
            }
        }
        
        // PROCESAMIENTO REVERB AL BLOQUE ESTEREO COMPLETO
        if (!bypass) {
            float reverbCheck = apvts.getRawParameterValue("REVERB_MIX")->load();
            if (reverbCheck > 0.0f) {
                float* const* audioChannels = buffer.getArrayOfWritePointers();
                if (totalNumInputChannels == 1) {
                    reverb.processMono(audioChannels[0], buffer.getNumSamples());
                } else {
                    reverb.processStereo(audioChannels[0], audioChannels[1], buffer.getNumSamples());
                }
            }
        }
    }
}

// Implementación matemática del Snapper (Selección de Nota de Escala)
float VozTuneAudioProcessor::snapToScale(float detectedHz, int currentKey, int currentScale)
{
    if (detectedHz <= 0.0f) return detectedHz;
    
    // Obtenemos nota decimal
    double exactMidi = freqToMidi(detectedHz);
    int roundedMidi = (int)std::round(exactMidi);
    
    // Diccionarios Musicales
    int scaleStepsMajor[7] = { 0, 2, 4, 5, 7, 9, 11 };
    int scaleStepsMinor[7] = { 0, 2, 3, 5, 7, 8, 10 };
    int* selectedScale = (currentScale == 0) ? scaleStepsMajor : scaleStepsMinor;

    // Si es cromático (12 notas), empata al Midi más cercano literal
    if (currentScale == 2) return (float)midiToFreq(roundedMidi);

    // Si hay restricción (Mayor/Menor), forzarla a una nota permitida
    int closestMidi = -1;
    int minDistance = 999;

    for (int i = 0; i < 7; ++i)
    {
        // Calcular que nota del piano es sumada a la base
        int targetNote = (currentKey + selectedScale[i]) % 12; 
        
        // Comparar en la misma octava
        int octavesToMove = (roundedMidi / 12);
        int testMidi = (octavesToMove * 12) + targetNote;
        
        // Ajustar la nota comprobada si estaba por debajo/encima comparada con 'round'
        if (std::abs((testMidi - 12) - roundedMidi) < std::abs(testMidi - roundedMidi)) testMidi -= 12;
        if (std::abs((testMidi + 12) - roundedMidi) < std::abs(testMidi - roundedMidi)) testMidi += 12;

        int dist = std::abs(testMidi - roundedMidi);
        if (dist < minDistance) {
            minDistance = dist;
            closestMidi = testMidi;
        }
    }
    
    return (float)midiToFreq(closestMidi);
}

bool VozTuneAudioProcessor::hasEditor() const { return true; }
juce::AudioProcessorEditor* VozTuneAudioProcessor::createEditor() { return new VozTuneAudioProcessorEditor (*this); }

void VozTuneAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // Guardar estado de knobs
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void VozTuneAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // Cargar estado de knobs guardado
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessorValueTreeState::ParameterLayout VozTuneAudioProcessor::createParameterLayout()
{
    // Enable logging
    juce::File logFile = juce::File::getSpecialLocation(juce::File::userDesktopDirectory).getChildFile("juce_crash_log.txt");
    juce::Logger::setCurrentLogger(new juce::FileLogger(logFile, "Autotune Startup Log"));
    juce::Logger::writeToLog("--- Starting createParameterLayout ---");

    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    juce::Logger::writeToLog("Adding BYPASS...");
    layout.add(std::make_unique<juce::AudioParameterBool>("BYPASS", "Apagar/Bypass", false));
    juce::Logger::writeToLog("Adding GAIN...");
    layout.add(std::make_unique<juce::AudioParameterFloat>("GAIN", "Volumen", -24.0f, 12.0f, 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>("RETUNE", "Retune Speed", 0.0f, 100.0f, 20.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("HUMANIZE", "Humanize", 0.0f, 100.0f, 10.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("REVERB_MIX", "Reverb", 0.0f, 100.0f, 20.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("DELAY_MIX", "Delay", 0.0f, 100.0f, 0.0f));

    layout.add(std::make_unique<juce::AudioParameterChoice>("SCALE", "Scale", juce::StringArray{"Major", "Minor", "Chromatic"}, 0));
    layout.add(std::make_unique<juce::AudioParameterChoice>("KEY", "Key", juce::StringArray{"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}, 0));
    juce::Logger::writeToLog("Adding THEME...");
    layout.add(std::make_unique<juce::AudioParameterChoice>("THEME", "Theme", juce::StringArray{"Tech / Audio Digital", "Sobria / Tecnológica", "Premium / Musical"}, 0));

    juce::Logger::writeToLog("--- Finished createParameterLayout ---");
    return layout;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VozTuneAudioProcessor();
}
