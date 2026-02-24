#include "PluginProcessor.h"
#include "PluginEditor.h"
#if JUCE_STANDALONE_APPLICATION
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#endif

//==============================================================================
static juce::Colour accentFromTheme(int themeId)
{
    if (themeId == 1) return juce::Colour(0xffffffff);
    if (themeId == 2) return juce::Colour(0xff7c3aed);
    return juce::Colour(0xff00b3ff);
}

//==============================================================================
void VozTuneAudioProcessorEditor::endSplash()
{
    showSplash = false;
    for (auto* child : getChildren())
        child->setVisible(true);
    setTab(0);
}

void VozTuneAudioProcessorEditor::setTab(int tab)
{
    activeTab = tab;

    // Tab 0: Autotune
    retuneSlider.setVisible(tab == 0);
    humanizeSlider.setVisible(tab == 0);
    reverbSlider.setVisible(tab == 0);
    delaySlider.setVisible(tab == 0);
    retuneLabel.setVisible(tab == 0);
    humanizeLabel.setVisible(tab == 0);
    reverbLabel.setVisible(tab == 0);
    delayLabel.setVisible(tab == 0);
    scaleComboBox.setVisible(tab == 0);
    keyComboBox.setVisible(tab == 0);
    themeComboBox.setVisible(tab == 0);
    scaleLabel.setVisible(tab == 0);
    keyLabel.setVisible(tab == 0);
    themeLabel.setVisible(tab == 0);

    // Tab 1: Voice Changer
    for (auto* btn : voiceButtons)
        btn->setVisible(tab == 1);
    pitchShiftSlider.setVisible(tab == 1);
    pitchShiftLabel.setVisible(tab == 1);
    virtualMicButton.setVisible(tab == 1);
    virtualMicStatusLabel.setVisible(tab == 1);

    // Siempre visibles
    bypassButton.setVisible(true);
    gainSlider.setVisible(true);
    gainLabel.setVisible(true);
    tabAutotuneBtn.setVisible(true);
    tabVoiceBtn.setVisible(true);

    repaint();
}

void VozTuneAudioProcessorEditor::selectVoicePreset(int index)
{
    selectedVoice = index;

    // Actualizar UI de los botones
    for (int i = 0; i < voiceButtons.size(); ++i)
        voiceButtons[i]->setToggleState(i == index, juce::dontSendNotification);

    // Sincronizar con el parametro VOICE_MODEL
    if (auto* param = audioProcessor.apvts.getRawParameterValue("VOICE_MODEL"))
        param->store((float)index);

    // Mostrar tooltip del preset
    const VoicePreset& p = kVoicePresets[index];
    juce::String desc;
    if (p.pitchSemitones != 0)
        desc += juce::String(p.pitchSemitones > 0 ? "+" : "") + juce::String((int)p.pitchSemitones) + "st  ";
    if (p.robotFreq > 0) desc += "Robot  ";
    if (p.distortion > 0.3f) desc += "Distorsion  ";
    if (p.vibratoRate > 0) desc += "Vibrato  ";
    if (p.reverbMix > 30) desc += "Reverb  ";
    if (p.echoMix > 20) desc += "Echo  ";
    if (desc.isEmpty()) desc = "Voz natural";
    virtualMicStatusLabel.setText(desc, juce::dontSendNotification);

    repaint();
}

