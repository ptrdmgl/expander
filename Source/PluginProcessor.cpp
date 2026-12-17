#include "PluginProcessor.h"
#include "PluginEditor.h"

ExpanderProcessor::ExpanderProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                          .withInput ("Sidechain", juce::AudioChannelSet::stereo(), false)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout ExpanderProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto add = [&layout] (const char* id, const char* name, float min, float max,
                          float def, float centre, const char* unit)
    {
        juce::NormalisableRange<float> range (min, max, 0.01f);
        if (centre > min && centre < max) // skew is undefined at either end
            range.setSkewForCentre (centre);

        auto text = [] (float v, int) { return juce::String (v, std::abs (v) < 100.0f ? 1 : 0); };

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, range, def,
            juce::AudioParameterFloatAttributes().withLabel (unit).withStringFromValueFunction (text)));
    };

    add ("threshold", "Threshold", -80.0f,    0.0f, -40.0f,   0.0f, "dB");
    add ("ratio",     "Ratio",       1.0f,   20.0f,   2.0f,   4.0f, ":1");
    add ("knee",      "Knee",        0.0f,   24.0f,   6.0f,   0.0f, "dB");
    add ("range",     "Range",       0.0f,   80.0f,  40.0f,   0.0f, "dB");
    add ("attack",    "Attack",      0.1f,  100.0f,   2.0f,  10.0f, "ms");
    add ("hold",      "Hold",        0.0f,  500.0f,  20.0f,  50.0f, "ms");
    add ("release",   "Release",     5.0f, 2000.0f, 150.0f, 200.0f, "ms");
    add ("schpf",     "SC HPF",     20.0f, 2000.0f,  20.0f, 200.0f, "Hz");
    add ("makeup",    "Makeup",      0.0f,   24.0f,   0.0f,   0.0f, "dB");
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "extsc", 1 }, "External Sidechain", false));
    return layout;
}

dsp::Settings ExpanderProcessor::currentSettings() const
{
    return { value ("threshold"), value ("ratio"), value ("knee"), value ("range"),
             value ("attack"), value ("hold"), value ("release"), value ("schpf") };
}

void ExpanderProcessor::prepareToPlay (double sampleRate, int)
{
    expander.setSettings (currentSettings());
    expander.prepare (sampleRate);
    makeup.reset (sampleRate, 0.02);
    makeup.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (value ("makeup")));
}

bool ExpanderProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto monoOrStereo = [] (const juce::AudioChannelSet& set)
    {
        return set == juce::AudioChannelSet::mono() || set == juce::AudioChannelSet::stereo();
    };

    if (out != layouts.getMainInputChannelSet() || ! monoOrStereo (out))
        return false;

    // The sidechain is optional and can be mono or stereo, whatever the main bus is.
    const auto side = layouts.getChannelSet (true, 1);
    return side.isDisabled() || monoOrStereo (side);
}

void ExpanderProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    expander.setSettings (currentSettings());
    makeup.setTargetValue (juce::Decibels::decibelsToGain (value ("makeup")));

    auto mainBus = getBusBuffer (buffer, true, 0); // shares its channels with the output
    auto sideBus = getBusBuffer (buffer, true, 1); // has no channels if the host leaves it off

    // Falls back to the main input when no sidechain is connected.
    const bool external = value ("extsc") > 0.5f && sideBus.getNumChannels() > 0;
    const auto& keyBus = external ? sideBus : mainBus;

    const int channels = juce::jmin (mainBus.getNumChannels(), dsp::Expander::maxChannels);
    const int keyChannels = juce::jmin (keyBus.getNumChannels(), dsp::Expander::maxChannels);
    float maxLevel = -120.0f, minGain = 0.0f;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float key[dsp::Expander::maxChannels] {};
        for (int ch = 0; ch < keyChannels; ++ch)
            key[ch] = keyBus.getSample (ch, i);

        const float gain = expander.processFrame (key, keyChannels) * makeup.getNextValue();

        for (int ch = 0; ch < channels; ++ch)
            mainBus.getWritePointer (ch)[i] *= gain;

        maxLevel = juce::jmax (maxLevel, expander.getLevelDb());
        minGain  = juce::jmin (minGain, expander.getGainDb());
    }

    meterLevelDb.store (maxLevel);
    meterGainDb.store (minGain);
}

void ExpanderProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void ExpanderProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* ExpanderProcessor::createEditor() { return new ExpanderEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ExpanderProcessor(); }
