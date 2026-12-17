#pragma once
#include <algorithm>
#include <cmath>

// Plain C++ downward expander, independent of JUCE so it can be unit tested.
namespace dsp
{
struct Settings
{
    float thresholdDb = -40.0f, ratio = 2.0f, kneeDb = 6.0f, rangeDb = 40.0f;
    float attackMs = 2.0f, holdMs = 20.0f, releaseMs = 150.0f, scHpfHz = 20.0f;
};

// Static curve: gain in dB (<= 0) for a detector level in dB.
inline float gainForLevel (float levelDb, const Settings& s)
{
    const float over = levelDb - s.thresholdDb;
    const float slope = s.ratio - 1.0f;
    const float half = 0.5f * s.kneeDb;
    float gain = 0.0f;

    if (over <= -half)
        gain = slope * over;
    else if (over < half)
        gain = -slope * (over - half) * (over - half) / (2.0f * s.kneeDb);

    return std::max (gain, -s.rangeDb);
}

class Expander
{
public:
    static constexpr int maxChannels = 2;

    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        setSettings (settings);
        reset();
    }

    void reset()
    {
        envelope = 0.0f;
        gainDb = 0.0f;
        holdCounter = 0;
        for (auto& f : filters) f = {};
    }

    void setSettings (const Settings& s)
    {
        settings = s;
        attackCoeff  = coeff (s.attackMs);
        releaseCoeff = coeff (s.releaseMs);
        decayCoeff   = coeff (5.0f);
        holdSamples  = (int) (s.holdMs * 0.001 * sampleRate);

        // Second-order Butterworth high-pass for the detector only.
        const double f  = std::min ((double) s.scHpfHz, 0.45 * sampleRate);
        const double w  = 2.0 * 3.141592653589793 * f / sampleRate;
        const double cw = std::cos (w), alpha = std::sin (w) / std::sqrt (2.0);
        const double a0 = 1.0 + alpha;
        b0 = (float) ((1.0 + cw) * 0.5 / a0);
        b1 = (float) (-(1.0 + cw) / a0);
        b2 = b0;
        a1 = (float) (-2.0 * cw / a0);
        a2 = (float) ((1.0 - alpha) / a0);
    }

    // Takes one sample per channel, returns the linear gain to apply to all of them.
    float processFrame (const float* frame, int numChannels)
    {
        const bool useFilter = settings.scHpfHz > 20.5f;
        float peak = 0.0f;

        for (int ch = 0; ch < std::min (numChannels, maxChannels); ++ch)
        {
            auto& z = filters[ch];
            const float x = frame[ch];
            const float y = b0 * x + z.z1;
            z.z1 = b1 * x - a1 * y + z.z2;
            z.z2 = b2 * x - a2 * y;
            peak = std::max (peak, std::abs (useFilter ? y : x)); // stereo linked
        }

        // Peak detector with hold.
        if (peak >= envelope)         { envelope = peak; holdCounter = holdSamples; }
        else if (holdCounter > 0)     { --holdCounter; }
        else                          { envelope = std::max (peak, envelope * decayCoeff); }

        levelDb = 20.0f * std::log10 (std::max (envelope, 1.0e-6f));

        // Attack = opening (gain rising), release = closing (gain falling).
        const float target = gainForLevel (levelDb, settings);
        const float c = target > gainDb ? attackCoeff : releaseCoeff;
        gainDb = target + c * (gainDb - target);

        return std::pow (10.0f, gainDb * 0.05f);
    }

    float getGainDb() const  { return gainDb; }
    float getLevelDb() const { return levelDb; }

private:
    float coeff (float ms) const
    {
        return (float) std::exp (-1.0 / (std::max (ms, 0.01f) * 0.001 * sampleRate));
    }

    struct State { float z1 = 0.0f, z2 = 0.0f; };

    Settings settings;
    State filters[maxChannels];
    double sampleRate = 44100.0;
    float envelope = 0.0f, gainDb = 0.0f, levelDb = -120.0f;
    float attackCoeff = 0.0f, releaseCoeff = 0.0f, decayCoeff = 0.0f;
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    int holdSamples = 0, holdCounter = 0;
};
}
