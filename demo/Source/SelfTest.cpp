// PB Kit: Selbsttest der Kit-Formatierung (Werttexte der Parameter-Bausteine), läuft über ctest.
//   demo\build\Release\PbKitSelfTest.exe

#include "PbPlugin.h"
#include <cstdio>

using namespace juce;

namespace
{
    int failures = 0;

    void check (const String& got, const String& want, const char* what)
    {
        const bool ok = got == want;
        if (! ok) ++failures;
        std::printf ("  %-56s %s\n", what, ok ? "ok" : ("FEHLER: \"" + got + "\" statt \"" + want + "\"").toRawUTF8());
    }

    String textOf (RangedAudioParameter& p, float value)
    {
        return p.getText (p.convertTo0to1 (value), 40);
    }
}

int main()
{
    ScopedJuceInitialiser_GUI gui;
    std::printf ("Kit: Werttexte\n");

    // signedValue: 0 Nachkommastellen wird gerundet (nicht "-24.1658")
    check (pb::signedValue (-24.1658f, 0, true), "-24", "signedValue -24.1658 / 0 Stellen");
    check (pb::signedValue (24.6f, 0, true), "+25", "signedValue +24.6 bipolar / 0 Stellen");
    check (pb::signedValue (24.6f, 0, false), "25", "signedValue 24.6 unipolar / 0 Stellen");
    check (pb::signedValue (-0.4f, 0, true), "0", "signedValue -0.4 -> 0 ohne Vorzeichen");
    check (pb::signedValue (-0.04f, 1, true), "0.0", "signedValue -0.04 / 1 Stelle -> 0.0");
    check (pb::signedValue (3.0f, 1, true), "+3.0", "signedValue +3.0 bipolar");
    check (pb::signedValue (-12.345f, 2, true), "-12.35", "signedValue 2 Stellen gerundet");

    auto pct = pb::floatParam ("p", "param.pan", -100.0f, 100.0f, 0.0f, "%", 0.0f, 0);
    check (textOf (*pct, -24.1658f), "-24 %", "floatParam (..., 0): -24.1658 %");
    auto ms = pb::msParam ("t", "param.time", 1.0f, 2000.0f, 100.0f);
    check (textOf (*ms, 123.456f), "123 ms", "msParam 123.456 ms -> 123 ms");
    check (textOf (*ms, 5.25f), "5.3 ms", "msParam 5.25 ms -> 5.3 ms");
    check (pb::panText (0.2f), "C", "panText 0 -> C");
    check (pb::panText (-40.0f), "L 40", "panText -40 -> L 40");

    std::printf ("\n%s\n", failures == 0 ? "ALLE TESTS BESTANDEN" : "TESTS FEHLGESCHLAGEN");
    return failures == 0 ? 0 : 1;
}
