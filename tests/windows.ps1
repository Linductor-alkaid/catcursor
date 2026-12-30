# Use a private event namespace. No pointer warping, cursor replacement, or writes to settings.
param([switch]$Benchmark, [switch]$Taskbar, [switch]$Start, [string]$AppDirectory = (Join-Path (Split-Path $PSScriptRoot) 'dist'))
$ErrorActionPreference = 'Stop'
$exe = Join-Path $AppDirectory 'CatCursor.exe'
function Invoke-CatControl([string]$Command, [int]$Expected = 0) {
    $control = Start-Process -FilePath $exe -ArgumentList $Command -WindowStyle Hidden -PassThru -Wait
    if ($Command -eq '--test-taskbar' -and $control.ExitCode -eq 29) {
        throw 'The input desktop is inaccessible. The Explorer pixel test needs an unlocked interactive desktop.'
    }
    if ($control.ExitCode -ne $Expected) { throw "$Command returned $($control.ExitCode), expected $Expected" }
}
$previousSession = $env:CATCURSOR_TEST_SESSION
$frameLog = $null
try {
$env:CATCURSOR_TEST_SESSION = [Guid]::NewGuid().ToString('N')
Invoke-CatControl --test-desktop
Invoke-CatControl --band
if ($Taskbar) {
    Invoke-CatControl --test-taskbar
    Write-Output 'Explorer taskbar composited pixel and pointer hit test passed'
}
if ($Start) {
    # 仅在 UIAccess 构建（已签名并安装到 Program Files）时真正验证覆盖开始菜单，
    # 普通构建会输出 skipped。会短暂打开并关闭开始菜单，请先保存工作。
    $log = [IO.Path]::GetTempFileName()
    try {
        $p = Start-Process -FilePath $exe -ArgumentList '--test-start' -WindowStyle Hidden -RedirectStandardOutput $log -PassThru -Wait
        $text = Get-Content -LiteralPath $log -Raw -ErrorAction SilentlyContinue
        if ($text) { Write-Output $text.Trim() }
        if ($p.ExitCode -eq 29) { throw 'The input desktop is inaccessible. The Start menu test needs an unlocked interactive desktop.' }
        if ($p.ExitCode -ne 0) { throw "--test-start returned $($p.ExitCode)" }
    } finally { Remove-Item -LiteralPath $log -Force -ErrorAction SilentlyContinue }
}
Invoke-CatControl --active 1
$p = Start-Process -FilePath $exe -ArgumentList --smoke -WindowStyle Hidden -PassThru
Start-Sleep -Milliseconds 500
if ($p.HasExited) { throw "Smoke test failed, exit $($p.ExitCode)" }
Invoke-CatControl --active
Invoke-CatControl --toggle
Start-Sleep -Milliseconds 300
Invoke-CatControl --active 2
Invoke-CatControl --recall
Start-Sleep -Milliseconds 350
Invoke-CatControl --active
Invoke-CatControl --exit
if (!$p.WaitForExit(3500) -or $p.ExitCode) { throw 'Desktop did not exit cleanly' }
Invoke-CatControl --active 1
Write-Output 'Single topmost pet window, event-driven stacking with animation stopped, 432 popup crossing frames, yarn z-order, size and position at 100-200% DPI, click-through, native cursor creation, pause, recall and shutdown passed'
if (!$Benchmark) { return }
# Six seconds on an ellipse and 17 s stationary. Sample sleep after one full loop.
$frameLog = [IO.Path]::GetTempFileName()
$p = Start-Process -FilePath $exe -ArgumentList --benchmark -WindowStyle Hidden -RedirectStandardOutput $frameLog -PassThru
$clock = [Diagnostics.Stopwatch]::StartNew()
function Measure-CatPhase([string]$Phase, [double]$From, [double]$Until) {
    while ($clock.Elapsed.TotalSeconds -lt $From) { Start-Sleep -Milliseconds 25 }
    $p.Refresh()
    if ($p.HasExited) { throw "Benchmark exited $($p.ExitCode)" }
    $cpu = $p.TotalProcessorTime.TotalMilliseconds
    $t = $clock.Elapsed.TotalMilliseconds
    $working = @()
    $privateBytes = @()
    while ($clock.Elapsed.TotalSeconds -lt $Until) {
        Start-Sleep -Milliseconds 100
        $p.Refresh()
        $working += $p.WorkingSet64
        $privateBytes += $p.PrivateMemorySize64
    }
    $elapsed = $clock.Elapsed.TotalMilliseconds - $t
    $usage = $p.TotalProcessorTime.TotalMilliseconds - $cpu
    [PSCustomObject]@{
        Phase = $Phase
        Seconds = [math]::Round($elapsed/1000,2)
        CpuMs = [math]::Round($usage,2)
        MachineCpuPercent = [math]::Round(100*$usage/$elapsed/[Environment]::ProcessorCount,3)
        MeanWorkingSetMiB = [math]::Round(($working | Measure-Object -Average).Average / 1MB,2)
        MeanPrivateMiB = [math]::Round(($privateBytes | Measure-Object -Average).Average / 1MB,2)
    }
}
Measure-CatPhase 'Motion' 1 5.8
Measure-CatPhase 'Sleep' 17 22
if (!$p.WaitForExit(3500) -or $p.ExitCode) { throw 'Benchmark did not exit cleanly' }
$p.WaitForExit()
Get-Content -LiteralPath $frameLog
} finally {
    if ($frameLog) { Remove-Item -LiteralPath $frameLog -Force }
    $env:CATCURSOR_TEST_SESSION = $previousSession
}
