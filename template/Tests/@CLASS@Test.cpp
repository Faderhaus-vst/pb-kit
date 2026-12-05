// Messprogramm für @NAME@ - läuft im Release-CI, Release nur wenn alles grün ist.
#include "@CLASS@Dsp.h"
#include "PbTest.h"

int main()
{
    pbtest::Report r ("@NAME@");
    constexpr double sr = 48000.0;

    @CLASS@Dsp dsp;
    dsp.prepare (sr, 512, 2);
    @CLASS@Dsp::Settings s;

    // Stille bleibt Stille
    auto x = pbtest::silence (0.5, sr);
    dsp.process (x, s);
    r.check (pbtest::peak (x) < 1.0e-6f, "Stille bleibt still");

    // keine NaN/Inf bei lautem Rauschen
    auto n = pbtest::noise (1.0, sr, 1.0f);
    dsp.process (n, s);
    r.check (pbtest::allFinite (n), "lautes Rauschen: keine ungültigen Werte");

    return r.finish();
}
