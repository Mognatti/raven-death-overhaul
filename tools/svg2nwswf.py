"""Builds a Needs Widget AIO glyph SWF from SVGs.

Each SVG holds a fill="#fff" path in a 0 0 512 512 viewBox. The SWF has shapes only, on a 64 x 64
canvas: an off-white glyph with a soft dark edge. Each part is drawn over the previous one, so a
part's dark edge separates it from what is behind it.

Usage: python3 tools/svg2nwswf.py out.swf part.svg[:scale:dx:dy][:f] ...
scale, dx and dy place the part in the 512 x 512 source space before the whole is fitted to the
canvas; a trailing f mirrors the part left to right.

Raven's Toll icon:
  python3 tools/svg2nwswf.py data/Interface/NeedsWidget/icons/raven_toll.swf art/raven_skull.svg:1:0:0:f
"""
import math
import re
import struct
import sys


class SvgPath:
    """Turns SVG path data (M, L, H, V, C, S, Z, absolute and relative) into closed polylines."""

    NUMBER = r"[-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?"
    TOKEN = re.compile(r"[MmLlHhVvCcSsZz]|" + NUMBER)
    CURVE_STEPS = 10

    def __init__(self, data):
        self.tokens = self.TOKEN.findall(data)
        self.i = 0
        self.contours = []
        self.current = None
        self.pos = self.start = (0.0, 0.0)
        self.prev_c2 = None

    def number(self):
        """The next number token."""
        value = float(self.tokens[self.i])
        self.i += 1
        return value

    def point(self, origin):
        """The next coordinate pair, relative to origin."""
        return (origin[0] + self.number(), origin[1] + self.number())

    def cubic(self, p0, c1, c2, p3):
        """Appends a cubic Bezier as CURVE_STEPS straight segments."""
        n = self.CURVE_STEPS
        for k in range(1, n + 1):
            t = k / n
            m = 1 - t
            self.current.append(tuple(m**3*p0[a] + 3*m*m*t*c1[a] + 3*m*t*t*c2[a] + t**3*p3[a] for a in (0, 1)))

    def close_contour(self):
        """Keeps the contour being drawn, if any."""
        if self.current:
            self.contours.append(self.current)
        self.current = None

    def parse(self):
        """All contours of the path."""
        cmd = None
        while self.i < len(self.tokens):
            if re.match(r"[A-Za-z]", self.tokens[self.i]):
                cmd = self.tokens[self.i]
                self.i += 1
            rel = cmd.islower()
            c = cmd.upper()
            origin = self.pos if rel else (0.0, 0.0)
            if c == 'Z':
                self.close_contour()
                self.pos = self.start
                self.prev_c2 = None
            elif c == 'M':
                self.close_contour()
                self.pos = self.start = self.point(origin)
                self.current = [self.pos]
                cmd = 'l' if rel else 'L'
                self.prev_c2 = None
            elif c in 'LHV':
                if c == 'L':
                    p = self.point(origin)
                elif c == 'H':
                    p = ((self.pos[0] if rel else 0) + self.number(), self.pos[1])
                else:
                    p = (self.pos[0], (self.pos[1] if rel else 0) + self.number())
                self.current.append(p)
                self.pos = p
                self.prev_c2 = None
            elif c in 'CS':
                if c == 'C':
                    c1 = self.point(origin)
                else:
                    c1 = (2*self.pos[0] - self.prev_c2[0], 2*self.pos[1] - self.prev_c2[1]) if self.prev_c2 else self.pos
                c2 = self.point(origin)
                p = self.point(origin)
                self.cubic(self.pos, c1, c2, p)
                self.prev_c2 = c2
                self.pos = p
            else:
                raise ValueError(cmd)
        self.close_contour()
        return self.contours


class Polygon:
    """Helpers on closed polylines."""

    @staticmethod
    def area(c):
        """Signed area (shoelace)."""
        return sum(c[k][0]*c[(k+1) % len(c)][1] - c[(k+1) % len(c)][0]*c[k][1] for k in range(len(c))) / 2

    @staticmethod
    def contains(pt, c):
        """Even-odd point in polygon."""
        x, y = pt
        result = False
        for k in range(len(c)):
            (x1, y1), (x2, y2) = c[k], c[(k+1) % len(c)]
            if (y1 > y) != (y2 > y) and x < (x2-x1)*(y-y1)/(y2-y1) + x1:
                result = not result
        return result

    @classmethod
    def orient(cls, contours):
        """Outer contours one way and holes the other, by nesting depth, as SWF fill style 1 needs."""
        fixed = []
        for c in contours:
            depth = sum(cls.contains(c[0], o) for o in contours if o is not c)
            if (cls.area(c) > 0) != (depth % 2 == 0):
                c = c[::-1]
            fixed.append(c)
        return fixed


class Bits:
    """Big-endian bit writer for SWF records."""

    def __init__(self):
        self.value = 0
        self.count = 0
        self.data = bytearray()

    def put(self, value, n):
        """Writes the low n bits of value."""
        for k in range(n - 1, -1, -1):
            self.value = (self.value << 1) | ((value >> k) & 1)
            self.count += 1
            if self.count == 8:
                self.data.append(self.value)
                self.value = 0
                self.count = 0

    def signed(self, value, n):
        """Writes value as an n-bit two's complement number."""
        self.put(value & ((1 << n) - 1), n)

    def flush(self):
        """Pads to a byte and returns everything written."""
        if self.count:
            self.data.append(self.value << (8 - self.count))
            self.value = 0
            self.count = 0
        return bytes(self.data)

    @staticmethod
    def needed(*values):
        """Bits a signed field needs to hold all values."""
        return max(max(abs(v).bit_length() + 1 for v in values), 2)


