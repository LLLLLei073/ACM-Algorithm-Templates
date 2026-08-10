# -*- coding: utf-8 -*-
"""生成 PWA 图标 PNG (纯标准库, 无需 PIL)。绘制圆形底 + Λ 符号。"""
import struct, zlib, math, os

SIZE = 512

def make_png(size, path):
    # 渲染像素: teal 圆角矩形底 + 白色 Λ
    radius = size * 0.19
    rows = []
    cx = size * 0.5
    # Λ 字符参数 (粗线条)
    def draw():
        px = [[0, 0, 0, 255]] * size  # RGBA rows placeholder
        img = []
        for y in range(size):
            row = []
            for x in range(size):
                # 圆角矩形
                dx = min(x, size - 1 - x)
                dy = min(y, size - 1 - y)
                corner_dist = 0
                if dx < radius and dy < radius:
                    corner_dist = math.hypot(radius - dx, radius - dy)
                inside = (dx >= radius or dy >= radius) or corner_dist <= radius
                if inside:
                    # teal
                    r, g, b, a = 13, 148, 136, 255
                else:
                    r, g, b, a = 0, 0, 0, 0
                # Λ shape: two thick diagonal strokes
                # 左侧斜线: 从 (0.22,0.72) 到 (0.5,0.22); 右侧: (0.5,0.22) 到 (0.78,0.72)
                nx = x / size
                ny = y / size
                if a == 255:
                    # 到两条线段的距离
                    def seg_dist(x0, y0, x1, y1, px, py):
                        x0, y0, x1, y1 = x0*size, y0*size, x1*size, y1*size
                        vx, vy = x1 - x0, y1 - y0
                        wx, wy = px - x0, py - y0
                        t = max(0, min(1, (wx*vx + wy*vy) / (vx*vx + vy*vy + 1e-9)))
                        dxp, dyp = px - (x0 + t*vx), py - (y0 + t*vy)
                        return math.hypot(dxp, dyp)
                    d1 = seg_dist(0.26, 0.70, 0.50, 0.24, x, y)
                    d2 = seg_dist(0.50, 0.24, 0.74, 0.70, x, y)
                    stroke = size * 0.055
                    if d1 <= stroke or d2 <= stroke:
                        r, g, b = 255, 255, 255
                row.append((r, g, b, a))
            img.append(row)
        return img

    img = draw()
    # 编码 PNG
    raw = b''
    for row in img:
        raw += b'\x00' + b''.join(bytes(p) for p in row)
    def chunk(typ, data):
        c = struct.pack('>I', len(data)) + typ + data
        c += struct.pack('>I', zlib.crc32(typ + data) & 0xffffffff)
        return c
    ihdr = struct.pack('>IIBBBBB', size, size, 8, 6, 0, 0, 0)
    png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', ihdr) + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b'')
    with open(path, 'wb') as f:
        f.write(png)
    print("✓", path, os.path.getsize(path), "bytes")

base = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
make_png(512, os.path.join(base, 'web-viewer', 'icon-512.png'))
make_png(192, os.path.join(base, 'web-viewer', 'icon-192.png'))
