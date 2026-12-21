#pragma once
#include "PluginProcessor.h"
#include "UI/DotaLookAndFeel.h"

class ShadowrazeFXAudioProcessorEditor : public juce::AudioProcessorEditor,
                                         private juce::Timer
{
public:
    explicit ShadowrazeFXAudioProcessorEditor (ShadowrazeFXAudioProcessor&);
    ~ShadowrazeFXAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob (juce::Slider& slider, juce::Label& label, const juce::String& text);

    ShadowrazeFXAudioProcessor& audioProcessor;
    DotaLookAndFeel dotaLaf;

    juce::ComboBox presetBox;
    juce::Slider macroSlider, driveSlider, toneSlider, squashSlider, spaceSlider, outSlider;
    juce::Label  macroLabel,  driveLabel,  toneLabel,  squashLabel,  spaceLabel,  outLabel;
    juce::ToggleButton limiterButton { "BKB LIMITER" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
        macroAtt, driveAtt, toneAtt, squashAtt, spaceAtt, outAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> limiterAtt;

    float smoothedMeter = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ShadowrazeFXAudioProcessorEditor)
};
