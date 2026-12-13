# Bogdy Menu - name check: other projects may be named only in NOTICE* and LICENSE* files.
# Fails (exit 1) and lists every tracked line elsewhere that names one. Run from anywhere:
#   pwsh -File scripts/check-names.ps1
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

# Built from pieces so this script does not trip itself.
$names = @('kero' + 'sene', 'acdev' + 'kit', 'vod' + 'ka', 'la' + 'rp', 'dar' + 'ner', 'fox' + 'hound',
           'gim' + 'zzy', 'marvi' + 'sak', 'sixeyed' + 'vixen', 'gamen' + '0ut')
$pattern = '(?i)' + ($names -join '|')

# Exact lines that are the game's own data, not a project name (in-game item names).
$allowedLines = @('    "' + 'Kero' + 'sene Tuesday Cropped Tank",')

$hits = @()
foreach ($file in (git ls-files)) {
    $leaf = Split-Path -Leaf $file
    if ($leaf -like 'NOTICE*' -or $leaf -like 'LICENSE*') { continue }
    if ($file -match $pattern) { $hits += "$file (file name)" }
    $path = Join-Path $root $file
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { continue }
    $bytes = [IO.File]::ReadAllBytes($path)
    if ($bytes -contains 0) { continue }  # binary
    $n = 0
    foreach ($line in [Text.Encoding]::UTF8.GetString($bytes) -split "`n") {
        $n++
        $l = $line.TrimEnd("`r")
        if ($l -match $pattern -and $allowedLines -notcontains $l) { $hits += "${file}:${n}: $($l.Trim())" }
    }
}
if ($hits.Count) {
    $hits | ForEach-Object { Write-Output $_ }
    Write-Output "check-names: $($hits.Count) hit(s) outside NOTICE*/LICENSE*"
    exit 1
}
Write-Output 'check-names: OK'