//==============================================================================
VozTuneAudioProcessorEditor::VozTuneAudioProcessorEditor (VozTuneAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    logoImage   = juce::ImageCache::getFromMemory(BinaryData::opentune_icono_png,  BinaryData::opentune_icono_pngSize);
    splashImage = juce::ImageCache::getFromMemory(BinaryData::opentune_banner_png, BinaryData::opentune_banner_pngSize);

    showSplash      = true;
    splashTimerCount= 0;
    splashAlpha     = 0.0f;
    animPhase       = 0.0f;

    setLookAndFeel(&modernLF);

    // ── Tabs ────────────────────────────────────────────────
    addAndMakeVisible(tabAutotuneBtn);
    addAndMakeVisible(tabVoiceBtn);
    tabAutotuneBtn.onClick = [this]() { setTab(0); };
    tabVoiceBtn.onClick    = [this]() { setTab(1); };
    tabAutotuneBtn.setClickingTogglesState(false);
    tabVoiceBtn.setClickingTogglesState(false);

    // ── TAB 0: Autotune ──────────────────────────────────────
    addAndMakeVisible(keyComboBox);
    keyComboBox.addItemList(juce::StringArray{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}, 1);
    keyComboBox.setJustificationType(juce::Justification::centred);

    addAndMakeVisible(scaleComboBox);
    scaleComboBox.addItemList(juce::StringArray{"Mayor","Menor","Cromatica"}, 1);
    scaleComboBox.setJustificationType(juce::Justification::centred);

    addAndMakeVisible(themeComboBox);
    themeComboBox.addItemList(juce::StringArray{"Tech / Audio Digital","Sobria / Tecnologica","Premium / Musical"}, 1);
    themeComboBox.onChange = [this]() {
        modernLF.setTheme(themeComboBox.getSelectedItemIndex());
        repaint();
    };

    auto setupKnob = [&](juce::Slider& s) {
        s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 18);
        addAndMakeVisible(s);
    };
    setupKnob(retuneSlider);
    setupKnob(humanizeSlider);
    setupKnob(reverbSlider);
    setupKnob(delaySlider);

    auto setupLabel = [&](juce::Label& lbl, const char* txt) {
        lbl.setText(txt, juce::dontSendNotification);
        lbl.setJustificationType(juce::Justification::centred);
        lbl.setFont(juce::Font(11.0f));
        addAndMakeVisible(lbl);
    };
    setupLabel(retuneLabel,   "Retune Speed");
    setupLabel(humanizeLabel, "Humanize");
    setupLabel(reverbLabel,   "Reverb");
    setupLabel(delayLabel,    "Delay");
    setupLabel(keyLabel,      "Key");
    setupLabel(scaleLabel,    "Scale");
    setupLabel(themeLabel,    "Theme");

    // ── TAB 1: Voice Changer ─────────────────────────────────
    for (int i = 0; i < kNumVoicePresets; ++i)
    {
        auto* btn = new juce::TextButton(kVoicePresets[i].name);
        btn->setClickingTogglesState(true);
        btn->setRadioGroupId(2001);
        btn->onClick = [this, i]() { selectVoicePreset(i); };
        voiceButtons.add(btn);
        addAndMakeVisible(btn);
    }
    voiceButtons[0]->setToggleState(true, juce::dontSendNotification);

    // Pitch shift slider
    pitchShiftSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    pitchShiftSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 50, 20);
    pitchShiftSlider.setRange(-24.0, 24.0, 1.0);
    pitchShiftSlider.setTextValueSuffix(" st");
    addAndMakeVisible(pitchShiftSlider);
    pitchShiftLabel.setText("Pitch Shift", juce::dontSendNotification);
    pitchShiftLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(pitchShiftLabel);

    // Virtual mic button
    addAndMakeVisible(virtualMicButton);
    virtualMicButton.onClick = [this]() { activateVirtualMic(); };
    addAndMakeVisible(virtualMicStatusLabel);
    virtualMicStatusLabel.setJustificationType(juce::Justification::centred);
    virtualMicStatusLabel.setFont(juce::Font(11.0f));
    virtualMicStatusLabel.setColour(juce::Label::textColourId, juce::Colour(0xff8c8c8c));
    virtualMicStatusLabel.setText("Voz natural", juce::dontSendNotification);

    // ── Controles siempre visibles ───────────────────────────
    addAndMakeVisible(bypassButton);
    addAndMakeVisible(gainSlider);
    gainSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    gainSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible(gainLabel);
    gainLabel.attachToComponent(&gainSlider, true);

    // ── Attachments ──────────────────────────────────────────
    retuneAttachment   = std::make_unique<SliderAttachment>(audioProcessor.apvts, "RETUNE",    retuneSlider);
    humanizeAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts, "HUMANIZE",  humanizeSlider);
    reverbAttachment   = std::make_unique<SliderAttachment>(audioProcessor.apvts, "REVERB_MIX",reverbSlider);
    delayAttachment    = std::make_unique<SliderAttachment>(audioProcessor.apvts, "DELAY_MIX", delaySlider);
    gainAttachment     = std::make_unique<SliderAttachment>(audioProcessor.apvts, "GAIN",      gainSlider);
    pitchShiftAttachment = std::make_unique<SliderAttachment>(audioProcessor.apvts,"PITCH_SHIFT",pitchShiftSlider);

    keyAttachment   = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "KEY",   keyComboBox);
    scaleAttachment = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "SCALE", scaleComboBox);
    themeAttachment = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "THEME", themeComboBox);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
                       audioProcessor.apvts, "BYPASS", bypassButton);

    modernLF.setTheme(0);

    // Ocultar todo durante el splash
    for (auto* child : getChildren())
        child->setVisible(false);

    setSize(660, 480);
    startTimerHz(30);
}

