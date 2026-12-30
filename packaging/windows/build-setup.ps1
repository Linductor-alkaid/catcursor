param([switch]$UiAccess)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$dist = Join-Path $root 'dist'
$out = Join-Path $dist 'CatCursor-Setup-0.4.2.exe'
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
$payload = Join-Path $dist 'CatCursor-Portable-0.4.2-x64.zip'
$fileList = Join-Path $cache 'setup-files.txt'
$uninstaller = Join-Path $cache 'CatCursor-Uninstall.exe'
$compiler = @('/nologo', '/codepage:65001', '/target:winexe', '/platform:x64', '/optimize+',
    "/win32icon:$icon", '/reference:System.dll', '/reference:System.Core.dll', '/reference:System.Drawing.dll',
    '/reference:System.Windows.Forms.dll', '/reference:System.IO.Compression.dll',
    '/reference:System.IO.Compression.FileSystem.dll', '/reference:System.Security.dll')

# -UiAccess 安装包：要求 dist\CatCursor.exe 已是签名且清单 uiAccess="true" 的
# UIAccess 构建。安装器需要管理员权限，把程序装到 Program Files、把签名证书
# 公开部分装进本机受信任根，这样 Windows 才会允许宠物窗口进入 ZBID_UIACCESS
# band，盖住开始菜单、搜索、通知中心等系统浮层。
$trust = @()
$extraSetup = @()
$extraUninstall = @()
if ($UiAccess) {
    $exe = Join-Path $dist 'CatCursor.exe'
    $sig = Get-AuthenticodeSignature -FilePath $exe
    if ($sig.Status -ne 'Valid' -or !$sig.SignerCertificate) {
        throw 'dist\CatCursor.exe is not validly signed. Run .\build.ps1 -UiAccess first.'
    }
    $raw = [Text.Encoding]::UTF8.GetString([IO.File]::ReadAllBytes($exe))
    if ($raw -notmatch 'uiAccess="true"') {
        throw 'dist\CatCursor.exe is a standard build, not a UIAccess build. Run .\build.ps1 -UiAccess first.'
    }
    $cer = Join-Path $cache 'CatCursor-UIAccess.cer'
    Export-Certificate -Cert $sig.SignerCertificate -FilePath $cer -Force | Out-Null
    $trust += @("/resource:$cer,CatCursor.cert")
    $appManifest = Join-Path $PSScriptRoot 'setup.manifest'
    $extraSetup += @("/win32manifest:$appManifest")
    $extraUninstall += @("/win32manifest:$appManifest")
}

# Store a small uninstaller with its own file list instead of copying the whole
# installation archive into the application directory.
[System.IO.File]::WriteAllLines($fileList, [string[]]$names, [System.Text.Encoding]::UTF8)
& $csc @compiler @extraUninstall "/out:$uninstaller" "/resource:$fileList,CatCursor.files" @trust $source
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

& $csc @compiler @extraSetup "/out:$out" "/resource:$payload,CatCursor.payload.zip" "/resource:$uninstaller,CatCursor.uninstaller" @trust $source
if ($LASTEXITCODE) { throw 'Setup compilation failed' }
Remove-Item -LiteralPath $fileList, $uninstaller -Force
if ($trust.Count) {
    Get-Item -LiteralPath $out, $payload | Select-Object FullName, Length
    Write-Output "UIAccess installer signed with: $($sig.SignerCertificate.Subject)"
} else {
    Get-Item -LiteralPath $out, $payload | Select-Object FullName, Length
}
