param(
    [string]$EuiNeoDir = $env:EUI_NEO_DIR,
    [int]$Jobs = 6,
    [switch]$UiAccess,
    [string]$InstallDir = (Join-Path $env:ProgramFiles 'CatCursor')
)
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
    # -UiAccess 时清单带 uiAccess="true"，让浮层窗口能建进 ZBID_UIACCESS band（开始菜单之上）。
    $uiaccessValue = if ($UiAccess) { 'ON' } else { 'OFF' }
    $options = @('-S', '.', '-B', $build, '-A', 'x64', "-DEUI_NEO_DIR:PATH=$EuiNeoDir",
                 "-DCATCURSOR_UIACCESS:BOOL=$uiaccessValue")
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

    if (!$UiAccess) { return }

    # ---- UIAccess 后处理：本机自签证书 → 签名 → 安装到 Program Files ----
    # Windows 只给「清单声明 uiAccess=true + Authenticode 签名受本机信任 +
    # 位于 Program Files 等受保护目录」的进程授予 UIAccess 令牌，三者缺一不可。
    $principal = [Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()
    if (!$principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
        throw 'UIAccess build needs an elevated shell: the certificate goes to the machine store and the app installs under Program Files.'
    }

    # 1. 复用或创建本机代码签名证书（私钥留在 LocalMachine\My）
    $subject = 'CN=CatCursor UIAccess (Local)'
    $cert = Get-ChildItem Cert:\LocalMachine\My |
        Where-Object { $_.Subject -eq $subject -and $_.HasPrivateKey -and $_.NotAfter -gt (Get-Date).AddDays(30) } |
        Sort-Object NotAfter -Descending | Select-Object -First 1
    if (!$cert) {
        $cert = New-SelfSignedCertificate -Type CodeSigningCert -Subject $subject `
            -CertStoreLocation Cert:\LocalMachine\My -KeyAlgorithm RSA -KeyLength 2048 `
            -HashAlgorithm SHA256 -NotAfter (Get-Date).AddYears(5) `
            -KeyUsage DigitalSignature -TextExtension @('2.5.29.37={text}1.3.6.1.5.5.7.3.3')
    }

    # 2. 把证书（公开部分）放进本机受信任的根证书颁发机构，否则签名不被信任
    $cer = Join-Path $env:TEMP ("CatCursor-UIAccess-" + [Guid]::NewGuid().ToString('N') + '.cer')
    try {
        Export-Certificate -Cert $cert -FilePath $cer | Out-Null
        if (!(Get-ChildItem Cert:\LocalMachine\Root | Where-Object Thumbprint -eq $cert.Thumbprint)) {
            Import-Certificate -FilePath $cer -CertStoreLocation Cert:\LocalMachine\Root | Out-Null
        }
    } finally {
        Remove-Item -LiteralPath $cer -Force -ErrorAction SilentlyContinue
    }

    # 3. 给 dist\CatCursor.exe 签名（只需签桌面浮层进程）
    $exe = Join-Path $PSScriptRoot 'dist\CatCursor.exe'
    $signature = Set-AuthenticodeSignature -FilePath $exe -Certificate $cert -HashAlgorithm SHA256
    if ($signature.Status -ne 'Valid') {
        throw "Signing failed: $($signature.Status) $($signature.StatusMessage)"
    }

    # 与安装包使用同一份文件清单，避免把旧构建残留带入受保护目录。
    $names = @( & (Join-Path $PSScriptRoot 'packaging\windows\payload-files.ps1') )

    # 4. 停掉正在运行的旧实例，否则复制会被占用文件阻塞
    if (Get-Process -Name CatCursor, CatCursorStudio -ErrorAction SilentlyContinue) {
        Start-Process -FilePath $exe -ArgumentList '--exit' -WindowStyle Hidden -Wait -ErrorAction SilentlyContinue
        Start-Sleep -Milliseconds 1200
        Get-Process -Name CatCursor, CatCursorStudio -ErrorAction SilentlyContinue |
            Stop-Process -Force -ErrorAction SilentlyContinue
        Start-Sleep -Milliseconds 300
    }

    # 5. 复制到受保护目录（UIAccess 只信任 Program Files 等安全位置）
    if (Test-Path -LiteralPath $InstallDir) { Remove-Item -LiteralPath $InstallDir -Recurse -Force }
    New-Item -ItemType Directory -Path $InstallDir -Force | Out-Null
    $dist = Join-Path $PSScriptRoot 'dist'
    foreach ($name in $names) {
        $target = Join-Path $InstallDir $name
        [void][IO.Directory]::CreateDirectory((Split-Path -Parent $target))
        Copy-Item -LiteralPath (Join-Path $dist $name) -Destination $target -Force
    }

    $installed = Join-Path $InstallDir 'CatCursor.exe'
    Write-Output "UIAccess build installed: $installed"
    $check = Get-AuthenticodeSignature -FilePath $installed
    Write-Output "Signature: $($check.Status) ($($check.SignerCertificate.Subject))"
} finally { Pop-Location }