VozTuneAudioProcessorEditor::~VozTuneAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

//==============================================================================
// Virtual Mic
//==============================================================================
void VozTuneAudioProcessorEditor::activateVirtualMic()
{
#if JUCE_STANDALONE_APPLICATION
    auto* holder = juce::StandalonePluginHolder::getInstance();
#else
    juce::StandalonePluginHolder* holder = nullptr;
#endif

    if (holder == nullptr)
    {
        juce::NativeMessageBox::showMessageBoxAsync(
            juce::MessageBoxIconType::InfoIcon, "Virtual Mic",
            "Esta funcion solo esta disponible en modo Standalone.", nullptr);
        return;
    }

    juce::AudioDeviceManager& dm = holder->deviceManager;
    juce::StringArray keywords { "CABLE","VoiceMeeter","BlackHole","Virtual","Loopback","VBAudio" };

    juce::AudioDeviceManager::AudioDeviceSetup setup;
    dm.getAudioDeviceSetup(setup);

    auto* devType = dm.getCurrentDeviceTypeObject();
    if (!devType) return;

    juce::StringArray outputs = devType->getDeviceNames(false);
    juce::String found;
    for (const auto& dev : outputs)
        for (const auto& kw : keywords)
            if (dev.containsIgnoreCase(kw)) { found = dev; break; }

    if (found.isEmpty())
    {
        juce::NativeMessageBox::showMessageBoxAsync(
            juce::MessageBoxIconType::InfoIcon,
            "Microfono Virtual - Necesario instalar VB-Cable",
            "Descarga VB-Audio Virtual Cable (GRATIS):\nhttps://vb-audio.com/Cable\n\n"
            "Luego en Discord/OBS selecciona:\n'CABLE Output (VB-Audio Virtual Cable)' como microfono.",
            nullptr);
        return;
    }

    if (!virtualMicActive)
    {
        setup.outputDeviceName = found;
        if (dm.setAudioDeviceSetup(setup, true).isEmpty())
        {
            virtualMicActive = true;
            virtualMicButton.setButtonText("VIRTUAL MIC ACTIVO");
            virtualMicStatusLabel.setColour(juce::Label::textColourId, juce::Colour(0xff00ff88));
            virtualMicStatusLabel.setText("Salida: " + found, juce::dontSendNotification);
        }
    }
    else
    {
        setup.outputDeviceName = {};
        dm.setAudioDeviceSetup(setup, true);
        virtualMicActive = false;
        virtualMicButton.setButtonText("ACTIVAR VIRTUAL MIC");
        virtualMicStatusLabel.setColour(juce::Label::textColourId, juce::Colour(0xff8c8c8c));
        selectVoicePreset(selectedVoice); // Restaurar descripcion del preset
    }
    repaint();
}

//==============================================================================
// Timer
//==============================================================================
void VozTuneAudioProcessorEditor::timerCallback()
{
    if (showSplash)
    {
        splashTimerCount++;
        animPhase += 0.07f;

        if (splashTimerCount <= 20)
            splashAlpha = (float)splashTimerCount / 20.0f;
        else if (splashTimerCount <= 120)
            splashAlpha = 1.0f;
        else
            splashAlpha = juce::jlimit(0.0f, 1.0f, 1.0f - (float)(splashTimerCount - 120) / 30.0f);

        if (splashTimerCount >= 150)
            endSplash();
    }
    repaint();
}

