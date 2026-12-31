$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$dist = Join-Path $root 'dist'

# Package the two executables and the exact assets from this checkout.
# Ignore unrelated content and previous versions in the output directory.
$names = @('CatCursor.exe', 'CatCursorStudio.exe', 'README.md', 'LICENSE', 'EUI-NEO-LICENSE.txt',
           'PlutoVG-LICENSE.txt', 'Kairo-LICENSE.txt', 'assets\Font Awesome 7 Free-Solid-900.otf',
           'assets\JingNanJunJunTi-JinNanJunJunTi-Bold-2.ttf')
$names += @('assets\workshop\sprout\manifest.json', 'assets\workshop\mint\manifest.json', 'assets\workshop\ember\manifest.json', 'assets\workshop\ember\model.glb', 'docs\workshop.md', 'docs\workshop.schema.json')
$names += @(Get-ChildItem -LiteralPath (Join-Path $root 'assets') -File -Recurse |
    Where-Object { $_.Extension -in '.png', '.mp3' } |
    ForEach-Object { $_.FullName.Substring($root.Length + 1) })
foreach ($name in $names) {
    if (!(Test-Path -LiteralPath (Join-Path $dist $name) -PathType Leaf)) {
        throw "Missing dist\$name. Run .\build.ps1 first."
    }
}
$names
