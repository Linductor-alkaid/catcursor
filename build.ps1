param([string]$EuiNeoDir = $env:EUI_NEO_DIR, [int]$Jobs = 6)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    $cmake = (Get-Command cmake.exe -ErrorAction SilentlyContinue).Source
    if (!$cmake) {
        $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
        if (Test-Path $vswhere) {
            $cmake = & $vswhere -latest -products * -find 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' | Select-Object -First 1
        }
    }
    if (!$cmake) { throw 'Install CMake 3.18+ and Visual Studio C++ desktop tools.' }
    $ctest = Join-Path (Split-Path $cmake) 'ctest.exe'
    $build = '.cache/native'
    $options = @('-S', '.', '-B', $build, '-A', 'x64', "-DEUI_NEO_DIR:PATH=$EuiNeoDir")
    & $cmake @options
    if ($LASTEXITCODE) { throw 'CMake configuration failed' }
    & $cmake --build $build --config Release --parallel $Jobs
    if ($LASTEXITCODE) { throw 'Native compilation failed' }
    & $cmake --install $build --config Release --prefix dist | Out-File '.cache/install.log'
    if ($LASTEXITCODE) { throw 'Unable to stage dist. Close Cat Cursor and Studio before rebuilding.' }
    Push-Location $build
    try {
        & $ctest -C Release --output-on-failure
        if ($LASTEXITCODE) { throw 'Native tests failed' }
    } finally { Pop-Location }
    Get-Item dist/CatCursor.exe, dist/CatCursorStudio.exe | Select-Object FullName,Length
} finally { Pop-Location }
