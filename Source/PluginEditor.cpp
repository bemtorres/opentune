#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
void VozTuneAudioProcessorEditor::endSplash()
{
    showSplash = false;
    for (auto* child : getChildren())
        child->setVisible(true);
    repaint();
}

//==============================================================================
VozTuneAudioProcessorEditor::VozTuneAudioProcessorEditor (VozTuneAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Cargar imagenes desde binario embebido
    logoImage   = juce::ImageCache::getFromMemory(BinaryData::opentune_icono_png,  BinaryData::opentune_icono_pngSize);
    splashImage = juce::ImageCache::getFromMemory(BinaryData::opentune_banner_png, BinaryData::opentune_banner_pngSize);

    showSplash       = true;
    splashTimerCount = 0;
    splashAlpha      = 0.0f; // Empieza invisible (fade-in)
    animPhase        = 0.0f;

    setLookAndFeel (&modernLF);

    // Configurar ComboBoxes
    addAndMakeVisible(keyComboBox);
    keyComboBox.addItemList(juce::StringArray{"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}, 1);
    keyComboBox.setJustificationType(juce::Justification::centred);

    addAndMakeVisible(scaleComboBox);
    scaleComboBox.addItemList(juce::StringArray{"Major", "Minor", "Chromatic"}, 1);
    scaleComboBox.setJustificationType(juce::Justification::centred);

    addAndMakeVisible(themeComboBox);
    themeComboBox.addItemList(juce::StringArray{"Tech / Audio Digital", "Sobria / Tecnologica", "Premium / Musical"}, 1);
    themeComboBox.onChange = [this]() {
        modernLF.setTheme(themeComboBox.getSelectedItemIndex());
        repaint();
    };

    // Perillas
    retuneSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    retuneSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    addAndMakeVisible(retuneSlider);

    humanizeSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    humanizeSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    addAndMakeVisible(humanizeSlider);

    reverbSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    reverbSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    addAndMakeVisible(reverbSlider);

    delaySlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    delaySlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    addAndMakeVisible(delaySlider);

    // Labels
    addAndMakeVisible(retuneLabel);   retuneLabel.attachToComponent(&retuneSlider, false);   retuneLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(humanizeLabel); humanizeLabel.attachToComponent(&humanizeSlider, false); humanizeLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(reverbLabel);   reverbLabel.attachToComponent(&reverbSlider, false);   reverbLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(delayLabel);    delayLabel.attachToComponent(&delaySlider, false);    delayLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(scaleLabel);    scaleLabel.attachToComponent(&scaleComboBox, false);    scaleLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(keyLabel);      keyLabel.attachToComponent(&keyComboBox, false);      keyLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(themeLabel);    themeLabel.attachToComponent(&themeComboBox, false);    themeLabel.setJustificationType(juce::Justification::centred);

    // Attachments DSP <-> GUI
    retuneAttachment   = std::make_unique<SliderAttachment>(audioProcessor.apvts, "RETUNE",    retuneSlider);
    humanizeAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "HUMANIZE",  humanizeSlider);
    reverbAttachment   = std::make_unique<SliderAttachment>(audioProcessor.apvts, "REVERB_MIX",reverbSlider);
    delayAttachment    = std::make_unique<SliderAttachment>(audioProcessor.apvts, "DELAY_MIX", delaySlider);
    keyAttachment      = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "KEY",   keyComboBox);
    scaleAttachment    = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "SCALE", scaleComboBox);
    themeAttachment    = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "THEME", themeComboBox);

    modernLF.setTheme(0);

    addAndMakeVisible(bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "BYPASS", bypassButton);

    gainSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    gainSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible(gainSlider);
    gainAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "GAIN", gainSlider);
    addAndMakeVisible(gainLabel);
    gainLabel.attachToComponent(&gainSlider, true);

    // Ocultar controles durante el splash
    for (auto* child : getChildren())
        child->setVisible(false);

    setSize(600, 400);
    startTimerHz(30); // 30 FPS
}

VozTuneAudioProcessorEditor::~VozTuneAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

//==============================================================================
void VozTuneAudioProcessorEditor::timerCallback()
{
    if (showSplash)
    {
        splashTimerCount++;
        animPhase += 0.07f; // Avanzar animacion de particulas

        // Fase 1: Fade-in (primeros 20 ticks = 0.67s)
        if (splashTimerCount <= 20)
            splashAlpha = (float)splashTimerCount / 20.0f;
        // Fase 2: Visible (hasta tick 120 = 4s)
        else if (splashTimerCount <= 120)
            splashAlpha = 1.0f;
        // Fase 3: Fade-out (ultimos 30 ticks = 1s)
        else
            splashAlpha = juce::jlimit(0.0f, 1.0f, 1.0f - (float)(splashTimerCount - 120) / 30.0f);

        if (splashTimerCount >= 150)
            endSplash();
    }

    repaint();
}

