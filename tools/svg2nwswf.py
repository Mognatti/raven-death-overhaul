"""Builds a Needs Widget AIO glyph SWF from game-icons.net SVGs (white path, viewBox 0 0 512 512):
shapes only, 64 x 64 canvas, off-white glyph with a soft dark edge. Each part is drawn over the
previous one, so a part's dark edge separates it from what is behind it.
Usage: python3 tools/svg2nwswf.py out.swf part.svg[:scale:dx:dy][:f] ...
scale, dx and dy place the part in the 512 x 512 source space before the whole is fitted to the canvas; a trailing f mirrors the part left to right.
Raven's Toll icon:
  python3 tools/svg2nwswf.py data/Interface/NeedsWidget/icons/raven_toll.swf art/lorc_raven.svg:0.85:30:0 art/sbed_tombstone.svg:0.9:25:320"""
import re, struct, sys, math

CANVAS, TWIPS, FIT = 64, 20, 54
NUM = r"[-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?"
TOK = re.compile(r"[MmLlHhVvCcSsZz]|" + NUM)

def contours(d):
    toks = TOK.findall(d); i = 0; cmd = None
    out, cur = [], None; pos = start = (0.0, 0.0); prev_c2 = None
    def num():
        nonlocal i; v = float(toks[i]); i += 1; return v
    def cubic(p0, c1, c2, p3, n=10):
        for k in range(1, n + 1):
            t = k / n; m = 1 - t
            cur.append((m**3*p0[0]+3*m*m*t*c1[0]+3*m*t*t*c2[0]+t**3*p3[0], m**3*p0[1]+3*m*m*t*c1[1]+3*m*t*t*c2[1]+t**3*p3[1]))
    while i < len(toks):
        if re.match(r"[A-Za-z]", toks[i]): cmd = toks[i]; i += 1
        rel = cmd.islower(); c = cmd.upper()
        ox, oy = pos if rel else (0.0, 0.0)
        if c == 'Z':
            if cur: out.append(cur)
            cur = None; pos = start; prev_c2 = None; continue
        if c == 'M':
            if cur: out.append(cur)
            pos = (ox + num(), oy + num()); start = pos; cur = [pos]; cmd = 'l' if rel else 'L'; prev_c2 = None; continue
        if c == 'L': p = (ox + num(), oy + num()); cur.append(p); pos = p; prev_c2 = None
        elif c == 'H': p = ((pos[0] if rel else 0) + num(), pos[1]); cur.append(p); pos = p; prev_c2 = None
        elif c == 'V': p = (pos[0], (pos[1] if rel else 0) + num()); cur.append(p); pos = p; prev_c2 = None
        elif c == 'C':
            c1 = (ox + num(), oy + num()); c2 = (ox + num(), oy + num()); p = (ox + num(), oy + num())
            cubic(pos, c1, c2, p); prev_c2 = c2; pos = p
        elif c == 'S':
            c1 = (2*pos[0]-prev_c2[0], 2*pos[1]-prev_c2[1]) if prev_c2 else pos
            c2 = (ox + num(), oy + num()); p = (ox + num(), oy + num())
            cubic(pos, c1, c2, p); prev_c2 = c2; pos = p
        else: raise ValueError(cmd)
    if cur: out.append(cur)
    return out

def area(c): return sum(c[k][0]*c[(k+1)%len(c)][1]-c[(k+1)%len(c)][0]*c[k][1] for k in range(len(c))) / 2
def inside(pt, c):
    x, y = pt; r = False
    for k in range(len(c)):
        (x1, y1), (x2, y2) = c[k], c[(k+1)%len(c)]
        if (y1 > y) != (y2 > y) and x < (x2-x1)*(y-y1)/(y2-y1)+x1: r = not r
    return r

class Bits:
    def __init__(s): s.v = 0; s.n = 0; s.b = bytearray()
    def put(s, val, n):
        for k in range(n - 1, -1, -1):
            s.v = (s.v << 1) | ((val >> k) & 1); s.n += 1
            if s.n == 8: s.b.append(s.v); s.v = 0; s.n = 0
    def sbits(s, val, n): s.put(val & ((1 << n) - 1), n)
    def flush(s):
        if s.n: s.b.append(s.v << (8 - s.n)); s.v = 0; s.n = 0
        return bytes(s.b)
