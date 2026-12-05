<#
    Neues PB-Plugin-Repo aus der Vorlage anlegen:

        .\new-plugin.ps1 -Name "PB Chorus" -Code Chrs -Class Chorus -Categories "Fx Modulation" -Colour "#7a5cff"

    Legt "D:\Claude Projekte\PB Chorus" an: Vorlage mit ersetzten Platzhaltern, design\ und kit\ kopiert,
    JUCE 9.0.5 als Submodul (aus einem lokalen JUCE kopiert, kein großer Download), erster Commit.
    -Publish legt zusätzlich das private GitHub-Repo Faderhaus-vst/pb-chorus an und pusht.

    Codes: 4 Zeichen, eindeutig, einmal vergeben nie ändern (siehe PLAN.md).
#>
param(
    [Parameter(Mandatory = $true)][string]$Name,        # "PB Chorus"
    [Parameter(Mandatory = $true)][string]$Code,        # "Chrs"
    [Parameter(Mandatory = $true)][string]$Class,       # "Chorus" (C++-Name, ohne Leerzeichen)
    [string]$Categories = "Fx",                          # VST3-Kategorien, z.B. "Fx Modulation"
    [string]$Colour = "#5424db",
    [switch]$Publish
)

# Git schreibt Hinweise auf stderr - das sind keine Fehler; geprüft wird am Ende.
$ErrorActionPreference = "Continue"
$kitRoot = $PSScriptRoot
$projects = Split-Path $kitRoot -Parent
$target = "Pb" + $Class
$slug = ($Name.ToLower() -replace '[^a-z0-9]+', '-').Trim('-')          # "pb-chorus"
$folder = Join-Path $projects $Name
$words = ($Name -replace '^PB\s+', '') -split '\s+'
$initials = (($words | ForEach-Object { $_.Substring(0, 1) }) -join '').ToUpper()
if ($initials.Length -lt 2) { $initials = ($Name -replace '^PB\s+', '').Substring(0, [Math]::Min(2, ($Name -replace '^PB\s+', '').Length)) }

if ($Code.Length -ne 4) { Write-Host "Code muss genau 4 Zeichen haben." -ForegroundColor Red; exit 1 }
if (Test-Path $folder) { Write-Host "Gibt es schon: $folder" -ForegroundColor Red; exit 1 }

$map = @{ '@NAME@' = $Name; '@CODE@' = $Code; '@CLASS@' = $Class; '@TARGET@' = $target; '@CATEGORIES@' = $Categories;
          '@SLUG@' = $slug; '@COLOUR@' = $Colour; '@INITIALS@' = $initials }
function Expand([string]$text) { foreach ($k in $map.Keys) { $text = $text.Replace($k, $map[$k]) }; return $text }

# Vorlage kopieren (Dateinamen und Inhalt ersetzen)
$template = Join-Path $kitRoot "template"
Get-ChildItem $template -Recurse -File -Force | ForEach-Object {
    $rel = $_.FullName.Substring($template.Length + 1)
    $dest = Join-Path $folder (Expand $rel)
    New-Item -ItemType Directory -Force (Split-Path $dest -Parent) | Out-Null
    $content = [IO.File]::ReadAllText($_.FullName)
    [IO.File]::WriteAllText($dest, (Expand $content), (New-Object System.Text.UTF8Encoding($false)))
}

# Designsystem und Kit
Copy-Item (Join-Path $projects "Design System\design") (Join-Path $folder "design") -Recurse
Copy-Item (Join-Path $kitRoot "kit") (Join-Path $folder "kit") -Recurse

# Git + JUCE 9.0.5 als Submodul, Objekte aus einem lokalen JUCE übernehmen
Push-Location $folder
try {
    git init -q -b main

    # Autor wie in den übrigen Repos (noreply-Adresse von GitHub, nur in diesem Repo gesetzt)
    $reference = Join-Path $projects "Vocal Compressor"
    git config user.name (git -C $reference config user.name)
    git config user.email (git -C $reference config user.email)

    # JUCE 9.0.5: flach aus dem lokalen Stand klonen (schnell, kein großer Download), dann als Submodul übernehmen.
    # Auf GitHub Actions holt "submodules: recursive" denselben Commit vom Original.
    $localJuce = (Join-Path $projects "Vocal Compressor\libs\JUCE") -replace '\\', '/'
    git clone -q --depth 1 "file:///$localJuce" libs/JUCE
    git -C libs/JUCE remote set-url origin https://github.com/juce-framework/JUCE.git
    git submodule add -q https://github.com/juce-framework/JUCE.git libs/JUCE
    git submodule absorbgitdirs
    git add -A
    git commit -q -m "$Name 0.1.0: Geruest aus dem PB Kit"
    Write-Host "angelegt: $folder ($target, Code $Code, Repo $slug)"

    if ($Publish) {
        gh repo create "Faderhaus-vst/$slug" --private --source . --push
    }
}
finally { Pop-Location }
