$ErrorActionPreference = 'Stop'
# Builds a single-file Windows installer from the existing dist\ output.
# Run .\build.ps1 first (this script does not compile CatCursor.exe itself).
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$dist = Join-Path $root 'dist'
$exe = Join-Path $dist 'CatCursor.exe'
if (!(Test-Path $exe)) { throw 'dist\CatCursor.exe not found. Run .\build.ps1 first.' }

$stage = Join-Path $PSScriptRoot '.stage'
$payload = Join-Path $PSScriptRoot 'payload.zip'
$out = Join-Path $dist 'CatCursor-Setup-0.3.2.exe'
$icon = Join-Path $root 'src\cat.ico'
$csc = "$env:SystemRoot\Microsoft.NET\Framework64\v4.0.30319\csc.exe"

# Stages the runtime files from dist; docs are for the repository, not the install.
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Path $stage | Out-Null
Get-ChildItem $dist | Where-Object { $_.Name -ne 'docs' -and $_.Name -notlike 'CatCursor-Setup-*.exe' } | ForEach-Object {
    Copy-Item $_.FullName -Destination $stage -Recurse -Force
}

if (Test-Path $payload) { Remove-Item $payload -Force }
Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $payload -CompressionLevel Optimal

# One WinForms exe with the payload embedded as a managed resource.
& $csc /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ /out:$out /win32icon:$icon `
    /resource:"$payload,CatCursor.payload.zip" `
    /reference:System.dll /reference:System.Core.dll /reference:System.Drawing.dll `
    /reference:System.Windows.Forms.dll /reference:System.IO.Compression.dll /reference:System.IO.Compression.FileSystem.dll `
    (Join-Path $PSScriptRoot 'CatCursorSetup.cs')
if ($LASTEXITCODE) { throw 'csc failed' }
Remove-Item $stage -Recurse -Force
Remove-Item $payload -Force
Get-Item $out | Select-Object FullName, Length