def nbits(*vals): return max(max(abs(v).bit_length() + 1 for v in vals), 2)
def rect(x0, x1, y0, y1):
    n = nbits(x0, x1, y0, y1); b = Bits(); b.put(n, 5)
    for v in (x0, x1, y0, y1): b.sbits(v, n)
    return b.flush()
def tag(code, data):
    return struct.pack("<H", (code << 6) | 0x3F) + struct.pack("<I", len(data)) + data if len(data) >= 63 else struct.pack("<H", (code << 6) | len(data)) + data

def shape(sid, rgba, loops):
    pts = [p for l in loops for p in l]
    xs = [p[0] for p in pts]; ys = [p[1] for p in pts]
    body = struct.pack("<H", sid) + rect(min(xs), max(xs), min(ys), max(ys))
    body += bytes([1, 0x00]) + bytes(rgba) + bytes([0])   # 1 solid fill, 0 line styles
    b = Bits(); b.put(1, 4); b.put(0, 4)
    first = True
    for l in loops:
        x, y = l[0]
        n = nbits(x, y); b.put(0, 1)
        flags = 0x01 | (0x04 if first else 0)   # moveTo, fillStyle1 once
        b.put(flags, 5); b.put(n, 5); b.sbits(x, n); b.sbits(y, n)
        if first: b.put(1, 1); first = False
        cx, cy = x, y
        for (px, py) in l[1:] + [l[0]]:
            dx, dy = px - cx, py - cy
            if dx == 0 and dy == 0: continue
            n = nbits(dx, dy); b.put(1, 1); b.put(1, 1); b.put(n - 2, 4); b.put(1, 1)   # straight, general line
            b.sbits(dx, n); b.sbits(dy, n); cx, cy = px, py
    b.put(0, 6)   # end
    return tag(32, body + b.flush()), (min(xs), max(xs), min(ys), max(ys))

def read_part(spec):
    path, *rest = spec.split(':')
    flip = bool(rest) and rest[-1] == 'f'
    if flip: rest = rest[:-1]
    scale, dx, dy = (float(v) for v in rest) if rest else (1.0, 0.0, 0.0)
    paths = re.findall(r'<path([^>]*)/>', open(path, encoding="utf-8").read())
    d = [re.search(r'\bd="([^"]+)"', p).group(1) for p in paths if 'fill="#fff"' in p][0]
    return [[((512 - x if flip else x) * scale + dx, y * scale + dy) for x, y in c] for c in contours(d) if len(c) > 2]

def orient(cs):
    fixed = []
    for c in cs:
        depth = sum(inside(c[0], o) for o in cs if o is not c)
        if (area(c) > 0) != (depth % 2 == 0): c = c[::-1]
        fixed.append(c)
    return fixed

def main(dst, specs):
    parts = [read_part(spec) for spec in specs]
    pts = [p for cs in parts for c in cs for p in c]
    xs = [p[0] for p in pts]; ys = [p[1] for p in pts]
    s = FIT / max(max(xs)-min(xs), max(ys)-min(ys)); cx = (max(xs)+min(xs))/2; cy = (max(ys)+min(ys))/2
    parts = [orient([[((x-cx)*s+CANVAS/2, (y-cy)*s+CANVAS/2) for x, y in c] for c in cs]) for cs in parts]
    def twips(loops, dx=0.0, dy=0.0): return [[(round((x+dx)*TWIPS), round((y+dy)*TWIPS)) for x, y in l] for l in loops]
    halo = [((0, 0, 0, 28), (math.cos(a)*1.1, math.sin(a)*1.1)) for a in [k*math.pi/4 for k in range(8)]]
    layers = []
    for loops in parts:
        layers += [(rgba, off, loops) for rgba, off in halo] + [((236, 233, 226, 255), (0, 0), loops)]
    tags = b""; place = b""
    for k, (rgba, (dx, dy), loops) in enumerate(layers):
        t, _ = shape(k + 1, rgba, twips(loops, dx, dy)); tags += t
        place += tag(26, bytes([0x02]) + struct.pack("<HH", k + 1, k + 1))
    body = rect(0, CANVAS*TWIPS, 0, CANVAS*TWIPS) + struct.pack("<HH", 30 << 8, 1)
    body += tag(69, struct.pack("<I", 0)) + tags + place + tag(1, b"") + tag(0, b"")
    open(dst, "wb").write(b"FWS" + bytes([8]) + struct.pack("<I", 8 + len(body)) + body)
    print(dst, 8 + len(body), "bytes,", len(layers), "layers")

main(sys.argv[1], sys.argv[2:])
