$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$version = '1.0.3405.78'
$cache = Join-Path $PSScriptRoot '.cache'
New-Item -ItemType Directory -Force $cache,dist | Out-Null
$zip = Join-Path $cache "webview2-$version.zip"
if (!(Test-Path $zip)) {
    Invoke-WebRequest "https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/$version/microsoft.web.webview2.$version.nupkg" -OutFile $zip -UseBasicParsing
}
if ((Get-FileHash $zip).Hash -ne 'D035807B2AABA871E8C014759626F566E96934E6CE6F0587056EE81D5228C373') {throw 'Unexpected WebView2 SDK checksum'}
$sdk = Join-Path $cache $version
if (!(Test-Path "$sdk\lib\net462\Microsoft.Web.WebView2.Core.dll")) {Expand-Archive -LiteralPath $zip -DestinationPath $sdk -Force}
Copy-Item "$sdk\lib\net462\Microsoft.Web.WebView2.Core.dll","$sdk\runtimes\win-x64\native\WebView2Loader.dll" dist -Force
Copy-Item "$sdk\LICENSE.txt" dist\WebView2-LICENSE.txt
Copy-Item "$sdk\NOTICE.txt" dist\WebView2-NOTICE.txt
node tools/prepare.cjs
if ($LASTEXITCODE) {throw 'Asset build failed'}
& "$env:SystemRoot\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ /out:dist\CatCursor.exe /win32icon:src\cat.ico /reference:dist\Microsoft.Web.WebView2.Core.dll /reference:System.Drawing.dll /reference:System.Windows.Forms.dll src\*.cs
if ($LASTEXITCODE) {throw 'C# compiler failed'}
if (Test-Path README.md) {Copy-Item README.md dist}
Copy-Item LICENSE dist -Force
Copy-Item docs dist -Recurse -Force