//==============================================================================
// Paint
//==============================================================================
void VozTuneAudioProcessorEditor::paint(juce::Graphics& g)
{
    int w = getWidth(), h = getHeight();

    // ── SPLASH ───────────────────────────────────────────────
    if (showSplash)
    {
        float shift = (std::sin(animPhase * 0.3f) + 1.0f) * 0.5f;
        juce::Colour c1 = juce::Colour(0xff050d1a).interpolatedWith(juce::Colour(0xff0a0f20), shift);
        juce::Colour c2 = juce::Colour(0xff0a1a30).interpolatedWith(juce::Colour(0xff05141f), 1.0f - shift);
        g.setGradientFill({c1, 0.f, 0.f, c2, (float)w, (float)h, true});
        g.fillAll();

        juce::Random rng(42);
        for (int i = 0; i < 30; ++i)
        {
            float px = (float)w * rng.nextFloat();
            float py = (float)h * rng.nextFloat();
            float spd = 0.3f + rng.nextFloat() * 0.7f;
            float sz  = 1.5f + rng.nextFloat() * 3.0f;
            float brt = 0.3f + rng.nextFloat() * 0.5f;
            float ox = std::sin(animPhase * spd + i * 1.3f) * 20.0f;
            float oy = std::cos(animPhase * spd * 0.8f + i * 0.7f) * 15.0f;
            g.setColour(juce::Colour(0xff00b3ff).withAlpha(brt * splashAlpha));
            g.fillEllipse(px+ox-sz/2, py+oy-sz/2, sz, sz);
        }

        g.setColour(juce::Colour(0xff00b3ff).withAlpha(0.04f * splashAlpha));
        for (int gx = 0; gx < w; gx += 40) g.drawLine((float)gx, 0.f, (float)gx, (float)h, 0.5f);
        for (int gy = 0; gy < h; gy += 40) g.drawLine(0.f, (float)gy, (float)w, (float)gy, 0.5f);

        if (splashImage.isValid())
        {
            float ir = (float)splashImage.getWidth() / (float)splashImage.getHeight();
            float dw = (float)w * 0.75f, dh = dw / ir;
            if (dh > (float)h * 0.6f) { dh = (float)h * 0.6f; dw = dh * ir; }
            g.setOpacity(splashAlpha);
            g.drawImage(splashImage, (int)((w-dw)*0.5f), (int)((h-dh)*0.5f-15), (int)dw, (int)dh,
                        0, 0, splashImage.getWidth(), splashImage.getHeight());
            g.setOpacity(1.0f);
        }

        float progress = juce::jlimit(0.0f, 1.0f, (float)splashTimerCount / 120.0f);
        float bx = (float)w*0.25f, bw = (float)w*0.5f, by = (float)h - 50.0f;
        g.setColour(juce::Colour(0xff1a2a3a).withAlpha(splashAlpha));
        g.fillRoundedRectangle(bx, by, bw, 3.0f, 1.5f);
        if (progress > 0.0f)
        {
            g.setGradientFill({juce::Colour(0xff00b3ff), bx, by, juce::Colour(0xff00f0ff), bx+bw*progress, by, false});
            g.setOpacity(splashAlpha);
            g.fillRoundedRectangle(bx, by, bw*progress, 3.0f, 1.5f);
            g.setOpacity(1.0f);
        }

        if (splashTimerCount > 60)
        {
            float pulse = (std::sin(animPhase * 2.5f) + 1.0f) * 0.4f + 0.2f;
            g.setColour(juce::Colours::white.withAlpha(pulse * splashAlpha));
            g.setFont(juce::Font(12.0f));
            g.drawFittedText("Click para continuar", 0, h - 25, w, 20, juce::Justification::centred, 1);
        }
        return;
    }

    // ── FONDO PRINCIPAL ──────────────────────────────────────
    int themeId = themeComboBox.getSelectedItemIndex();
    juce::Colour bg1, bg2, waveColor, innerPanel;

    if (themeId == 1) {
        bg1 = juce::Colour(0xff000000); bg2 = juce::Colour(0xff111111);
        waveColor = juce::Colour(0xffffffff); innerPanel = juce::Colour(0x1a8c8c8c);
    } else if (themeId == 2) {
        bg1 = juce::Colour(0xff0a0a0a); bg2 = juce::Colour(0xff1c1c1c);
        waveColor = juce::Colour(0xfffafafa); innerPanel = juce::Colour(0x1a7c3aed);
    } else {
        bg1 = juce::Colour(0xff0B0F14); bg2 = juce::Colour(0xff1A1F2B);
        waveColor = juce::Colour(0xfff5f7fa); innerPanel = juce::Colour(0x1a00d0ff);
    }

    juce::ColourGradient bgGrad(bg1, 0.f, 0.f, bg2, (float)w, (float)h, false);
    g.setGradientFill(bgGrad);
    g.fillAll();

    g.setColour(innerPanel);
    g.fillRoundedRectangle(10.f, 10.f, w-20.f, h-20.f, 12.f);
    g.setColour(juce::Colour(0x22ffffff));
    g.drawRoundedRectangle(10.f, 10.f, w-20.f, h-20.f, 12.f, 1.0f);

    // Logo
    if (logoImage.isValid())
        g.drawImageWithin(logoImage, w/2-90, 12, 180, 42, juce::RectanglePlacement::centred, false);
    else
    {
        g.setColour(juce::Colours::white);
        g.setFont(juce::Font(24.0f, juce::Font::bold));
        g.drawFittedText("OPENTUNE", 0, 18, w, 34, juce::Justification::centred, 1);
    }

    // Subtitulo
    g.setFont(juce::Font(11.0f));
    g.setColour(juce::Colours::grey);
    g.drawFittedText("Zero Latency Pitch Correction + Voice Changer", 0, 55, w, 16, juce::Justification::centred, 1);

    // Creditos
    g.setFont(juce::Font(10.0f));
    g.setColour(juce::Colour(0xff6c6c6c));
    g.drawFittedText("OpenTune v1.1.0 | Dev: bemtorres", 0, h-14, w, 12, juce::Justification::centred, 1);

    // Osciloscopio (solo en tab autotune)
    if (activeTab == 0)
    {
        int sx = w/2-130, sy = 72, sw = 260, sh = 30;
        g.setColour(juce::Colour(0x66000000));
        g.fillRoundedRectangle((float)sx, (float)sy, (float)sw, (float)sh, 4.0f);

        juce::Path wave;
        wave.startNewSubPath((float)sx, (float)(sy+sh/2));
        for (int i = 0; i < 512; ++i)
        {
            float s = audioProcessor.scopeData[i];
            float y = juce::jmap(s, -1.f, 1.f, (float)(sy+sh), (float)sy);
            y = juce::jlimit((float)sy, (float)(sy+sh), y);
            float x = juce::jmap((float)i, 0.f, 511.f, (float)sx, (float)(sx+sw));
            wave.lineTo(x, y);
        }
        g.setColour(waveColor);
        g.strokePath(wave, juce::PathStrokeType(1.8f));
    }

    // Panel tab activo: cabecera separador
    juce::Colour accent = accentFromTheme(themeId);
    int tabY = 108;
    g.setColour(accent.withAlpha(0.35f));
    g.fillRoundedRectangle(18.f, (float)tabY - 1.f, (float)w - 36.f, 2.f, 1.f);

    // Indicador virtual mic activo
    if (virtualMicActive && activeTab == 1)
    {
        float pulse = (std::sin((float)splashTimerCount * 0.4f) + 1.0f) * 0.4f + 0.6f;
        g.setColour(juce::Colour(0xff00ff88).withAlpha(pulse));
        g.fillEllipse((float)w/2 - 100.f, (float)h - 47.f, 10.f, 10.f);
        g.setColour(juce::Colour(0xff00ff88).withAlpha(pulse * 0.3f));
        g.fillEllipse((float)w/2 - 104.f, (float)h - 51.f, 18.f, 18.f);
    }

    // En voice changer: nombre del preset seleccionado
    if (activeTab == 1)
    {
        g.setFont(juce::Font(13.0f, juce::Font::bold));
        g.setColour(accent);
        juce::String presName = kVoicePresets[selectedVoice].name;
        g.drawFittedText("Preset activo: " + presName, 0, tabY + 5, w, 18, juce::Justification::centred, 1);
    }
}

