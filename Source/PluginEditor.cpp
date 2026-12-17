#include "PluginEditor.h"

namespace
{
const juce::Colour background { 0xff171a1f }, panel { 0xff222730 }, grid { 0xff343b47 },
                   accent { 0xff4fc3a1 }, warm { 0xffe8a33d }, text { 0xffe6e9ee };
constexpr float floorDb = -80.0f;
}

ExpanderEditor::ExpanderEditor (ExpanderProcessor& p) : AudioProcessorEditor (p), processor (p)
{
    const char* ids[]   = { "threshold", "ratio", "knee", "range", "attack", "hold", "release", "schpf", "makeup" };
    const char* names[] = { "Threshold", "Ratio", "Knee", "Range", "Attack", "Hold", "Release", "SC HPF", "Makeup" };

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        k.slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
        k.slider.setColour (juce::Slider::rotarySliderOutlineColourId, grid);
        k.slider.setColour (juce::Slider::thumbColourId, text);
        k.slider.setColour (juce::Slider::textBoxTextColourId, text);
        k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
        k.label.setText (names[i], juce::dontSendNotification);
        k.label.setJustificationType (juce::Justification::centred);
        k.label.setColour (juce::Label::textColourId, text);
        addAndMakeVisible (k.slider);
        addAndMakeVisible (k.label);
        k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, ids[i], k.slider);
        k.slider.setTextValueSuffix (" " + p.apvts.getParameter (ids[i])->getLabel());
        k.slider.updateText();
    }

    sidechainButton.setColour (juce::ToggleButton::textColourId, text);
    sidechainButton.setColour (juce::ToggleButton::tickColourId, accent);
    addAndMakeVisible (sidechainButton);
    sidechainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "extsc", sidechainButton);

    setSize (640, 480);
    startTimerHz (30);
}

void ExpanderEditor::resized()
{
    auto area = getLocalBounds().reduced (16);
    sidechainButton.setBounds (area.removeFromTop (28).removeFromRight (170).withHeight (22));
    auto top = area.removeFromTop (200);
    meter = top.removeFromRight (48);
    top.removeFromRight (12);
    graph = top;
    area.removeFromTop (8);

    const int rowHeight = area.getHeight() / 2;
    auto row = area.removeFromTop (rowHeight);

    for (int i = 0; i < (int) knobs.size(); ++i)
    {
        if (i == 5) row = area.withSizeKeepingCentre (area.getWidth() * 4 / 5, area.getHeight());
        auto cell = row.removeFromLeft (getLocalBounds().reduced (16).getWidth() / 5);
        knobs[(size_t) i].label.setBounds (cell.removeFromTop (18));
        knobs[(size_t) i].slider.setBounds (cell.reduced (2));
    }
}

void ExpanderEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);
    g.setColour (text);
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText ("DOWNWARD EXPANDER", getLocalBounds().reduced (16).removeFromTop (22),
                juce::Justification::centredLeft);

    g.setColour (panel);
    g.fillRect (graph);
    g.fillRect (meter);

    const auto r = graph.toFloat();
    auto x = [&] (float db) { return juce::jmap (db, floorDb, 0.0f, r.getX(), r.getRight()); };
    auto y = [&] (float db) { return juce::jmap (db, floorDb, 0.0f, r.getBottom(), r.getY()); };

    g.setColour (grid);
    for (float db = -60.0f; db < 0.0f; db += 20.0f)
    {
        g.drawVerticalLine ((int) x (db), r.getY(), r.getBottom());
        g.drawHorizontalLine ((int) y (db), r.getX(), r.getRight());
    }
    g.drawLine (x (floorDb), y (floorDb), x (0.0f), y (0.0f));

    const auto s = processor.currentSettings();
    {
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (graph);

        g.setColour (warm.withAlpha (0.6f));
        g.drawVerticalLine ((int) x (s.thresholdDb), r.getY(), r.getBottom());

        juce::Path curve;
        for (int step = 0; step <= 160; ++step)
        {
            const float in = floorDb + 0.5f * (float) step;
            const float px = x (in), py = y (in + dsp::gainForLevel (in, s));
            if (step == 0) curve.startNewSubPath (px, py);
            else               curve.lineTo (px, py);
        }
        g.setColour (accent);
        g.strokePath (curve, juce::PathStrokeType (2.5f));

        const float level = processor.meterLevelDb.load();
        if (level > floorDb)
        {
            g.setColour (text);
            g.fillEllipse (x (level) - 4.0f, y (level + dsp::gainForLevel (level, s)) - 4.0f, 8.0f, 8.0f);
        }
    }

    // Gain reduction meter, top down.
    auto m = meter.reduced (10, 8);
    g.setFont (juce::FontOptions (12.0f));
    g.setColour (text);
    g.drawText ("GR", m.removeFromBottom (16), juce::Justification::centred);
    g.setColour (grid);
    g.fillRect (m);
    const float reduction = juce::jlimit (0.0f, 80.0f, -processor.meterGainDb.load());
    g.setColour (warm);
    g.fillRect (m.removeFromTop (juce::roundToInt ((float) m.getHeight() * reduction / 80.0f)));
}
