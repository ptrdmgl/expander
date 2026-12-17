#include "../Source/ExpanderDSP.h"
#include <cstdio>

static int failures = 0;
static void check (const char* name, float got, float want, float tol)
{
    const bool ok = std::abs (got - want) <= tol;
    failures += ok ? 0 : 1;
    std::printf ("%s %-34s got %8.2f  want %8.2f\n", ok ? "PASS" : "FAIL", name, got, want);
}

// Feeds a sine at the given peak level and returns the final gain in dB.
static float settle (dsp::Expander& e, float peakDb, float hz, double seconds, double fs = 48000.0)
{
    const float amp = std::pow (10.0f, peakDb / 20.0f);
    for (int i = 0; i < (int) (seconds * fs); ++i)
    {
        const float x = amp * (float) std::sin (6.283185307 * hz * i / fs);
        e.processFrame (&x, 1);
    }
    return e.getGainDb();
}

int main()
{
    dsp::Settings s;
    s.kneeDb = 0.0f;
    check ("curve above threshold",   dsp::gainForLevel (-20, s),   0, 0.001f);
    check ("curve 10 dB below, 2:1",  dsp::gainForLevel (-50, s), -10, 0.001f);
    check ("curve range limit",       dsp::gainForLevel (-120, s), -40, 0.001f);
    s.kneeDb = 6.0f;
    check ("knee top is continuous",    dsp::gainForLevel (-37, s),  0, 0.001f);
    check ("knee bottom is continuous", dsp::gainForLevel (-43, s), -3, 0.001f);
    check ("knee centre",               dsp::gainForLevel (-40, s), -0.75f, 0.001f);

    for (double fs : { 44100.0, 96000.0 })
    {
        dsp::Expander e;
        e.setSettings (s);
        e.prepare (fs);
        check ("loud sine passes",        settle (e, -10, 1000, 1.0, fs),   0, 0.05f);
        check ("quiet sine attenuated",   settle (e, -55, 1000, 3.0, fs), -15, 0.3f);
        check ("50 Hz holds steady",      settle (e, -55,   50, 3.0, fs), -15, 0.3f);
        check ("reopens on loud signal",  settle (e, -10, 1000, 0.1, fs),   0, 0.05f);
    }

    dsp::Expander e;
    s.scHpfHz = 1000.0f;
    e.setSettings (s);
    e.prepare (48000.0);
    check ("sidechain HPF ignores rumble", settle (e, -20, 50, 3.0), -32, 2.0f);

    std::printf ("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