class Swf:
    """SWF 8 tags for a file of solid-filled shapes."""

    TWIPS = 20

    @staticmethod
    def rect(x0, x1, y0, y1):
        """A RECT record."""
        n = Bits.needed(x0, x1, y0, y1)
        b = Bits()
        b.put(n, 5)
        for v in (x0, x1, y0, y1):
            b.signed(v, n)
        return b.flush()

    @staticmethod
    def tag(code, data):
        """A tag with a short or long header."""
        if len(data) >= 63:
            return struct.pack("<H", (code << 6) | 0x3F) + struct.pack("<I", len(data)) + data
        return struct.pack("<H", (code << 6) | len(data)) + data

    @classmethod
    def define_shape(cls, shape_id, rgba, loops):
        """DefineShape3: one solid fill, no line styles, every loop drawn with straight edges."""
        pts = [p for loop in loops for p in loop]
        xs = [p[0] for p in pts]
        ys = [p[1] for p in pts]
        body = struct.pack("<H", shape_id) + cls.rect(min(xs), max(xs), min(ys), max(ys))
        body += bytes([1, 0x00]) + bytes(rgba) + bytes([0])
        b = Bits()
        b.put(1, 4)
        b.put(0, 4)
        first = True
        for loop in loops:
            x, y = loop[0]
            n = Bits.needed(x, y)
            b.put(0, 1)
            move_to, fill_style_1 = 0x01, 0x04
            b.put(move_to | (fill_style_1 if first else 0), 5)
            b.put(n, 5)
            b.signed(x, n)
            b.signed(y, n)
            if first:
                b.put(1, 1)
                first = False
            cx, cy = x, y
            for px, py in loop[1:] + [loop[0]]:
                dx, dy = px - cx, py - cy
                if dx == 0 and dy == 0:
                    continue
                n = Bits.needed(dx, dy)
                b.put(1, 1)
                b.put(1, 1)
                b.put(n - 2, 4)
                b.put(1, 1)
                b.signed(dx, n)
                b.signed(dy, n)
                cx, cy = px, py
        b.put(0, 6)
        return cls.tag(32, body + b.flush())

    @classmethod
    def place(cls, depth):
        """PlaceObject2 of character depth at the same depth."""
        return cls.tag(26, bytes([0x02]) + struct.pack("<HH", depth, depth))

    @classmethod
    def file(cls, canvas, tags):
        """The whole file: canvas size, 30 fps, one frame."""
        body = cls.rect(0, canvas*cls.TWIPS, 0, canvas*cls.TWIPS) + struct.pack("<HH", 30 << 8, 1)
        body += cls.tag(69, struct.pack("<I", 0)) + tags + cls.tag(1, b"") + cls.tag(0, b"")
        return b"FWS" + bytes([8]) + struct.pack("<I", 8 + len(body)) + body


class GlyphBuilder:
    """Fits the SVG parts to the canvas and layers each one as a dark halo under an off-white fill."""

    CANVAS = 64
    FIT = 54
    GLYPH = (236, 233, 226, 255)
    HALO = (0, 0, 0, 28)
    HALO_OFFSET = 1.1

    @staticmethod
    def read_part(spec):
        """Contours of one part spec: path.svg[:scale:dx:dy][:f]."""
        path, *rest = spec.split(':')
        flip = bool(rest) and rest[-1] == 'f'
        if flip:
            rest = rest[:-1]
        scale, dx, dy = (float(v) for v in rest) if rest else (1.0, 0.0, 0.0)
        paths = re.findall(r'<path([^>]*)/>', open(path, encoding="utf-8").read())
        d = [re.search(r'\bd="([^"]+)"', p).group(1) for p in paths if 'fill="#fff"' in p][0]
        return [[((512 - x if flip else x) * scale + dx, y * scale + dy) for x, y in c]
                for c in SvgPath(d).parse() if len(c) > 2]

    def __init__(self, specs):
        parts = [self.read_part(spec) for spec in specs]
        pts = [p for cs in parts for c in cs for p in c]
        xs = [p[0] for p in pts]
        ys = [p[1] for p in pts]
        s = self.FIT / max(max(xs) - min(xs), max(ys) - min(ys))
        cx = (max(xs) + min(xs)) / 2
        cy = (max(ys) + min(ys)) / 2
        half = self.CANVAS / 2
        self.parts = [Polygon.orient([[((x-cx)*s + half, (y-cy)*s + half) for x, y in c] for c in cs]) for cs in parts]

    @staticmethod
    def twips(loops, dx=0.0, dy=0.0):
        """Loops in whole twips, shifted by dx, dy pixels."""
        return [[(round((x+dx)*Swf.TWIPS), round((y+dy)*Swf.TWIPS)) for x, y in loop] for loop in loops]

    def layers(self):
        """(color, offset, loops) for every shape, bottom first."""
        halo = [(self.HALO, (math.cos(a)*self.HALO_OFFSET, math.sin(a)*self.HALO_OFFSET))
                for a in [k*math.pi/4 for k in range(8)]]
        out = []
        for loops in self.parts:
            out += [(rgba, off, loops) for rgba, off in halo] + [(self.GLYPH, (0, 0), loops)]
        return out

    def write(self, dst):
        """Writes the SWF to dst."""
        layers = self.layers()
        shapes = b""
        places = b""
        for k, (rgba, (dx, dy), loops) in enumerate(layers):
            shapes += Swf.define_shape(k + 1, rgba, self.twips(loops, dx, dy))
            places += Swf.place(k + 1)
        data = Swf.file(self.CANVAS, shapes + places)
        open(dst, "wb").write(data)
        print(dst, len(data), "bytes,", len(layers), "layers")


if __name__ == '__main__':
    GlyphBuilder(sys.argv[2:]).write(sys.argv[1])
