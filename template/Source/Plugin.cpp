#include "PbPlugin.h"
#include "@CLASS@Dsp.h"

using namespace juce;

/** @NAME@ */
class @CLASS@Processor : public pb::Processor
{
public:
    @CLASS@Processor() : pb::Processor (createLayout()) {}

    static pb::Layout createLayout()
    {
        pb::Layout layout;
        layout.add (pb::percentParam ("mix", "param.mix", 1.0f));   // Name = Schlüssel aus Source/Strings.cpp
        return layout;
    }

    juce::StringArray getEditorParameters() const override { return { "mix" }; }

    // Plugin-Farbe pc nach DESIGN-SCHEMA-ALU.md §4 (ohne Override: Alu-Indigo #8C93FF).
    // Eine Anzeige leitet von pb::Display ab (siehe Kommentar oben in kit/PbPlugin.h).
    // juce::Colour getPluginColour() const override { return juce::Colour (0xff8c93ff); }

    void prepareDsp (double newSampleRate, int maxBlockSize, int numChannels) override
    {
        dsp.prepare (newSampleRate, maxBlockSize, numChannels);
    }

    void resetDsp() override { dsp.reset(); }

    void processDsp (AudioBuffer<float>& buffer) override
    {
        @CLASS@Dsp::Settings s;
        s.mix = param ("mix");
        dsp.process (buffer, s);
    }

private:
    @CLASS@Dsp dsp;
};

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new @CLASS@Processor(); }
