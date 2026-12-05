<#
    Rendert die Bausteinbögen des PB Kit Demo in Hell und Dunkel (Deutsch, wie die Soll-Bilder) nach demo\shots
    und legt die Soll-Bilder aus dem Design-Paket daneben (<bogen>-<modus>-soll.png):

        & "D:\Claude Projekte\PB Kit\demo\snapshots.ps1"

    Vorher bauen: cmake -S demo -B demo\build -A x64; cmake --build demo\build --config Release --target PbKitDemoEditorSnapshot
#>
param([string[]] $Sheets = @("komponenten", "funktionsregler", "neue-regler", "kopf-presets", "bauteile", "nachtraege", "kopf-abschnitte", "plate", "anzeigen"))

$ErrorActionPreference = "Stop"
$exe = Join-Path $PSScriptRoot "build\Release\PbKitDemoEditorSnapshot.exe"
$out = Join-Path $PSScriptRoot "shots"
$soll = "D:\Claude Projekte\PB Inspect\design-ergebnisse\PB Alu (Standard)\pb-alu-v2\pb-alu\beispiele\bilder"
New-Item -ItemType Directory -Force $out | Out-Null

$env:PB_LANG = "de"
$env:PB_SETTINGS_FILE = Join-Path $env:TEMP "pb-kit-demo\settings.json"   # echte Einstellungen nicht anfassen
foreach ($sheet in $Sheets) {
    foreach ($mode in @(@{ theme = "light"; dir = "hell" }, @{ theme = "dark"; dir = "dunkel" })) {
        $env:PB_DEMO_SHEET = $sheet
        & $exe (Join-Path $out "$sheet-$($mode.dir).png") $mode.theme | Out-Null
        $ref = Join-Path $soll "$($mode.dir)\$sheet.png"
        if (Test-Path $ref) { Copy-Item $ref (Join-Path $out "$sheet-$($mode.dir)-soll.png") -Force }
    }
}
Remove-Item Env:PB_DEMO_SHEET, Env:PB_LANG, Env:PB_SETTINGS_FILE
Get-ChildItem $out -Filter *.png | Select-Object Name, Length
