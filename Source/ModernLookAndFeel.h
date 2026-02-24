#pragma once

#include <JuceHeader.h>

class ModernLookAndFeel : public juce::LookAndFeel_V4
{
public:
    juce::Colour currentAccentColor { 0xff00b3ff };
    juce::Colour currentSecondaryColor { 0xff00f0ff };

    ModernLookAndFeel()
    {
        setTheme(0);
    }
    
    void setTheme(int themeId) 
    {
        if (themeId == 1) { // Sobria
            currentAccentColor = juce::Colour(0xffffffff);
            currentSecondaryColor = juce::Colour(0xfff2f2f2);
            setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff111111));
            setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff111111));
        } else if (themeId == 2) { // Premium Musical
            currentAccentColor = juce::Colour(0xff7c3aed);
            currentSecondaryColor = juce::Colour(0xffd946ef);
            setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff1c1c1c));
            setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff0a0a0a));
        } else { // Tech Default
            currentAccentColor = juce::Colour(0xff00b3ff);
            currentSecondaryColor = juce::Colour(0xff00f0ff);
            setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff111111));
            setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff1a1a1a));
        }
        
        setColour (juce::Slider::thumbColourId, currentAccentColor);
        setColour (juce::Slider::rotarySliderFillColourId, currentAccentColor);
        setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff333333));
        setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1a1a1a));
        setColour (juce::TextButton::buttonOnColourId, currentAccentColor);
    }

    // Dibujar nuestro slider para que luzca exactamente como el de Antares
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        auto radius = (float) juce::jmin (width / 2, height / 2) - 4.0f;
        auto centreX = (float) x + (float) width  * 0.5f;
        auto centreY = (float) y + (float) height * 0.5f;
        auto rx = centreX - radius;
        auto ry = centreY - radius;
        auto rw = radius * 2.0f;
        auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        // 1. Pista Circular Exterior (Fondo del "LED Ring")
        float trackThickness = 4.0f;
        g.setColour (juce::Colour (0xff1a1a1a));
        g.drawEllipse (rx, ry, rw, rw, trackThickness);

        // 2. Arco de luz (Progreso "LED Ring")
        if (sliderPosProportional > 0.0f) {
            juce::Path filledArc;
            filledArc.addCentredArc (centreX, centreY, radius, radius, 0.0f, rotaryStartAngle, angle, true);
            g.setColour (currentAccentColor);
            g.strokePath(filledArc, juce::PathStrokeType(trackThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // 3. Perilla Central (Cuerpo oscuro con gradiente)
        float innerRadius = radius - 10.0f;
        float irx = centreX - innerRadius;
        float iry = centreY - innerRadius;
        float irw = innerRadius * 2.0f;
        
        juce::ColourGradient grad(juce::Colour(0xff2a2a2a), centreX, iry, juce::Colour(0xff0d0d0d), centreX, iry + irw, false);
        g.setGradientFill (grad);
        g.fillEllipse (irx, iry, irw, irw);
        
        g.setColour (juce::Colour (0xff0a0a0a));
        g.drawEllipse (irx, iry, irw, irw, 1.5f);

        // 4. Indicador iluminado en forma de triángulo/línea
        juce::Path p;
        auto pointerLength = innerRadius * 0.45f;
        auto pointerThickness = 3.5f;
        p.addRoundedRectangle (-pointerThickness * 0.5f, -innerRadius + 3.0f, pointerThickness, pointerLength, 1.5f);
        p.applyTransform (juce::AffineTransform::rotation (angle).translated (centreX, centreY));
        
        g.setColour (currentSecondaryColor);
        g.fillPath (p);
    }
};
