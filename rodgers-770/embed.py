"""Copy the sketches and photos into build-guide.html so the page is one self-contained file.

Run from anywhere after editing a sketch or a photo:  python rodgers-770/embed.py
Sketch sources go into <script type="text/plain" id="..." data-file="..."> blocks;
photos go into <img data-file="..." src="..."> as data: URIs;
both sketch folders go, zipped, into <script id="zip-sketches"> as base64.
"""
import base64
import io
import re
import zipfile
from pathlib import Path

HERE = Path(__file__).parent
PAGE = HERE / 'build-guide.html'

html = PAGE.read_text(encoding='utf-8')


def script(m):
    src = (HERE / m.group(2)).read_text(encoding='utf-8')
    if '</script' in src:
        raise SystemExit(f'{m.group(2)} contains </script')
    return m.group(1) + '\n' + src + m.group(4)


def image(m):
    data = base64.b64encode((HERE / m.group(2)).read_bytes()).decode()
    return m.group(1) + 'data:image/jpeg;base64,' + data + m.group(4)


html, n1 = re.subn(r'(<script type="text/plain" id="[^"]+" data-file="([^"]+)">)(.*?)(</script>)', script, html, flags=re.S)
html, n2 = re.subn(r'(<img [^>]*?data-file="([^"]+)"[^>]*? src=")([^"]*)(")', image, html)


def sketch_zip(m):
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, 'w', zipfile.ZIP_DEFLATED) as z:
        for f in ('rodgers_tester/rodgers_tester.ino', 'rodgers_midi/rodgers_midi.ino', 'rodgers_midi/name.c'):
            z.write(HERE / f, f)
    return m.group(1) + base64.b64encode(buf.getvalue()).decode() + m.group(3)


html, n3 = re.subn(r'(<script type="text/plain" id="zip-sketches" data-zip="[^"]+">)(.*?)(</script>)', sketch_zip, html, flags=re.S)
PAGE.write_text(html, encoding='utf-8', newline='\n')
print(f'{PAGE.name}: {n1} sketches, {n2} photos, {n3} zip embedded, {len(html) // 1024} KB')
