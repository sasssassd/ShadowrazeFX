#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

class DotaLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DotaLookAndFeel()
    {
        setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffe8d5b5));
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff4a1818));
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff120c0e));
        setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff161012));
        setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff8a2020));
        setColour (juce::ComboBox::textColourId, juce::Colour (0xffe8d5b5));
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (6.0f);
        auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        auto cx = bounds.getCentreX();
        auto cy = bounds.getCentreY();
        auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        juce::ColourGradient grad (juce::Colour (0xff261b1e), cx, cy - radius,
                                   juce::Colour (0xff0b0809), cx, cy + radius, false);
        g.setGradientFill (grad);
        g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        g.setColour (juce::Colour (0xff4a3832));
        g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.5f);

        juce::Path bgArc;
        bgArc.addCentredArc (cx, cy, radius - 4.0f, radius - 4.0f, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (0xff2c1a1c));
        g.strokePath (bgArc, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path valArc;
        valArc.addCentredArc (cx, cy, radius - 4.0f, radius - 4.0f, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (juce::Colour (0xffd92323));
        g.strokePath (valArc, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path pointer;
        pointer.addRectangle (-2.0f, -radius + 7.0f, 4.0f, radius * 0.42f);
        pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (cx, cy));
        g.setColour (juce::Colour (0xffe8c068));
        g.fillPath (pointer);

        juce::ignoreUnused (slider);
    }
};
