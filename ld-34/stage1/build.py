# Builds stage1-guide.html from build-guide.html's CSS and drawing code plus stage1/body.html and stage1/stage1.js.
# Run from anywhere: python stage1/build.py
import pathlib
scratch = pathlib.Path(__file__).resolve().parent; root = scratch.parent
full = (root / 'build-guide.html').read_text(encoding='utf-8')
style = full[full.index('<style>'):full.index('</style>')+8]
lib = full[full.index('// ---------- tokens ----------'):full.index('// ---------- render all ----------')]
lib = lib.replace("document.getElementById('colorLegend').innerHTML=", "void ")
ghost = ("    if(c.t==='ghost'){if(!inR(c.r1))continue;const xa=X(c.r1)-P*.55,xb=X(c.r2)+P*.55,ya=YY(c.y1)-P*.45,yb=YY(c.y2)+P*.45;\n"
         "      s+=`<rect x=\"${xa}\" y=\"${ya}\" width=\"${xb-xa}\" height=\"${yb-ya}\" rx=\"4\" fill=\"var(--sheet)\" fill-opacity=\".55\" stroke=\"var(--muted)\" stroke-width=\"1.4\" stroke-dasharray=\"5 4\"/>"
         "<text x=\"${(xa+xb)/2}\" y=\"${(ya+yb)/2-6}\" class=\"silkb\" text-anchor=\"middle\" dominant-baseline=\"central\">${c.name}</text>"
         "<text x=\"${(xa+xb)/2}\" y=\"${(ya+yb)/2+9}\" class=\"silk\" text-anchor=\"middle\" dominant-baseline=\"central\">${c.sub}</text>`}\n")
anchor = "    if(c.t==='cap'){"
assert lib.count(anchor) == 1
lib = lib.replace(anchor, ghost + anchor)
lib = lib.replace("localStorage.getItem('ld34-done')", "localStorage.getItem('ld34-stage1-done')").replace("localStorage.setItem('ld34-done'", "localStorage.setItem('ld34-stage1-done'")
head = '''<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>LD-34 Stage 1 Build: Manuals and Pedals</title>
<meta name="claude:search" content="Stage 1 soldering guide for a Teensy 4.1 USB-MIDI organ encoder: two Fatar manuals and a diode-matrix pedalboard on the final board layout, with hole-by-hole drawings and wire lists, so later stages only add parts.">
<meta name="claude:viewport-fit-sides" content="cover">
<link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=IBM+Plex+Mono:wght@400;500;600&family=IBM+Plex+Sans+Condensed:wght@500;600&family=IBM+Plex+Sans:wght@400;500;600&display=swap">
'''
body = (scratch / 'body.html').read_text(encoding='utf-8')
tail = (scratch / 'stage1.js').read_text(encoding='utf-8')
out = head + style + '\n</head>\n<body>\n' + body + '\n<script>\n(()=>{\n' + lib + '\n\n' + tail + '</script>\n</body></html>\n'
(root / 'stage1-guide.html').write_text(out, encoding='utf-8', newline='\n')
print(len(out))
