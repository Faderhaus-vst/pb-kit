# Sammelt die lokalen TEST-Builds ("<Name> (test).vst3") aller eigenen Projekte in einen Testordner,
# den man in der DAW als Plugin-Ordner einträgt. Veröffentlichte Plugins kommen über Faderhaus -
# im Testordner liegt nur, was noch nicht released ist, damit man beides auseinanderhalten kann.
#
# Test-Build eines Plugins (im Plugin-Repo):
#   cmake -S . -B build-test -A x64 -DPB_TEST_BUILD=ON
#   cmake --build build-test --config Release --parallel
# Dann:
#   & "D:\Claude Projekte\PB Kit\collect-vsts.ps1"
param(
    # Unter Common Files\VST3: FL Studio sucht in selbst eingetragenen Ordnern nur VST2, VST3 nur hier.
    # (Faderhaus hat dem Nutzer Schreibrechte auf ...\VST3\Faderhaus gegeben, der Unterordner erbt sie.)
    [string]$Target = "C:\Program Files\Common Files\VST3\Faderhaus\Test",
    [string]$Root = "D:\Claude Projekte"
)
$ErrorActionPreference = "Stop"
New-Item -ItemType Directory -Force $Target | Out-Null

$collected = @()
foreach ($proj in Get-ChildItem $Root -Directory) {
    if ($proj.Name -eq "PB Kit") { continue }
    $bundles = @()
    foreach ($b in Get-ChildItem $proj.FullName -Directory -Filter "build*" -ErrorAction SilentlyContinue) {
        foreach ($a in Get-ChildItem $b.FullName -Directory -Filter "*_artefacts" -ErrorAction SilentlyContinue) {
            $v = Join-Path $a.FullName "Release\VST3"
            if (Test-Path -LiteralPath $v) {
                $bundles += Get-ChildItem -LiteralPath $v -Directory | Where-Object Name -like "* (test).vst3"
            }
        }
    }
    # pro Bundle-Name nur das neueste
    foreach ($g in $bundles | Group-Object Name) {
        $src = $g.Group | Sort-Object LastWriteTime -Descending | Select-Object -First 1
        $dst = Join-Path $Target $src.Name
        $collected += $src.Name
        try {
            if (Test-Path -LiteralPath $dst) { Remove-Item -LiteralPath $dst -Recurse -Force }
            Copy-Item -LiteralPath $src.FullName $dst -Recurse
            "{0,-34} {1:dd.MM. HH:mm}  ({2})" -f $src.Name, $src.LastWriteTime, $proj.Name
        } catch {
            # belegt (DAW hat es geladen oder ein Build schreibt gerade) - die anderen trotzdem kopieren
            "{0,-34} UEBERSPRUNGEN (belegt): {1}" -f $src.Name, $_.Exception.Message
        }
    }
}

# Alles andere (Release-Kopien, alte Tests ohne Build) aus dem Testordner entfernen
foreach ($old in Get-ChildItem -LiteralPath $Target -Directory | Where-Object { $collected -notcontains $_.Name }) {
    try { Remove-Item -LiteralPath $old.FullName -Recurse -Force; "{0,-34} entfernt" -f $old.Name }
    catch { "{0,-34} NICHT ENTFERNT (belegt)" -f $old.Name }
}
"`n$($collected.Count) Test-Plugins in $Target"
