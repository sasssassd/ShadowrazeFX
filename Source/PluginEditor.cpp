#include "PluginEditor.h"

ShadowrazeFXAudioProcessorEditor::ShadowrazeFXAudioProcessorEditor (ShadowrazeFXAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&dotaLaf);
    setSize (680, 420);

    presetBox.addItem ("ZXC Lead Vocal", 1);
    presetBox.addItem ("Shadowraze 808 Smash", 2);
    presetBox.addItem ("Midlane Scream", 3);
    presetBox.addItem ("Dark Intro", 4);
    presetBox.setSelectedId (1, juce::dontSendNotification);
    presetBox.onChange = [this] { audioProcessor.loadPreset (presetBox.getSelectedId() - 1); };
    addAndMakeVisible (presetBox);

    setupKnob (macroSlider,  macroLabel,  "1000-7 MACRO");
    setupKnob (driveSlider,  driveLabel,  "RAZE DRIVE");
    setupKnob (toneSlider,   toneLabel,   "RAZE TONE");
    setupKnob (squashSlider, squashLabel, "BKB SQUASH");
    setupKnob (spaceSlider,  spaceLabel,  "GHOUL SPACE");
    setupKnob (outSlider,    outLabel,    "SOUL OUT");

    limiterButton.setColour (juce::ToggleButton::textColourId, juce::Colour (0xffe8c068));
    limiterButton.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffd92323));
    addAndMakeVisible (limiterButton);

    macroAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "macro_1000_7", macroSlider);
    driveAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "raze_drive",   driveSlider);
    toneAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "raze_tone",    toneSlider);
    squashAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "bkb_squash",   squashSlider);
    spaceAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "ghoul_space",  spaceSlider);
    outAtt     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "output_gain",  outSlider);
    limiterAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "bkb_limiter",  limiterButton);

    startTimerHz (30);
}

ShadowrazeFXAudioProcessorEditor::~ShadowrazeFXAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void ShadowrazeFXAudioProcessorEditor::setupKnob (juce::Slider& slider, juce::Label& label, const juce::String& text)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 20);
    addAndMakeVisible (slider);

    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setColour (juce::Label::textColourId, juce::Colour (0xffe8d5b5));
    label.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    addAndMakeVisible (label);
}

void ShadowrazeFXAudioProcessorEditor::timerCallback()
{
    const float target = audioProcessor.outputPeakLevel.load();
    smoothedMeter = smoothedMeter * 0.8f + target * 0.2f;
    repaint();
}

void ShadowrazeFXAudioProcessorEditor::paint (juce::Graphics& g)
{
    juce::ColourGradient bg (juce::Colour (0xff1a0d10), 0.0f, 0.0f,
                             juce::Colour (0xff090607), 0.0f, (float) getHeight(), false);
    g.setGradientFill (bg);
    g.fillAll();

    const float glow = juce::jlimit (0.25f, 1.0f, 0.25f + smoothedMeter * 0.75f);
    g.setColour (juce::Colour (0xffd92323).withAlpha (glow));
    g.drawRect (getLocalBounds().reduced (6), 2);

    g.setColour (juce::Colour (0xffe8c068));
    g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    g.drawText ("SHADOWRAZE FX", 24, 16, 260, 32, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xffa85555));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("ZXC AUDIO ENGINE // DOTA EDITION", 24, 44, 260, 18, juce::Justification::centredLeft);

    auto meterArea = juce::Rectangle<float> (24.0f, (float) getHeight() - 28.0f, (float) getWidth() - 48.0f, 10.0f);
    g.setColour (juce::Colour (0xff1f1214));
    g.fillRoundedRectangle (meterArea, 4.0f);
    auto fillW = meterArea.getWidth() * juce::jlimit (0.0f, 1.0f, smoothedMeter);
    g.setColour (smoothedMeter > 0.85f ? juce::Colour (0xffff3b3b) : juce::Colour (0xffb81d1d));
    g.fillRoundedRectangle (meterArea.withWidth (fillW), 4.0f);
}

void ShadowrazeFXAudioProcessorEditor::resized()
{
    presetBox.setBounds (getWidth() - 230, 22, 206, 28);

    macroLabel.setBounds (getWidth() / 2 - 75, 76, 150, 20);
    macroSlider.setBounds (getWidth() / 2 - 75, 96, 150, 145);

    const int yKnob = 265;
    const int w = 110, h = 105;
    const int startX = 35;
    const int step = 126;

    driveLabel.setBounds  (startX + step * 0, yKnob - 20, w, 18); driveSlider.setBounds  (startX + step * 0, yKnob, w, h);
    toneLabel.setBounds   (startX + step * 1, yKnob - 20, w, 18); toneSlider.setBounds   (startX + step * 1, yKnob, w, h);
    squashLabel.setBounds (startX + step * 2, yKnob - 20, w, 18); squashSlider.setBounds (startX + step * 2, yKnob, w, h);
    spaceLabel.setBounds  (startX + step * 3, yKnob - 20, w, 18); spaceSlider.setBounds  (startX + step * 3, yKnob, w, h);
    outLabel.setBounds    (startX + step * 4, yKnob - 20, w, 18); outSlider.setBounds    (startX + step * 4, yKnob, w, h);

    limiterButton.setBounds (getWidth() - 155, 145, 130, 30);
}
