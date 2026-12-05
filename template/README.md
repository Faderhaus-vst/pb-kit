# @NAME@

Plugin der PB-Serie (Hersteller Faderhaus), VST3 für Windows. Installation über Faderhaus.

- DSP: `Source/@CLASS@Dsp.*` · Regler und Editor: `Source/Plugin.cpp` · Messtest: `Tests/@CLASS@Test.cpp`
- `kit/` (PB Kit) und `design/` (Designsystem) sind Kopien - geändert wird nur in
  `D:\Claude Projekte\PB Kit` bzw. `D:\Claude Projekte\Design System`, dann deren `sync.ps1`.

Bauen: `cmake -S . -B build -A x64` und `cmake --build build --config Release`.
Test: `build\@TARGET@Test_artefacts\Release\@TARGET@Test.exe`.
Release: `VERSION` hochsetzen, committen, Tag `vX.Y.Z` pushen - GitHub baut, testet und veröffentlicht `@TARGET@.vst3.zip`.
