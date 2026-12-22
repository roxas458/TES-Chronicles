"""Render actual game pages through SDL without a display or an external image library."""
import hashlib
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

exe = Path(sys.argv[1]).resolve()
screens = ("menu", "join", "settings", "creation", "hud", "inventory", "journal",
           "map", "pause", "dialogue", "resonator", "controls")


def capture(path, screen, width, height, language=()):
    subprocess.run([exe, "--capture-ui", screen, path, str(width), str(height), *language], check=True)
    data = path.read_bytes()
    if data[:2] != b"BM" or struct.unpack_from("<ii", data, 18) != (width, height):
        raise AssertionError(f"Bad SDL capture for {screen}")
    offset = struct.unpack_from("<I", data, 10)[0]
    depth = struct.unpack_from("<H", data, 28)[0] // 8
    if depth not in (3, 4):
        raise AssertionError("Unexpected BMP depth")
    pixels = data[offset:]
    # Sample actual color triples, not file metadata: a blank or monochrome
    # fallback must not be mistaken for a rendered page.
    if len({pixels[pos:pos+3] for pos in range(0, len(pixels)-3, depth*11)}) < 40:
        raise AssertionError(f"Blank interface: {screen}")
    return hashlib.sha256(pixels).digest()


with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp) / "screen.bmp"
    pages = [capture(path, name, 800, 450) for name in screens]
    if len(set(pages)) != len(screens):
        raise AssertionError("Distinct navigable screens returned identical pixels")
    if pages[0] == capture(path, "menu", 800, 450, ("ru",)):
        raise AssertionError("Russian menu didn't change the rendered page")
    capture(path, "inventory", 1024, 768, ("ru",))
    if subprocess.run([exe, "--capture-ui", "unknown", path]).returncode == 0:
        raise AssertionError("Invalid UI screen accepted")
