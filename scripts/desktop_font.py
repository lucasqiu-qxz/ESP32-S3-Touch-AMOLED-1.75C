"""Rasterize just the desktop's used glyphs with the local Windows UI font."""
import ctypes as C
from ctypes import wintypes as W
import re
import sys
import zlib
import struct
import itertools


def render(chars, zoom=1):
    gdi = C.WinDLL("gdi32")
    for name in ("CreateCompatibleDC", "CreateCompatibleBitmap", "SelectObject", "CreateFontW"):
        getattr(gdi, name).restype = W.HANDLE
    dc = W.HDC(gdi.CreateCompatibleDC(None))
    # Use a 32-bit DIB, independent of the monitor's color depth.
    w, h = 32*zoom, 36*zoom
    header = (C.c_int32 * 10)(40, w, -h, (32 << 16) | 1)
    pixels = C.c_void_p()
    gdi.CreateDIBSection.restype = W.HANDLE
    bm = W.HANDLE(gdi.CreateDIBSection(dc, header, 0, C.byref(pixels), None, 0))
    font = W.HANDLE(gdi.CreateFontW(-27*zoom, 0, 0, 0, 500, 0, 0, 0, 1, 0, 0, 4, 0, "Microsoft YaHei UI"))
    if not dc or not bm or not font:
        raise RuntimeError("GDI font initialization failed")
    oldbmp = W.HANDLE(gdi.SelectObject(dc, bm))
    oldfont = W.HANDLE(gdi.SelectObject(dc, font))
    gdi.SetTextColor(dc, 0xffffff)
    gdi.SetBkColor(dc, 0)
    rows = []
    try:
        for char in sorted(chars):
            size = W.SIZE()
            gdi.GetTextExtentPoint32W(dc, char, 1, C.byref(size))
            gdi.PatBlt(dc, 0, 0, w, h, 0x42)
            gdi.TextOutW(dc, 0, (h-size.cy)//2, char, 1)
            gdi.GdiFlush()
            gray = C.string_at(pixels, w*h*4)[::4]
            if not any(gray) and char != " ":
                raise ValueError("Missing glyph %r" % char)
            if zoom>1:
                # Encode actual-size gauge digits in runs of 4-bit coverage.
                data = bytearray()
                for y in range(h):
                    for k, seq in itertools.groupby(gray[y*w:y*w+size.cx],lambda c:c>>4):
                        data.extend((len(list(seq)),k))
                rows.append((size.cx,data))
                continue
            packed = [(a & 240) | (b >> 4) for a, b in zip(gray[::2], gray[1::2])]
            rows.append(struct.pack("<HB", ord(char), min(32, size.cx)) + bytes(packed) + b"\0")
    finally:
        gdi.SelectObject(dc, oldfont)
        gdi.SelectObject(dc, oldbmp)
        gdi.DeleteObject(font)
        gdi.DeleteObject(bm)
        gdi.DeleteDC(dc)
    return rows


def generate(root, out):
    rows = []
    if sys.platform == "win32":
        source = "\n".join(p.read_text(encoding="utf8") for folder in ["src/desktop","lib"]
                           for p in (root / folder).rglob("*") if p.suffix in {".cpp", ".hpp"})
        chars = set(re.findall(r"[\u3400-\u9fff]", source)) | set(" 0123456789%+-./:<>ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz")
        rows = render(chars)
    payload = zlib.compress(b"".join(rows), 9)
    lines = ["#pragma once", "#define DESKTOP_GLYPHS %d" % len(rows),
             "struct Glyph { uint16_t code; uint8_t width; uint8_t data[576]; };",
             "static_assert(sizeof(Glyph)==580);","static constexpr uint8_t packedGlyphs[] = {"]
    lines += [",".join(map(str,payload[pos:pos+64])) + "," for pos in range(0,len(payload),64)]
    lines.append("};")
    if rows:
        digits=render("0123456789",5)
        for i,(_,buf) in enumerate(digits):
            lines.append("static constexpr uint8_t digit%d[]={%s};" % (i,",".join(map(str,buf))))
        lines.append("static constexpr uint8_t digitWidth[]={%s};" % ",".join(str(w) for w,_ in digits))
        lines.append("static constexpr const uint8_t *digits[]={%s};" % ",".join("digit%d"%i for i in range(10)))
    data = "\n".join(lines).encode("ascii")
    if not out.exists() or out.read_bytes() != data:
        out.write_bytes(data)
