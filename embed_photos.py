"""Embed the photos in build-guide.html so the page stays one self-contained file.

Run after changing a photo:  uv run embed_photos.py
Fills the src of every <img data-file="photos/..." src="..."> with a data: URI.
"""
import base64
import re
from pathlib import Path

HERE = Path(__file__).resolve().parent
PAGE = HERE / 'build-guide.html'


def image(m):
    data = base64.b64encode((HERE / m.group(2)).read_bytes()).decode()
    return m.group(1) + 'data:image/jpeg;base64,' + data + m.group(4)


html, n = re.subn(r'(<img [^>]*?data-file="([^"]+)"[^>]*? src=")([^"]*)(")', image, PAGE.read_text(encoding='utf-8'))
PAGE.write_text(html, encoding='utf-8', newline='\n')
print(f'{n} photos embedded, {len(html) // 1024} KB')
