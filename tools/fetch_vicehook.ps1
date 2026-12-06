# Bogdy Menu - get the ViceHook.dll we ship: the exact binary ACDevkit ships in the official Kerosene release
# (built from ACDevkit/vicehook, branch larp-support: ViceHook 0.3.2 + larp + SDL 3 pads, MIT).
# The zip's SHA-256 is pinned below, and the DLL's SHA-256 is printed so each release records what it ships.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\fetch_vicehook.ps1
#
# Writes build\ViceHook.dll. Nothing else is taken from the Kerosene zip.
$ErrorActionPreference = 'Stop'
# .NET hashing: Get-FileHash can be missing when Windows PowerShell starts from PowerShell 7.
function Get-Sha256([string]$path) {
    $fs = [IO.File]::OpenRead($path)
    try { -join ([Security.Cryptography.SHA256]::Create().ComputeHash($fs) | ForEach-Object { $_.ToString('x2') }) }
    finally { $fs.Dispose() }
}
$root = Split-Path -Parent $PSScriptRoot
$url = 'https://github.com/ACDevkit/Kerosene/releases/download/v0.8.1-alpha/Kerosene-0.8.1-alpha-victory-darner.zip'
$zipSha = 'b7ecaa9d49f570d765e246aacfcf9a579d5c27071d528cc6b086c15599d8a3ca'
$build = Join-Path $root 'build'
New-Item -ItemType Directory -Force $build | Out-Null
$tmp = Join-Path ([IO.Path]::GetTempPath()) ('bogdy-vicehook-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force $tmp | Out-Null
try {
    $zip = Join-Path $tmp 'kerosene.zip'
    Invoke-WebRequest -Uri $url -OutFile $zip -UseBasicParsing
    $got = Get-Sha256 $zip
    if ($got -ne $zipSha) { throw "Kerosene zip SHA-256 mismatch: $got (expected $zipSha)" }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $z = [IO.Compression.ZipFile]::OpenRead($zip)
    try {
        $entry = $z.Entries | Where-Object { $_.FullName -eq 'mods/ViceHook.dll' } | Select-Object -First 1
        if (-not $entry) { throw 'mods/ViceHook.dll not in the Kerosene zip' }
        [IO.Compression.ZipFileExtensions]::ExtractToFile($entry, (Join-Path $build 'ViceHook.dll'), $true)
    } finally { $z.Dispose() }
    $dll = Get-Sha256 (Join-Path $build 'ViceHook.dll')
    Write-Output "build\ViceHook.dll  sha256:$dll  (from Kerosene 0.8.1-alpha, zip sha256:$zipSha)"
} finally {
    Remove-Item -Recurse -Force $tmp -ErrorAction SilentlyContinue
}
