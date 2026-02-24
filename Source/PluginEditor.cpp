#include "PluginProcessor.h"
#include "PluginEditor.h"

VozTuneAudioProcessorEditor::VozTuneAudioProcessorEditor (VozTuneAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Cargar la imagen del logo y presentacion (GIF) desde el escritorio con rutas locales
    logoImage = juce::ImageCache::getFromFile(juce::File("c:/Users/benja/Desktop/voztune/VoiceAutotune/opentune_icono.png"));
    splashImage = juce::ImageCache::getFromFile(juce::File("c:/Users/benja/Desktop/voztune/VoiceAutotune/opentune.gif"));
    showSplash = true;
    splashTimerCount = 0;

    // Aplicar nuestro diseño personalizado
    setLookAndFeel (&modernLF);

    // Configurar ComboBoxes
    addAndMakeVisible(keyComboBox);
    keyComboBox.addItemList(juce::StringArray{"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}, 1);
    keyComboBox.setJustificationType(juce::Justification::centred);
    
    addAndMakeVisible(scaleComboBox);
    scaleComboBox.addItemList(juce::StringArray{"Major", "Minor", "Chromatic"}, 1);
    scaleComboBox.setJustificationType(juce::Justification::centred);

    // Sistema de Temas Dinámicos
    addAndMakeVisible(themeComboBox);
    themeComboBox.addItemList(juce::StringArray{"Tech / Audio Digital", "Sobria / Tecnológica", "Premium / Musical"}, 1);
    themeComboBox.onChange = [this]() { 
        modernLF.setTheme(themeComboBox.getSelectedItemIndex()); 
        repaint(); 
    };

    // Configurar Perillas (Knobs) con el comportamiento de arrastre tipo DAW (Arriba hacia Abajo)
    retuneSlider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    retuneSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 20);
    addAndMakeVisible (retuneSlider);

    humanizeSlider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    humanizeSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 20);
    addAndMakeVisible (humanizeSlider);

    reverbSlider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    reverbSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 20);
    addAndMakeVisible (reverbSlider);

    delaySlider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    delaySlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 20);
    addAndMakeVisible (delaySlider);

    // Títulos de los controles
    addAndMakeVisible(retuneLabel); retuneLabel.attachToComponent(&retuneSlider, false); retuneLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(humanizeLabel); humanizeLabel.attachToComponent(&humanizeSlider, false); humanizeLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(reverbLabel); reverbLabel.attachToComponent(&reverbSlider, false); reverbLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(delayLabel); delayLabel.attachToComponent(&delaySlider, false); delayLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(scaleLabel); scaleLabel.attachToComponent(&scaleComboBox, false); scaleLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(keyLabel); keyLabel.attachToComponent(&keyComboBox, false); keyLabel.setJustificationType(juce::Justification::centred);
    // themeLabel se agregará pero sin attach directo para colocarlo en otra parte si es necesario o igual
    addAndMakeVisible(themeLabel); themeLabel.attachToComponent(&themeComboBox, false); themeLabel.setJustificationType(juce::Justification::centred);

    // 🔗 Conexión Mágica: Vincular la interfaz (GUI) directa y thread-safely con las variables del DSP
    retuneAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "RETUNE", retuneSlider);
    humanizeAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "HUMANIZE", humanizeSlider);
    reverbAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "REVERB_MIX", reverbSlider);
    delayAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "DELAY_MIX", delaySlider);
    
    keyAttachment = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "KEY", keyComboBox);
    scaleAttachment = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "SCALE", scaleComboBox);
    themeAttachment = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "THEME", themeComboBox);

    // Forzar lectura del tema actual al cargar
    modernLF.setTheme((int)audioProcessor.apvts.getRawParameterValue("THEME")->load());

    // Nuevos controles de Encendido y Volumen
    addAndMakeVisible(bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "BYPASS", bypassButton);

    gainSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    gainSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible(gainSlider);
    gainAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "GAIN", gainSlider);
    
    addAndMakeVisible(gainLabel); 
    gainLabel.attachToComponent(&gainSlider, true);

    // Tamaño de la ventana del Plugin / Standalone
    setSize (600, 400);

    // Encender Timer a 30 FPS para la pantalla del Osciloscopio
    startTimerHz(30);
}

VozTuneAudioProcessorEditor::~VozTuneAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr); // Importante limpiar al cerrar
}

void VozTuneAudioProcessorEditor::timerCallback()
{
    if (showSplash) {
        splashTimerCount++;
        if (splashTimerCount > 100) { // Un poco más de 3 segundos (30 FPS)
            showSplash = false;
        }
    }
    // Pedirle a la pantalla gráfica que se vuelva a dibujar (re-paint) a 30 FPS
    repaint();
}

void VozTuneAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (showSplash) {
        g.fillAll(juce::Colours::black);
        if (splashImage.isValid()) {
            g.drawImageWithin(splashImage, 0, 0, getWidth(), getHeight(), juce::RectanglePlacement::centred, false);
        } else {
            g.setColour(juce::Colours::white);
            g.setFont(juce::Font("Garet", 40.0f, juce::Font::bold));
            g.drawFittedText("O P E N T U N E", 0, 0, getWidth(), getHeight(), juce::Justification::centred, 1);
        }
        return; // Detener aquí la pintura hasta que acabe el tiempo del banner
    }

    int themeId = themeComboBox.getSelectedItemIndex();
    
    juce::Colour bg1, bg2, waveColor, accentColor, innerPanelColor;
    
    if (themeId == 1) { // Sobria / Tecnológica
        bg1 = juce::Colour(0xff000000); 
        bg2 = juce::Colour(0xff111111);
        waveColor = juce::Colour(0xffffffff);
        accentColor = juce::Colour(0xffffffff);
        innerPanelColor = juce::Colour(0x1a8c8c8c);
    } else if (themeId == 2) { // Premium / Musical
        bg1 = juce::Colour(0xff0a0a0a);
        bg2 = juce::Colour(0xff1c1c1c); 
        waveColor = juce::Colour(0xfffafafa);
        accentColor = juce::Colour(0xff7c3aed);
        innerPanelColor = juce::Colour(0x1a7c3aed);
    } else { // Tech / Audio Digital
        bg1 = juce::Colour(0xff0B0F14); 
        bg2 = juce::Colour(0xff1A1F2B);
        waveColor = juce::Colour(0xfff5f7fa);
        accentColor = juce::Colour(0xff00b3ff);
        innerPanelColor = juce::Colour(0x1a00d0ff);
    }

    // Fondo general 
    juce::ColourGradient bgGradient(bg1, 0.0f, 0.0f, bg2, (float)getWidth(), (float)getHeight(), false);
    g.setGradientFill(bgGradient);
    g.fillAll();

    // Panel central 
    g.setColour(innerPanelColor);
    g.fillRoundedRectangle(20.0f, 20.0f, getWidth() - 40.0f, getHeight() - 40.0f, 15.0f);
    
    // Borde elegante exterior
    g.setColour(juce::Colour(0x22ffffff)); 
    g.drawRoundedRectangle(20.0f, 20.0f, getWidth() - 40.0f, getHeight() - 40.0f, 15.0f, 1.5f);

    // Dibujar el Logo Real (Si falló la carga, dibujar el texto provisional)
    if (logoImage.isValid()) {
        g.drawImageWithin(logoImage, getWidth()/2 - 100, 20, 200, 55, juce::RectanglePlacement::centred, false);
    } else {
        g.setColour (juce::Colours::white);
        g.setFont (juce::Font("Garet", 28.0f, juce::Font::bold));
        g.drawFittedText ("O P E N T U N E", 0, 40, getWidth(), 40, juce::Justification::centred, 1);
    }
    
    g.setFont (juce::Font("Garet", 14.0f, juce::Font::plain));
    g.setColour (juce::Colours::grey);
    g.drawFittedText ("Zero Latency Pitch Correction", 0, 75, getWidth(), 20, juce::Justification::centred, 1);

    // Dibujar Créditos
    g.setFont (juce::Font("Garet", 11.0f, juce::Font::plain));
    g.setColour (juce::Colour(0xff8c8c8c)); // Gris medio
    juce::String devCredits = "OpenTune v1.0.0 | Dev: bemtorres (GitHub)";
    g.drawFittedText (devCredits, 0, getHeight() - 15, getWidth(), 15, juce::Justification::centred, 1);

    // DIBUJAR EL OSCILOSCOPIO MÁGICO (Pinta la voz)
    int scopeX = 150;
    int scopeY = 95;
    int scopeW = 300;
    int scopeH = 35;

    g.setColour(juce::Colour(0x66000000));
    g.fillRoundedRectangle((float)scopeX, (float)scopeY, (float)scopeW, (float)scopeH, 5.0f);

    juce::Path wavePath;
    g.setColour(waveColor); // Color de la onda adaptada al theme

    wavePath.startNewSubPath((float)scopeX, (float)(scopeY + scopeH / 2));
    for (int i = 0; i < 512; ++i)
    {
        // Leer del thread de audio (C++)
        float sampleInfo = audioProcessor.scopeData[i];
        
        // Mapear de rango Audio de volumen (-1 a 1) al recuadro visual de Pixeles
        float mappedY = juce::jmap(sampleInfo, -1.0f, 1.0f, (float)(scopeY + scopeH), (float)scopeY);
        
        // Proteccion visual (Limitar la onda a la caja negra del osciloscopio)
        mappedY = juce::jlimit((float)scopeY, (float)(scopeY + scopeH), mappedY);
        float mappedX = juce::jmap((float)i, 0.0f, 511.0f, (float)scopeX, (float)(scopeX + scopeW));
        
        wavePath.lineTo(mappedX, mappedY);
    }
    
    // Dibujar el trazo brillante con un grosor de 2px
    g.strokePath(wavePath, juce::PathStrokeType(2.0f));
}

void VozTuneAudioProcessorEditor::resized()
{
    // Ubicar botón de apagado y control de volumen (esquinas)
    bypassButton.setBounds(40, 25, 120, 30);
    gainSlider.setBounds(getWidth() - 170, 30, 130, 20);

    // Disposición visual moderna
    int margin = 50;
    int knobSize = 100;
    
    // Fila superior (Escala, Llave, Tema)
    keyComboBox.setBounds (getWidth()/2 - 180, 145, 90, 30);
    scaleComboBox.setBounds (getWidth()/2 - 45, 145, 90, 30);
    themeComboBox.setBounds (getWidth()/2 + 90, 145, 120, 30);

    // Fila inferior (4 Perillas)
    int yKnobs = 230;
    int spacing = (getWidth() - (knobSize * 4)) / 5;
    
    retuneSlider.setBounds (spacing, yKnobs, knobSize, knobSize);
    humanizeSlider.setBounds (spacing * 2 + knobSize, yKnobs, knobSize, knobSize);
    reverbSlider.setBounds (spacing * 3 + knobSize * 2, yKnobs, knobSize, knobSize);
    delaySlider.setBounds (spacing * 4 + knobSize * 3, yKnobs, knobSize, knobSize);
}
