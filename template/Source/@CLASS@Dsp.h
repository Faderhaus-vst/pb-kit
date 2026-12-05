#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

/** DSP von @NAME@ - ohne JUCE-Processor, damit der Test ihn direkt messen kann. */
class @CLASS@Dsp
{
public:
    struct Settings
    {
        float mix = 1.0f;   // 0..1
    };

    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    /** Verarbeitet den Block an Ort und Stelle. Einstellungen werden pro Block übernommen und geglättet. */
    void process (juce::AudioBuffer<float>&, const Settings&);

private:
    double sampleRate = 44100.0;
    juce::SmoothedValue<float> mix { 1.0f };
};
