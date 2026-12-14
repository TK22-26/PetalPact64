"""Render the project's SVG artwork with the Python standard library.

The icon sources use a 256-unit viewBox, solid fills and vertical two-stop
gradients. Keep geometry to circles and closed M/L/Q/C paths.
"""
import math
from pathlib import Path
import re
import struct
import xml.etree.ElementTree as ET
import zlib


def _color(value):
    if not re.fullmatch(r"#[0-9A-Fa-f]{6}", value):
        raise ValueError(f"Unsupported icon color {value!r}")
    return tuple(bytes.fromhex(value[1:]))


def _outline(shape):
    if shape.tag.endswith("}circle"):
        center = complex(float(shape.get("cx")), float(shape.get("cy")))
        radius = float(shape.get("r"))
        return [center + radius * complex(math.cos(i * math.tau / 96),
                                          math.sin(i * math.tau / 96))
                for i in range(96)]
    if not shape.tag.endswith("}path"):
        raise ValueError(f"Unexpected icon element {shape.tag}")
    tokens = iter(re.findall(r"[A-Za-z]|-?\d+(?:\.\d+)?", shape.attrib["d"]))

    def point():
        return complex(float(next(tokens)), float(next(tokens)))

    if next(tokens) != "M":
        raise ValueError("Icon paths must begin with M")
    points = [point()]
    for command in tokens:
        if command == "Z" and next(tokens, None) is None:
            return points
        if command == "L":
            points.append(point())
        elif command in ("Q", "C"):
            a, b, c = points[-1], point(), point()
            d = point() if command == "C" else None
            for i in range(1, 25):
                t = i / 24
                u = 1 - t
                if d is None:
                    points.append(u*u*a + 2*u*t*b + t*t*c)
                else:
                    points.append(u**3*a + 3*u*u*t*b + 3*u*t*t*c + t**3*d)
        else:
            raise ValueError(f"Unexpected icon path command {command}")
    raise ValueError("Unclosed icon path")


def _artwork(path):
    root = ET.parse(path).getroot()
    if root.get("viewBox") != "0 0 256 256":
        raise ValueError("Expected a 256-unit icon")
    fills = {}
    for element in root:
        if element.tag.endswith("}defs"):
            for gradient in element:
                top, bottom = gradient
                fills["url(#" + gradient.attrib["id"] + ")"] = (
                    _color(top.attrib["stop-color"]), _color(bottom.attrib["stop-color"]))
        else:
            value = element.attrib["fill"]
            colors = fills[value] if value in fills else (_color(value),) * 2
            yield _outline(element), colors


def _render(art, size):
    # Four by four coverage samples. Each scanline intersects an edge at
    # most once, and half-open ends count shared vertices exactly once.
    n = size * 4
    pixels = [0] * (n * n)
    for outline, (top, bottom) in art:
        xy = [p * (n / 256) for p in outline]
        rows = [[] for _ in range(n)]
        for a, b in zip(xy, xy[1:] + xy[:1]):
            if a.imag > b.imag:
                a, b = b, a
            if a.imag == b.imag:
                continue
            slope = (b.real - a.real) / (b.imag - a.imag)
            start = max(0, math.ceil(a.imag - 0.5))
            stop = min(n, math.ceil(b.imag - 0.5))
            for y in range(start, stop):
                x = a.real + (y + 0.5 - a.imag) * slope
                rows[y].append(min(n, max(0, math.ceil(x - 0.5))))
        low, high = min(p.imag for p in xy), max(p.imag for p in xy)
        for y, row in enumerate(rows):
            if not row:
                continue
            row.sort()
            t = (y + 0.5 - low) / (high - low)
            r, g, b = (round(a + (b-a)*t) for a, b in zip(top, bottom))
            # Extra space between channels keeps the coverage sums independent.
            packed = (1 << 48) | (r << 32) | (g << 16) | b
            for left, right in zip(row[::2], row[1::2]):
                pixels[y*n + left:y*n + right] = [packed] * (right - left)

    rgba = bytearray()
    for y in range(0, n*n, n*4):
        for x in range(y, y+n, 4):
            total = sum(sum(pixels[i:i+4]) for i in range(x, x+n*4, n))
            count = total >> 48
            if count:
                for shift in (32, 16, 0):
                    rgba.append((((total >> shift) & 65535) + count//2) // count)
                rgba.append((255*count + 8) // 16)
            else:
                rgba.extend(b"\0\0\0\0")
    return bytes(rgba)


def _png(size, rgba):
    def chunk(kind, content):
        return (struct.pack(">I", len(content)) + kind + content +
                struct.pack(">I", zlib.crc32(kind + content)))

    header = struct.pack(">2I5B", size, size, 8, 6, 0, 0, 0)
    lines = b"".join(b"\0" + rgba[i:i+size*4] for i in range(0, len(rgba), size*4))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) +
            chunk(b"IDAT", zlib.compress(lines, 9)) + chunk(b"IEND", b""))


def build_icon(svg, stage, linux):
    """Emit a 64x64 SDL ARGB8888 initializer or a Windows icon and resource."""
    stage = Path(stage)
    stage.mkdir(parents=True, exist_ok=True)
    art = list(_artwork(Path(svg)))
    if linux:
        rgba = _render(art, 64)
        words = [f"0x{a:02x}{r:02x}{g:02x}{b:02x}," for r, g, b, a in
                 struct.iter_unpack("4B", rgba)]
        (stage / "icon.inc").write_text(
            "".join("".join(words[i:i+8]) + "\n" for i in range(0, len(words), 8)),
            encoding="ascii", newline="\n")
        return

    sizes = (16, 20, 24, 32, 40, 48, 64, 96, 128, 256)
    entries = bytearray(struct.pack("<HHH", 0, 1, len(sizes)))
    body = bytearray()
    for size in sizes:
        image = _png(size, _render(art, size))
        offset = 6 + 16 * len(sizes) + len(body)
        entries.extend(struct.pack("<4B2H2I", size % 256, size % 256, 0, 0,
                                   1, 32, len(image), offset))
        body.extend(image)
    icon = stage / "icon.ico"
    icon.write_bytes(entries + body)
    (stage / "icon.rc").write_text(f'101 ICON "{icon.resolve().as_posix()}"\n',
                                   encoding="utf-8-sig", newline="\n")