//==============================================================================
// resized
//==============================================================================
void VozTuneAudioProcessorEditor::resized()
{
    int w = getWidth(), h = getHeight();

    // Barra superior siempre visible
    bypassButton.setBounds(18, 18, 110, 26);
    gainSlider.setBounds(w - 155, 22, 120, 18);

    // Tabs
    int tabBtnW = 140, tabY = 78;
    tabAutotuneBtn.setBounds(w/2 - tabBtnW - 4, tabY, tabBtnW, 26);
    tabVoiceBtn.setBounds   (w/2 + 4,            tabY, tabBtnW, 26);

    int contentY = 112;

    // ── TAB 0 ────────────────────────────────────────────────
    if (activeTab == 0)
    {
        // ComboBoxes
        int cbW = 90, cbH = 26, cbY = contentY + 8;
        keyComboBox.setBounds  (w/2 - 155, cbY, cbW, cbH);
        scaleComboBox.setBounds(w/2 - 45,  cbY, cbW, cbH);
        themeComboBox.setBounds(w/2 + 65,  cbY, 110, cbH);

        keyLabel.setBounds  (w/2 - 155, cbY - 16, cbW, 14);
        scaleLabel.setBounds(w/2 - 45,  cbY - 16, cbW, 14);
        themeLabel.setBounds(w/2 + 65,  cbY - 16, 110, 14);

        // Knobs
        int knobSz  = 90;
        int knobY   = contentY + 65;
        int spacing = (w - knobSz * 4) / 5;

        retuneSlider.setBounds  (spacing,                   knobY, knobSz, knobSz);
        humanizeSlider.setBounds(spacing*2 + knobSz,        knobY, knobSz, knobSz);
        reverbSlider.setBounds  (spacing*3 + knobSz*2,      knobY, knobSz, knobSz);
        delaySlider.setBounds   (spacing*4 + knobSz*3,      knobY, knobSz, knobSz);

        retuneLabel.setBounds   (spacing,              knobY + knobSz, knobSz, 14);
        humanizeLabel.setBounds (spacing*2 + knobSz,   knobY + knobSz, knobSz, 14);
        reverbLabel.setBounds   (spacing*3 + knobSz*2, knobY + knobSz, knobSz, 14);
        delayLabel.setBounds    (spacing*4 + knobSz*3, knobY + knobSz, knobSz, 14);
    }

    // ── TAB 1 ────────────────────────────────────────────────
    if (activeTab == 1)
    {
        // 20 botones en grid 5 x 4
        int bW = (w - 60) / 5;
        int bH = 32;
        int gY = contentY + 30;

        for (int i = 0; i < voiceButtons.size(); ++i)
        {
            int col = i % 5;
            int row = i / 5;
            voiceButtons[i]->setBounds(20 + col * (bW + 4), gY + row * (bH + 5), bW, bH);
        }

        // Pitch shift
        int psY = gY + 4 * (bH + 5) + 12;
        pitchShiftLabel.setBounds(20, psY, 90, 24);
        pitchShiftSlider.setBounds(110, psY, w - 130, 24);

        // Virtual mic y status
        int vmY = psY + 36;
        virtualMicButton.setBounds(w/2 - 100, vmY, 200, 26);
        virtualMicStatusLabel.setBounds(20, vmY + 30, w - 40, 16);
    }
}

//==============================================================================
void VozTuneAudioProcessorEditor::mouseDown(const juce::MouseEvent&)
{
    if (showSplash) endSplash();
}
