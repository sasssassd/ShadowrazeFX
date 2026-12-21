#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

ShadowrazeFXAudioProcessor::ShadowrazeFXAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout ShadowrazeFXAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        "macro_1000_7", "1000-7 (Macro)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 35.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        "raze_drive", "Raze (Drive)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 40.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        "raze_tone", "Raze (Tone)",
        juce::NormalisableRange<float> (400.0f, 18000.0f, 1.0f, 0.35f), 12000.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        "bkb_squash", "BKB (Squash)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 30.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        "ghoul_space", "Ghoul (Space)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 20.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        "output_gain", "Soul (Out)",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool>(
        "bkb_limiter", "BKB Limiter", true));

    return { params.begin(), params.end() };
}

void ShadowrazeFXAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32> (getTotalNumOutputChannels());

    toneFilter.prepare (spec);
    toneFilter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);

    bkbCompressor.prepare (spec);
    bkbCompressor.setAttack (4.0f);
    bkbCompressor.setRelease (65.0f);

    ghoulReverb.prepare (spec);

    smoothedDrive.reset (sampleRate, 0.02);
    smoothedOutGain.reset (sampleRate, 0.02);
}

void ShadowrazeFXAudioProcessor::releaseResources() {}

bool ShadowrazeFXAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ShadowrazeFXAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const float macro   = apvts.getRawParameterValue ("macro_1000_7")->load() * 0.01f;
    const float driveP  = apvts.getRawParameterValue ("raze_drive")->load() * 0.01f;
    const float toneHz  = apvts.getRawParameterValue ("raze_tone")->load();
    const float squash  = apvts.getRawParameterValue ("bkb_squash")->load() * 0.01f;
    const float space   = apvts.getRawParameterValue ("ghoul_space")->load() * 0.01f;
    const float outDb   = apvts.getRawParameterValue ("output_gain")->load();
    const bool limiter  = apvts.getRawParameterValue ("bkb_limiter")->load() > 0.5f;

    const float totalDrive = juce::jlimit (0.0f, 1.0f, driveP + macro * 0.55f);
    const float driveGain  = 1.0f + totalDrive * 18.0f;

    smoothedDrive.setTargetValue (driveGain);
    smoothedOutGain.setTargetValue (juce::Decibels::decibelsToGain (outDb));

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* data = buffer.getWritePointer (ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float g = smoothedDrive.getNextValue();
            const float x = data[i] * g;
            const float softClip = std::tanh (x);
            const float hardClip = juce::jlimit (-0.85f, 0.85f, x * 0.8f);
            float y = softClip * (1.0f - totalDrive * 0.4f) + hardClip * (totalDrive * 0.4f);
            if (! std::isfinite (y)) y = 0.0f;
            data[i] = y;
        }
    }

    toneFilter.setCutoffFrequency (toneHz);
    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> ctx (block);
    toneFilter.process (ctx);

    const float totalSquash = juce::jlimit (0.0f, 1.0f, squash + macro * 0.35f);
    bkbCompressor.setThreshold (-6.0f - totalSquash * 28.0f);
    bkbCompressor.setRatio (1.5f + totalSquash * 10.5f);
    bkbCompressor.process (ctx);

    buffer.applyGain (1.0f + totalSquash * 1.4f);

    juce::dsp::Reverb::Parameters revParams;
    revParams.roomSize = 0.65f + macro * 0.25f;
    revParams.damping  = 0.72f;
    revParams.width    = 1.0f;
    revParams.wetLevel = space * 0.55f;
    revParams.dryLevel = 1.0f - space * 0.25f;
    ghoulReverb.setParameters (revParams);
    ghoulReverb.process (ctx);

    float peak = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* data = buffer.getWritePointer (ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            float s = data[i] * smoothedOutGain.getNextValue();
            if (limiter)
                s = std::tanh (s * 1.15f) * 0.96f;
            if (! std::isfinite (s)) s = 0.0f;
            data[i] = s;
            peak = std::max (peak, std::abs (s));
        }
    }
    outputPeakLevel.store (peak);
}

void ShadowrazeFXAudioProcessor::loadPreset (int index)
{
    currentPresetIndex = juce::jlimit (0, 3, index);
    auto setParam = [this](const juce::String& id, float val)
    {
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (val));
    };

    if (currentPresetIndex == 0)
    {
        setParam ("macro_1000_7", 45.0f); setParam ("raze_drive", 38.0f);
        setParam ("raze_tone", 14500.0f); setParam ("bkb_squash", 55.0f);
        setParam ("ghoul_space", 22.0f);  setParam ("output_gain", -1.5f);
        setParam ("bkb_limiter", 1.0f);
    }
    else if (currentPresetIndex == 1)
    {
        setParam ("macro_1000_7", 75.0f); setParam ("raze_drive", 82.0f);
        setParam ("raze_tone", 3200.0f);  setParam ("bkb_squash", 60.0f);
        setParam ("ghoul_space", 0.0f);   setParam ("output_gain", -3.0f);
        setParam ("bkb_limiter", 1.0f);
    }
    else if (currentPresetIndex == 2)
    {
        setParam ("macro_1000_7", 88.0f); setParam ("raze_drive", 70.0f);
        setParam ("raze_tone", 16000.0f); setParam ("bkb_squash", 80.0f);
        setParam ("ghoul_space", 35.0f);  setParam ("output_gain", -2.5f);
        setParam ("bkb_limiter", 1.0f);
    }
    else
    {
        setParam ("macro_1000_7", 25.0f); setParam ("raze_drive", 20.0f);
        setParam ("raze_tone", 4500.0f);  setParam ("bkb_squash", 30.0f);
        setParam ("ghoul_space", 78.0f);  setParam ("output_gain", 0.0f);
        setParam ("bkb_limiter", 1.0f);
    }
}

void ShadowrazeFXAudioProcessor::setCurrentProgram (int index) { loadPreset (index); }

const juce::String ShadowrazeFXAudioProcessor::getProgramName (int index)
{
    static const char* names[] = { "ZXC Lead Vocal", "Shadowraze 808 Smash", "Midlane Scream", "Dark Intro" };
    return names[juce::jlimit (0, 3, index)];
}

void ShadowrazeFXAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void ShadowrazeFXAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessorEditor* ShadowrazeFXAudioProcessor::createEditor()
{
    return new ShadowrazeFXAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ShadowrazeFXAudioProcessor();
}
