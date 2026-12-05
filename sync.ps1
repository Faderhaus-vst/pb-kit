<#
    Kopiert das PB Kit (Ordner kit\) in alle PB-Plugin-Repos ("D:\Claude Projekte\PB *"):

        .\sync.ps1

    Nur in bestimmte Repos (z.B. während andere Sessions an anderen Plugins arbeiten):

        .\sync.ps1 -Only "PB Gain", "PB EQ"

    Danach im jeweiligen Repo bauen, testen und releasen.
#>
param([string[]] $Only)

$ErrorActionPreference = "Stop"
$source = Join-Path $PSScriptRoot "kit"
$root = Split-Path $PSScriptRoot -Parent

Get-ChildItem $root -Directory -Filter "PB *" | Where-Object { $_.FullName -ne $PSScriptRoot -and (Test-Path (Join-Path $_.FullName "kit")) } |
    Where-Object { -not $Only -or $Only -contains $_.Name } | ForEach-Object {
    $target = Join-Path $_.FullName "kit"
    Remove-Item $target -Recurse -Force
    Copy-Item $source $target -Recurse
    # Zeilenenden CRLF (core.autocrlf = true): sonst warnt git "LF will be replaced by CRLF" und Skripte mit
    # $ErrorActionPreference = "Stop" brechen ab
    Get-ChildItem $target -Recurse -File -Include *.h, *.cpp, *.cmake, *.md, *.txt | ForEach-Object {
        $text = [IO.File]::ReadAllText($_.FullName)
        $crlf = $text -replace "`r?`n", "`r`n"
        if ($crlf -ne $text) { [IO.File]::WriteAllText($_.FullName, $crlf, (New-Object Text.UTF8Encoding $false)) }
    }
    # Zeitstempel auf jetzt, sonst baut MSBuild geänderte Dateien nicht neu
    Get-ChildItem $target -Recurse -File | ForEach-Object { $_.LastWriteTime = Get-Date }
    Write-Host "aktualisiert: $($_.Name)"
}
