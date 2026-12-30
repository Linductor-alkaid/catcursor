$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$dist = Join-Path $root 'dist'
$out = Join-Path $dist 'CatCursor-Setup-0.4.1.exe'
$icon = Join-Path $root 'src\cat.ico'
$csc = "$env:SystemRoot\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$source = Join-Path $PSScriptRoot 'CatCursorSetup.cs'

# Package the two executables and the exact assets from this checkout.
# Ignore unrelated content and previous versions in the output directory.
$names = @('CatCursor.exe', 'CatCursorStudio.exe', 'README.md', 'LICENSE', 'EUI-NEO-LICENSE.txt',
           'QuickJS-LICENSE.txt', 'PlutoVG-LICENSE.txt', 'assets\Font Awesome 7 Free-Solid-900.otf',
           'assets\JingNanJunJunTi-JinNanJunJunTi-Bold-2.ttf')
$names += @(Get-ChildItem -LiteralPath (Join-Path $root 'assets') -File -Recurse |
    Where-Object { $_.Extension -in '.png', '.mp3' } |
    ForEach-Object { $_.FullName.Substring($root.Length + 1) })
foreach ($name in $names) {
    if (!(Test-Path -LiteralPath (Join-Path $dist $name) -PathType Leaf)) {
        throw "Missing dist\$name. Run .\build.ps1 first."
    }
}
$cache = Join-Path $root '.cache'
New-Item -ItemType Directory -Path $cache -Force | Out-Null
$payload = Join-Path $dist 'CatCursor-Portable-0.4.1-x64.zip'
$manifest = Join-Path $cache 'setup-files.txt'
$uninstaller = Join-Path $cache 'CatCursor-Uninstall.exe'
$compiler = @('/nologo', '/codepage:65001', '/target:winexe', '/platform:x64', '/optimize+',
    "/win32icon:$icon", '/reference:System.dll', '/reference:System.Core.dll', '/reference:System.Drawing.dll',
    '/reference:System.Windows.Forms.dll', '/reference:System.IO.Compression.dll',
    '/reference:System.IO.Compression.FileSystem.dll')

# Store a small uninstaller with its own file list instead of copying the whole
# installation archive into the application directory.
[System.IO.File]::WriteAllLines($manifest, [string[]]$names, [System.Text.Encoding]::UTF8)
& $csc @compiler "/out:$uninstaller" "/resource:$manifest,CatCursor.files" $source
if ($LASTEXITCODE) { throw 'Uninstaller compilation failed' }

Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archive = [System.IO.File]::Open($payload, [System.IO.FileMode]::Create, [System.IO.FileAccess]::Write)
try {
    $zip = [System.IO.Compression.ZipArchive]::new($archive, [System.IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($name in $names) {
            [void][System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
                $zip, (Join-Path $dist $name), $name.Replace('\','/'), [System.IO.Compression.CompressionLevel]::Optimal)
        }
    } finally { $zip.Dispose() }
} finally { $archive.Dispose() }

& $csc @compiler "/out:$out" "/resource:$payload,CatCursor.payload.zip" "/resource:$uninstaller,CatCursor.uninstaller" $source
if ($LASTEXITCODE) { throw 'Setup compilation failed' }
Remove-Item -LiteralPath $manifest, $uninstaller -Force
Get-Item -LiteralPath $out, $payload | Select-Object FullName, Length
