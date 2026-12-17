#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "ExpanderDSP.h"

class ExpanderProcessor final : public juce::AudioProcessor
{
public:
    ExpanderProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override { expander.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                        { return true; }
    const juce::String getName() const override            { return JucePlugin_Name; }
    bool acceptsMidi() const override                      { return false; }
    bool producesMidi() const override                     { return false; }
    double getTailLengthSeconds() const override           { return 0.0; }
    int getNumPrograms() override                          { return 1; }
    int getCurrentProgram() override                       { return 0; }
    void setCurrentProgram (int) override                  {}
    const juce::String getProgramName (int) override       { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    dsp::Settings currentSettings() const;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> meterLevelDb { -120.0f }, meterGainDb { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float value (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    dsp::Expander expander;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> makeup;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ExpanderProcessor)
};
