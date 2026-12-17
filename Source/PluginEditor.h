#pragma once
#include "PluginProcessor.h"

class ExpanderEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ExpanderEditor (ExpanderProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override { repaint (graph.getUnion (meter)); }

    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    ExpanderProcessor& processor;
    std::array<Knob, 9> knobs;
    juce::ToggleButton sidechainButton { "External sidechain" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> sidechainAttachment;
    juce::Rectangle<int> graph, meter;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ExpanderEditor)
};
