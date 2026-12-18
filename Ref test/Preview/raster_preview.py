# -*- coding: utf-8 -*-
"""
Растеризация результата генератора в PNG (без внешних зависимостей).
Запуск: python3 Preview/raster_preview.py [имя_файла.png]
"""
import math
import os
import struct
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import build_preview as bp   # noqa: E402  (запускает генерацию, даёт RECORD и mod)

RECORD = bp.RECORD
mod = bp.mod
R = mod.DEFAULTS["radius"]

SS = 2
W = int(os.environ.get("PREVIEW_SIZE", "1500"))
SIZE = W * SS
SCALE = (SIZE * 0.47) / R
CX = CY = SIZE / 2.0

# опциональный кроп: PREVIEW_CROP="x_m,y_m,span_m" (в метрах от центра)
_crop = os.environ.get("PREVIEW_CROP")
if _crop:
    _cx, _cy, _span = [float(v) for v in _crop.split(",")]
    SCALE = (SIZE * 0.94) / (_span * 100.0)
    CX = SIZE / 2.0 - _cx * 100.0 * SCALE
    CY = SIZE / 2.0 + _cy * 100.0 * SCALE

COLORS = mod.COLORS
BY = {d["name"]: d for d in mod.DISTRICTS}


def color_of(key):
    if key.startswith("b_"):
        d = BY.get(key[2:])
        return d["color"] if d else (0.6, 0.5, 0.4)
    if key.startswith("r_"):
        d = BY.get(key[2:])
        return d["roof"] if d else (0.4, 0.2, 0.15)
    return COLORS.get(key, (0.5, 0.5, 0.5))


class Canvas(object):
    def __init__(self, w, h, bg):
        self.w, self.h = w, h
        self.buf = bytearray(bytes(bg) * (w * h))

    def poly(self, pts, col):
        n = len(pts)
        if n < 3:
            return
        ys = [p[1] for p in pts]
        y0 = max(0, int(math.floor(min(ys))))
        y1 = min(self.h - 1, int(math.ceil(max(ys))))
        c = bytes(col)
        for y in range(y0, y1 + 1):
            yc = y + 0.5
            cross = []
            for i in range(n):
                ax, ay = pts[i]
                bx, by = pts[(i + 1) % n]
                if (ay <= yc < by) or (by <= yc < ay):
                    cross.append(ax + (bx - ax) * (yc - ay) / (by - ay))
            if len(cross) < 2:
                continue
            cross.sort()
            row = y * self.w * 3
            for i in range(0, len(cross) - 1, 2):
                xa = max(0, int(math.ceil(cross[i] - 0.5)))
                xb = min(self.w - 1, int(math.floor(cross[i + 1] - 0.5)))
                if xb >= xa:
                    self.buf[row + xa * 3: row + (xb + 1) * 3] = c * (xb - xa + 1)

    def disc(self, cx, cy, r, col, seg=14):
        if r < 0.35:
            return
        pts = []
        for i in range(seg):
            a = 2 * math.pi * i / seg
            pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
        self.poly(pts, col)

    def rect(self, cx, cy, w, h, yaw_deg, col):
        a = math.radians(yaw_deg)
        ca, sa = math.cos(a), math.sin(a)
        hw, hh = w * 0.5, h * 0.5
        pts = []
        for dx, dy in ((-hw, -hh), (hw, -hh), (hw, hh), (-hw, hh)):
            pts.append((cx + dx * ca - dy * sa, cy + dx * sa + dy * ca))
        self.poly(pts, col)

    def down(self, k=2):
        w2, h2 = self.w // k, self.h // k
        out = bytearray(w2 * h2 * 3)
        src = self.buf
        for y in range(h2):
            base = y * w2 * 3
            for x in range(w2):
                r = g = b = 0
                for dy in range(k):
                    o = ((y * k + dy) * self.w + x * k) * 3
                    for dx in range(k):
                        r += src[o]
                        g += src[o + 1]
                        b += src[o + 2]
                        o += 3
                n = k * k
                out[base] = r // n
                out[base + 1] = g // n
                out[base + 2] = b // n
                base += 3
        return out, w2, h2


def write_png(path, w, h, rgb):
    raw = bytearray()
    stride = w * 3
    for y in range(h):
        raw.append(0)
        raw += rgb[y * stride:(y + 1) * stride]

    def chunk(typ, data):
        return (struct.pack(">I", len(data)) + typ + data +
                struct.pack(">I", zlib.crc32(typ + data) & 0xffffffff))

    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(bytes(raw), 6))
    png += chunk(b"IEND", b"")
    open(path, "wb").write(png)


def c8(c, k=1.0):
    return (max(0, min(255, int(c[0] * 255 * k))),
            max(0, min(255, int(c[1] * 255 * k))),
            max(0, min(255, int(c[2] * 255 * k))))


cv = Canvas(SIZE, SIZE, c8((0.043, 0.055, 0.070)))
fails = 0
for (mesh, ckey, x, y, z, sx, sy, sz, yaw) in RECORD:
    try:
        col = color_of(ckey)
        px, py = CX + x * SCALE, CY - y * SCALE
        if mesh == "plane":
            cv.rect(px, py, sx * 100 * SCALE, sy * 100 * SCALE, -yaw, c8(col))
        elif mesh == "cube":
            k = 1.0 + min(0.60, (sz * 100.0) / 12000.0) * 0.30
            cv.rect(px, py, sx * 100 * SCALE, sy * 100 * SCALE, -yaw, c8(col, k))
        else:
            k = 1.0 + min(0.45, (sz * 100.0) / 30000.0) * 0.25
            cv.disc(px, py, sx * 100 * SCALE * 0.5, c8(col, k),
                    seg=8 if sx * 100 * SCALE < 6 else 32)
    except Exception:
        fails += 1

rgb, w2, h2 = cv.down(SS)
out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "generated_city.png")
write_png(out, w2, h2, rgb)
print("PNG:", out, w2, "x", h2, "shapes:", len(RECORD), "fails:", fails)
