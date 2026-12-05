#include "@CLASS@Dsp.h"

void @CLASS@Dsp::prepare (double sr, int, int)
{
    sampleRate = sr;
    mix.reset (sr, 0.02);
    reset();
}

void @CLASS@Dsp::reset()
{
}

void @CLASS@Dsp::process (juce::AudioBuffer<float>& buffer, const Settings& s)
{
    mix.setTargetValue (s.mix);
    juce::ignoreUnused (buffer);
    // TODO: Effekt
}
