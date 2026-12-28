"""Puts the rendered frames into the preview page."""
import base64
import sys

frames, template, out = sys.argv[1:]
data = open(frames, "rb").read()
assert len(data) == (4 * 3 * 3 * 4 + 5 + 5 * 16 + 48 + 1 + 4) * 1360, len(data)
page = open(template, encoding="utf-8").read()
assert page.count("@@FRAMES@@") == 1
open(out, "w", encoding="utf-8").write(page.replace("@@FRAMES@@", base64.b64encode(data).decode()))