//==============================================================================
void VozTuneAudioProcessorEditor::paint(juce::Graphics& g)
{
    if (showSplash)
    {
        // === SPLASH SCREEN ANIMADA ===
        int w = getWidth(), h = getHeight();

        // 1. Fondo con gradiente animado (oscilante)
        float shift = (std::sin(animPhase * 0.3f) + 1.0f) * 0.5f;
        juce::Colour c1 = juce::Colour(0xff050d1a).interpolatedWith(juce::Colour(0xff0a0f20), shift);
        juce::Colour c2 = juce::Colour(0xff0a1a30).interpolatedWith(juce::Colour(0xff05141f), 1.0f - shift);
        juce::ColourGradient bgGrad(c1, 0.f, 0.f, c2, (float)w, (float)h, true);
        g.setGradientFill(bgGrad);
        g.fillAll();

        // 2. Particulas flotantes (circulos de luz que se mueven)
        juce::Random rng(42);
        for (int i = 0; i < 30; ++i)
        {
            float px = (float)w * rng.nextFloat();
            float py = (float)h * rng.nextFloat();
            float speed  = 0.3f + rng.nextFloat() * 0.7f;
            float size   = 1.5f + rng.nextFloat() * 3.0f;
            float bright = 0.3f + rng.nextFloat() * 0.5f;

            float ox = std::sin(animPhase * speed + i * 1.3f) * 20.0f;
            float oy = std::cos(animPhase * speed * 0.8f + i * 0.7f) * 15.0f;

            float alpha = bright * splashAlpha;
            g.setColour(juce::Colour(0xff00b3ff).withAlpha(alpha));
            g.fillEllipse(px + ox - size/2, py + oy - size/2, size, size);
        }

        // 3. Lineas de grid glowing (efecto tech)
        g.setColour(juce::Colour(0xff00b3ff).withAlpha(0.04f * splashAlpha));
        int gridSize = 40;
        for (int gx = 0; gx < w; gx += gridSize)
            g.drawLine((float)gx, 0.f, (float)gx, (float)h, 0.5f);
        for (int gy = 0; gy < h; gy += gridSize)
            g.drawLine(0.f, (float)gy, (float)w, (float)gy, 0.5f);

        // 4. Banner PNG (imagen de presentacion) - centrada y con fade
        if (splashImage.isValid())
        {
            g.setOpacity(splashAlpha);
            // Calcular posicion centrada
            float imgAspect = (float)splashImage.getWidth() / (float)splashImage.getHeight();
            float drawW = (float)w * 0.75f;
            float drawH = drawW / imgAspect;
            if (drawH > (float)h * 0.6f)
            {
                drawH = (float)h * 0.6f;
                drawW = drawH * imgAspect;
            }
            float drawX = ((float)w - drawW) * 0.5f;
            float drawY = ((float)h - drawH) * 0.5f - 15.0f;
            g.drawImage(splashImage, (int)drawX, (int)drawY, (int)drawW, (int)drawH,
                        0, 0, splashImage.getWidth(), splashImage.getHeight());
            g.setOpacity(1.0f);
        }
        else
        {
            // Fallback texto si no cargo la imagen
            g.setOpacity(splashAlpha);
            g.setColour(juce::Colour(0xff00b3ff));
            g.setFont(juce::Font(56.0f, juce::Font::bold));
            g.drawFittedText("OPENTUNE", 0, h/2 - 60, w, 70, juce::Justification::centred, 1);
            g.setColour(juce::Colours::white.withAlpha(0.6f));
            g.setFont(juce::Font(16.0f));
            g.drawFittedText("Zero Latency Pitch Correction", 0, h/2 + 20, w, 30, juce::Justification::centred, 1);
            g.setOpacity(1.0f);
        }

        // 5. Barra de carga horizontal animada
        float barW = (float)w * 0.5f;
        float barH = 3.0f;
        float barX = ((float)w - barW) * 0.5f;
        float barY = (float)h - 50.0f;
        float progress = juce::jlimit(0.0f, 1.0f, (float)splashTimerCount / 120.0f);

        // Fondo de la barra
        g.setColour(juce::Colour(0xff1a2a3a).withAlpha(splashAlpha));
        g.fillRoundedRectangle(barX, barY, barW, barH, 2.0f);

        // Progreso con glow
        if (progress > 0.0f)
        {
            juce::ColourGradient barGrad(juce::Colour(0xff00b3ff), barX, barY,
                                          juce::Colour(0xff00f0ff), barX + barW * progress, barY, false);
            g.setGradientFill(barGrad);
            g.setOpacity(splashAlpha);
            g.fillRoundedRectangle(barX, barY, barW * progress, barH, 2.0f);
            g.setOpacity(1.0f);
        }

        // 6. Texto "Click para continuar" pulsante
        if (splashTimerCount > 60)
        {
            float pulse = (std::sin(animPhase * 2.5f) + 1.0f) * 0.4f + 0.2f;
            g.setColour(juce::Colours::white.withAlpha(pulse * splashAlpha));
            g.setFont(juce::Font(12.0f));
            g.drawFittedText("Click para continuar", 0, h - 25, w, 20, juce::Justification::centred, 1);
        }

        return;
    }

    // ============================================================
    // === PANTALLA PRINCIPAL ===
    // ============================================================
    int themeId = themeComboBox.getSelectedItemIndex();

    juce::Colour bg1, bg2, waveColor, innerPanelColor;

    if (themeId == 1) {
        bg1 = juce::Colour(0xff000000);
        bg2 = juce::Colour(0xff111111);
        waveColor = juce::Colour(0xffffffff);
        innerPanelColor = juce::Colour(0x1a8c8c8c);
    } else if (themeId == 2) {
        bg1 = juce::Colour(0xff0a0a0a);
        bg2 = juce::Colour(0xff1c1c1c);
        waveColor = juce::Colour(0xfffafafa);
        innerPanelColor = juce::Colour(0x1a7c3aed);
    } else {
        bg1 = juce::Colour(0xff0B0F14);
        bg2 = juce::Colour(0xff1A1F2B);
        waveColor = juce::Colour(0xfff5f7fa);
        innerPanelColor = juce::Colour(0x1a00d0ff);
    }

    juce::ColourGradient bgGradient(bg1, 0.0f, 0.0f, bg2, (float)getWidth(), (float)getHeight(), false);
    g.setGradientFill(bgGradient);
    g.fillAll();

    g.setColour(innerPanelColor);
    g.fillRoundedRectangle(20.0f, 20.0f, getWidth() - 40.0f, getHeight() - 40.0f, 15.0f);

    g.setColour(juce::Colour(0x22ffffff));
    g.drawRoundedRectangle(20.0f, 20.0f, getWidth() - 40.0f, getHeight() - 40.0f, 15.0f, 1.5f);

    if (logoImage.isValid())
        g.drawImageWithin(logoImage, getWidth()/2 - 100, 20, 200, 55, juce::RectanglePlacement::centred, false);
    else
    {
        g.setColour(juce::Colours::white);
        g.setFont(juce::Font(28.0f, juce::Font::bold));
        g.drawFittedText("O P E N T U N E", 0, 40, getWidth(), 40, juce::Justification::centred, 1);
    }

    g.setFont(juce::Font(14.0f));
    g.setColour(juce::Colours::grey);
    g.drawFittedText("Zero Latency Pitch Correction", 0, 75, getWidth(), 20, juce::Justification::centred, 1);

    g.setFont(juce::Font(11.0f));
    g.setColour(juce::Colour(0xff8c8c8c));
    g.drawFittedText("OpenTune v1.0.0 | Dev: bemtorres (GitHub)", 0, getHeight() - 15, getWidth(), 15, juce::Justification::centred, 1);

    // OSCILOSCOPIO
    int scopeX = 150, scopeY = 95, scopeW = 300, scopeH = 35;
    g.setColour(juce::Colour(0x66000000));
    g.fillRoundedRectangle((float)scopeX, (float)scopeY, (float)scopeW, (float)scopeH, 5.0f);

    juce::Path wavePath;
    g.setColour(waveColor);
    wavePath.startNewSubPath((float)scopeX, (float)(scopeY + scopeH / 2));
    for (int i = 0; i < 512; ++i)
    {
        float sampleInfo = audioProcessor.scopeData[i];
        float mappedY = juce::jmap(sampleInfo, -1.0f, 1.0f, (float)(scopeY + scopeH), (float)scopeY);
        mappedY = juce::jlimit((float)scopeY, (float)(scopeY + scopeH), mappedY);
        float mappedX = juce::jmap((float)i, 0.0f, 511.0f, (float)scopeX, (float)(scopeX + scopeW));
        wavePath.lineTo(mappedX, mappedY);
    }
    g.strokePath(wavePath, juce::PathStrokeType(2.0f));
}

//==============================================================================
void VozTuneAudioProcessorEditor::resized()
{
    bypassButton.setBounds(40, 25, 120, 30);
    gainSlider.setBounds(getWidth() - 170, 30, 130, 20);

    int knobSize = 100;
    keyComboBox.setBounds(getWidth()/2 - 180, 145, 90, 30);
    scaleComboBox.setBounds(getWidth()/2 - 45, 145, 90, 30);
    themeComboBox.setBounds(getWidth()/2 + 90, 145, 120, 30);

    int yKnobs  = 230;
    int spacing = (getWidth() - (knobSize * 4)) / 5;
    retuneSlider.setBounds(spacing,                      yKnobs, knobSize, knobSize);
    humanizeSlider.setBounds(spacing * 2 + knobSize,     yKnobs, knobSize, knobSize);
    reverbSlider.setBounds(spacing * 3 + knobSize * 2,   yKnobs, knobSize, knobSize);
    delaySlider.setBounds(spacing * 4 + knobSize * 3,    yKnobs, knobSize, knobSize);
}

//==============================================================================
void VozTuneAudioProcessorEditor::mouseDown(const juce::MouseEvent& e)
{
    if (showSplash)
        endSplash();
}
