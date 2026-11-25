# Builds the dist/ folder for IBRA SIGILS Lite: wraps web/index.html into a full
# offline page with bundled fonts, and fetches optional installer extras.
param([string]$Version = "1.0.0")
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$dist = Join-Path $root "dist"
$app  = Join-Path $dist "app"
if (Test-Path $dist) { Remove-Item $dist -Recurse -Force }
New-Item -ItemType Directory -Force -Path (Join-Path $app "fonts") | Out-Null

$body = Get-Content (Join-Path $root "web/index.html") -Raw -Encoding UTF8
$head = @"
<!doctype html>
<html lang="ar">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<style>
@font-face{font-family:"Readex Pro";src:url("fonts/ReadexPro.ttf") format("truetype");font-weight:160 700;font-display:swap}
@font-face{font-family:"Reem Kufi";src:url("fonts/ReemKufi.ttf") format("truetype");font-weight:400 700;font-display:swap}
html,body{margin:0}
body{font-family:"Readex Pro","Segoe UI",Tahoma,sans-serif}
</style>
</head>
<body>
"@
# Offline: drop the Google Fonts links (the fonts ship with the app).
$body = [regex]::Replace($body, '<link rel="(preconnect|stylesheet)" href="https://fonts\.(googleapis|gstatic)\.com[^>]*>\s*', '')
$html = $head + $body + "`n</body>`n</html>`n"
[System.IO.File]::WriteAllText((Join-Path $app "index.html"), $html, (New-Object System.Text.UTF8Encoding($false)))
Copy-Item (Join-Path $root "web/fonts/*") (Join-Path $app "fonts") -Force
Copy-Item (Join-Path $root "web/icon.png") $app -Force

# Optional extras for the installer (best effort).
$inst = Join-Path $root "installer"
try { Invoke-WebRequest "https://go.microsoft.com/fwlink/p/?LinkId=2124703" -OutFile (Join-Path $inst "MicrosoftEdgeWebview2Setup.exe") -UseBasicParsing } catch { Write-Host "WebView2 bootstrapper not downloaded: $_" }
try { Invoke-WebRequest "https://raw.githubusercontent.com/jrsoftware/issrc/main/Files/Languages/Unofficial/Arabic.isl" -OutFile (Join-Path $inst "Arabic.isl") -UseBasicParsing } catch { Write-Host "Arabic.isl not downloaded: $_" }
Write-Host "dist ready for $Version"
