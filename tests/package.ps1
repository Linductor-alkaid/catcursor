# Validate an offline install without registering an app or changing shortcuts.
param([switch]$RunDesktop)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$dist = Join-Path $root 'dist'
$setup = [Reflection.Assembly]::Load([IO.File]::ReadAllBytes((Join-Path $dist 'CatCursor-Setup-0.4.1.exe')))
$zip = Join-Path $dist 'CatCursor-Portable-0.4.1-x64.zip'
$payload = $setup.GetManifestResourceStream('CatCursor.payload.zip')
try {
    if ((Get-FileHash -InputStream $payload).Hash -ne (Get-FileHash -LiteralPath $zip).Hash) {
        throw 'Portable archive does not match setup payload'
    }
} finally { $payload.Dispose() }

$cache = (New-Item -ItemType Directory -Path (Join-Path $root '.cache') -Force).FullName
$temp = Join-Path $cache ('package-' + [Guid]::NewGuid().ToString('N'))
[void](New-Item -ItemType Directory -Path $temp)
$local = $env:LOCALAPPDATA
try {
    # Call only the extraction step. Install() would update HKCU and stop running instances.
    $flags = [Reflection.BindingFlags]'Static,NonPublic'
    $extract = $setup.GetType('CatCursorSetup.Installer').GetMethod('ExtractPayload',$flags)
    [void]$extract.Invoke($null, [object[]]@([string]$temp))
    $stub = [Reflection.Assembly]::Load([IO.File]::ReadAllBytes((Join-Path $temp 'Uninstall.exe')))
    $reader = [IO.StreamReader]::new($stub.GetManifestResourceStream('CatCursor.files'))
    $names = [Collections.Generic.HashSet[string]]::new()
    try {
        while (!$reader.EndOfStream) {
            if (!$names.Add($reader.ReadLine())) { throw 'Duplicate uninstall entry' }
        }
    } finally { $reader.Dispose() }
    $files = @(Get-ChildItem -LiteralPath $temp -Recurse -File)
    if ($files.Count -ne 68 -or $names.Count -ne 67) { throw 'Unexpected package size' }
    foreach ($file in $files) {
        $name = $file.FullName.Substring($temp.Length + 1)
        if ($name -eq 'Uninstall.exe') { continue }
        if (!$names.Remove($name) -or $name -notmatch '^(CatCursor(Studio)?\.exe|LICENSE|README\.md|(QuickJS|PlutoVG|EUI-NEO)-LICENSE\.txt|assets\\(audio\\\w+\.mp3|\w+\\(actions|badge)\.png|cat\.png|[^\\]+\.(ttf|otf)))$') {
            throw "Unexpected package entry $name"
        }
        $expected = (Get-FileHash -LiteralPath (Join-Path $dist $name)).Hash
        if (!$file.Length -or (Get-FileHash -LiteralPath $file.FullName).Hash -ne $expected) {
            throw "Incorrect package entry $name"
        }
    }
    Write-Output 'Verified 67 files, portable archive, setup extraction and uninstall list'
    if ($RunDesktop) {
        $env:LOCALAPPDATA = Join-Path $temp 'profile'
        & (Join-Path $PSScriptRoot 'windows.ps1') -AppDirectory $temp
    }
} finally {
    $env:LOCALAPPDATA = $local
    $path = (Resolve-Path -LiteralPath $temp).Path
    if ($path -eq $temp -and (Split-Path -Parent $path) -eq $cache -and
        !((Get-Item -LiteralPath $path).Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        Remove-Item -LiteralPath $path -Recurse -Force
    }
}
