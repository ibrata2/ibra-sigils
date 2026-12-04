"""Builds dist/app (offline page + fonts) for the Android and iPhone apps."""
import re, shutil, sys, pathlib
root = pathlib.Path(__file__).resolve().parent.parent
out = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else root / "dist" / "app"
if out.exists(): shutil.rmtree(out)
(out / "fonts").mkdir(parents=True)
body = (root / "web/index.html").read_text(encoding="utf-8")
body = re.sub(r'<link rel="(preconnect|stylesheet)" href="https://fonts\.(googleapis|gstatic)\.com[^>]*>\s*', "", body)
head = """<!doctype html>
<html lang="ar">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<style>
@font-face{font-family:"Readex Pro";src:url("fonts/ReadexPro.ttf") format("truetype");font-weight:160 700;font-display:swap}
@font-face{font-family:"Reem Kufi";src:url("fonts/ReemKufi.ttf") format("truetype");font-weight:400 700;font-display:swap}
html,body{margin:0}
:root{padding-top:env(safe-area-inset-top,0px);padding-bottom:env(safe-area-inset-bottom,0px)}
body{font-family:"Readex Pro",system-ui,sans-serif;-webkit-text-size-adjust:100%}
</style>
</head>
<body>
"""
(out / "index.html").write_text(head + body + "\n</body>\n</html>\n", encoding="utf-8")
for f in (root / "web/fonts").iterdir(): shutil.copy(f, out / "fonts" / f.name)
shutil.copy(root / "web/icon.png", out / "icon.png")
print("app ready:", out)
