"""Decode 4-bit indexed textures and pack rectangles in first-use order."""
import struct


def rgb555(value):
    return bytes(((value & 31) * 255 // 31, ((value >> 5) & 31) * 255 // 31,
                  ((value >> 10) & 31) * 255 // 31, 255 if value else 0))


class Atlas:
    def __init__(self, pages, cluts):
        self.pages, self.cluts = pages, cluts
        self.tiles = []
        self.cache = {}
        self.x = self.y = self.height = 0

    def put(self, tile, clut, uv):
        if not 0 <= tile < len(self.pages) // 32768 or not 0 <= clut < len(self.cluts) // 32:
            raise ValueError('Invalid PS1 texture page/palette')
        xs, ys = zip(*uv)
        x0, y0, x1, y1 = min(xs), min(ys), max(xs), max(ys)
        key = (tile, clut, x0, y0, x1, y1)
        if key not in self.cache:
            width, height = x1 - x0 + 1, y1 - y0 + 1
            if self.x + width > 256:
                self.x = 0
                self.y += self.height
                self.height = 0
            if not self.tiles or self.y + height > 256:
                self.tiles.append(bytearray(256 * 256 * 4))
                self.x = self.y = self.height = 0
            dest = self.tiles[-1]
            palette = [rgb555(v) for v in struct.unpack_from('<16H', self.cluts, clut * 32)]
            for y in range(height):
                for x in range(width):
                    sx, sy = x + x0, y + y0
                    packed = self.pages[tile * 32768 + (sy * 256 + sx) // 2]
                    index = (packed >> (4 * (sx & 1))) & 15
                    pos = ((self.y + y) * 256 + self.x + x) * 4
                    dest[pos:pos + 4] = palette[index]
            self.cache[key] = (len(self.tiles) - 1, self.x - x0, self.y - y0)
            self.x += width
            self.height = max(self.height, height)
        page, dx, dy = self.cache[key]
        return page, [(x + dx, y + dy) for x, y in uv]
