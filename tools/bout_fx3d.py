"""Particles for the pseudo-3D battle animations (src/game/anim3d.c): shapes
meant to be spun, tumbled and laid flat on the ground by OBJ affine
matrices. Drawn with the helpers of tools/gen_battle_gfx.py and appended
after tools/bout_fx.py's particles.

    fx(g)     -> [(NAME, Canvas16), ...]   becomes FX_NAME
    fx_big(g) -> [(NAME, Canvas32), ...]   becomes FXB_NAME

Same value ramp as every particle: 1 darkest/outline, 2 dark, 3 mid (the
move's main colour), 4 light, 5 highlight, 6 white-hot, 7/8/9 secondary
dark/mid/light. Light comes from the top-left. Shapes that get rotated are
drawn centred on (8, 8) / (16, 16) so they spin in place.
"""

import math


def _ring_mask(cx, cy, r0, r1, w=16, h=16):
    return {(x, y) for y in range(h) for x in range(w)
            if r0 <= math.hypot(x + 0.5 - cx, y + 0.5 - cy) <= r1}


def fx_shadow(g):
    """A soft round shadow (drawn flat and semi-transparent under things in
    the air): a solid core with a dithered rim."""
    cv = g.Canvas(16, 16)
    for y in range(16):
        for x in range(16):
            d = math.hypot(x + 0.5 - 8.0, y + 0.5 - 8.0)
            if d <= 5.2 or (d <= 7.2 and (x + y) & 1 == 0):
                cv.set(x, y, 1)
    return cv


def fx_ember(g):
    """A small hot ember: white core, bright body, a dithered glow."""
    cv = g.Canvas(16, 16)
    for y in range(16):
        for x in range(16):
            d = math.hypot(x + 0.5 - 8.0, y + 0.5 - 8.0)
            if d <= 1.5:
                cv.set(x, y, 6)
            elif d <= 2.7:
                cv.set(x, y, 5)
            elif d <= 3.7:
                cv.set(x, y, 4)
            elif d <= 5.0 and (x + y) & 1 == 0:
                cv.set(x, y, 3)
            elif d <= 6.2 and (x & 1) == 0 and (y & 1) == 0:
                cv.set(x, y, 8)
    return cv


def fx_petal(g):
    """A petal, pointing up-right, with a pale vein: tumbles well."""
    cv = g.Canvas(16, 16)
    ang = -math.pi / 4

    def inside(px, py):
        u, v = g.rot_uv(px, py, 8.0, 8.0, ang)
        # teardrop along u: round at -u, pointed at +u
        t = (u + 6.0) / 12.0
        if not 0.0 <= t <= 1.0:
            return False
        half = 3.6 * math.sin(math.pi * min(1.0, t * 1.15)) ** 0.8 * (1.0 - 0.35 * t)
        return abs(v) <= half
    m = g.fn_mask(inside)
    for (x, y) in m:
        u, v = g.rot_uv(x + 0.5, y + 0.5, 8.0, 8.0, ang)
        b = -v * 0.25 - u * 0.05
        cv.set(x, y, 5 if b > 0.55 else 4 if b > -0.1 else 3 if b > -0.6 else 2)
    for i in range(-4, 5):
        u = i * 1.0
        x = int(8.0 + u * math.cos(ang) + 0.2)
        y = int(8.0 + u * math.sin(ang) + 0.2)
        if (x, y) in m:
            cv.set(x, y, 9 if i < 2 else 6)
    g.fx_outline(cv, 1)
    return cv


def fx_crescent(g):
    """A crescent blade of light, opening to the right: spun, it is a slash
    that turns as it sweeps."""
    cv = g.Canvas(16, 16)
    for y in range(16):
        for x in range(16):
            px, py = x + 0.5, y + 0.5
            outer = math.hypot(px - 7.0, py - 8.0) <= 6.8
            inner = math.hypot(px - 9.6, py - 8.0) <= 6.0
            if outer and not inner:
                e = math.hypot(px - 9.6, py - 8.0) - 6.0      # depth from the inner edge
                tip = abs(py - 8.0) / 6.8
                cv.set(x, y, 6 if e < 0.9 and tip < 0.7 else 5 if e < 1.8 else 4 if tip < 0.8 else 3)
    g.fx_outline(cv, 2)
    return cv


def fx_swirl(g):
    """One sweeping arm of a vortex: a dynamic curling spiral ribbon with
    glinting outer spray."""
    cv = g.Canvas(16, 16)
    pts = []
    for i in range(33):
        t = i / 32.0
        a = -0.4 + t * 4.5
        r = 1.4 + t * 5.9
        pts.append((8.0 + r * math.cos(a), 8.0 + r * math.sin(a)))
    g.stroke(cv, pts, lambda s: 0.9 + 2.8 * g.sinp(min(1.0, 0.1 + s * 1.15)), [(0.38, 6), (0.72, 5), (1.0, 4)])
    for (x, y) in [(12, 3), (3, 5), (13, 11), (4, 13)]:
        if cv.get(x, y) is None:
            cv.set(x, y, 9)
    g.fx_outline(cv, 3, skip=(9,))
    return cv


def fx_splash(g):
    """A crown of spray thrown up where something lands."""
    cv = g.Canvas(16, 16)
    # the basin
    for y in range(11, 15):
        for x in range(2, 14):
            if ((x + 0.5 - 8.0) / 6.0) ** 2 + ((y + 0.5 - 12.5) / 2.0) ** 2 <= 1.0:
                cv.set(x, y, 4 if y == 11 else 3 if y < 14 else 2)
    # jets and drops
    for (x0, lean, h) in [(3, -1, 5), (6, -0.4, 8), (9, 0.4, 8), (12, 1, 5)]:
        for k in range(h):
            x = int(round(x0 + lean * k * 0.5))
            y = 11 - k
            cv.set(x, y, 5 if k < h - 2 else 6)
    for (x, y) in [(2, 3), (7, 1), (13, 2), (10, 0), (4, 6)]:
        cv.set(x, y, 9)
    g.fx_outline(cv, 1)
    return cv


def fx_glow(g):
    """A soft round glow (16px): white core, dithered falloff; light cores,
    flares at the tips of beams and charges."""
    cv = g.Canvas(16, 16)
    for y in range(16):
        for x in range(16):
            d = math.hypot(x + 0.5 - 8.0, y + 0.5 - 8.0)
            dither = (x + y) & 1 == 0
            if d <= 2.4:
                cv.set(x, y, 6)
            elif d <= 3.6:
                cv.set(x, y, 5 if d > 3.1 and dither else 6)
            elif d <= 5.0:
                cv.set(x, y, 5 if d <= 4.4 or dither else 4)
            elif d <= 6.4:
                cv.set(x, y, 4 if d <= 5.8 or dither else 3)
            elif d <= 7.6 and dither:
                cv.set(x, y, 3)
    return cv


def fx_hex(g):
    """A bevelled hexagonal plate: the tiles of a shield dome."""
    cv = g.Canvas(16, 16)
    pts = [(8.0 + 6.9 * math.cos(math.pi / 3 * k + math.pi / 6),
            8.0 + 6.9 * math.sin(math.pi / 3 * k + math.pi / 6)) for k in range(6)]
    m = g.poly_mask(pts, 16, 16)
    dist = g.inner_dist(m)
    for (x, y), d in dist.items():
        px, py = x + 0.5 - 8.0, y + 0.5 - 8.0
        if d <= 1:
            cv.set(x, y, 5 if px + py < -1 else 2 if px + py > 2 else 4)
        elif d == 2:
            cv.set(x, y, 4 if px + py < 0 else 3)
        else:
            cv.set(x, y, 8 if px - py > 2 else 9 if px + py < -3 else 3)
    for (x, y) in [(5, 6), (6, 5), (6, 6)]:
        cv.set(x, y, 6)
    g.fx_outline(cv, 1)
    return cv


def fx_chunk(g):
    """An angular chip of debris (stone, ice, metal): faceted, reads at any
    angle while it tumbles."""
    cv = g.Canvas(16, 16)
    pts = [(3.2, 6.0), (7.4, 2.6), (12.8, 4.4), (13.0, 9.6), (9.2, 13.2), (4.0, 11.4)]
    m = g.poly_mask(pts, 16, 16)
    for (x, y) in m:
        px, py = x + 0.5, y + 0.5
        if px + py < 12.5:
            v = 5 if px + py < 10.0 else 4
        elif px - py > 3.5:
            v = 3
        elif py > 9.5:
            v = 2
        else:
            v = 3 if px > 8.5 else 4
        cv.set(x, y, v)
    for (x, y) in [(7, 4), (8, 4), (6, 5)]:
        cv.set(x, y, 6)
    for (x, y) in [(9, 8), (10, 9), (10, 10)]:
        cv.set(x, y, 8)
    g.fx_outline(cv, 1)
    return cv


def fx_prism(g):
    """A glass prism (triangle) with coloured facets: it splits light."""
    cv = g.Canvas(16, 16)
    pts = [(8.0, 1.2), (14.6, 13.6), (1.4, 13.6)]
    m = g.poly_mask(pts, 16, 16)
    dist = g.inner_dist(m)
    for (x, y), d in dist.items():
        px = x + 0.5
        if d <= 1:
            cv.set(x, y, 6 if px < 8 else 5)
        else:
            cv.set(x, y, 9 if px < 6.5 else 4 if px < 9.5 else 8)
    for (x, y) in [(7, 5), (7, 6), (6, 8)]:
        cv.set(x, y, 6)
    g.fx_outline(cv, 2)
    return cv


def fx_crystal(g):
    """A sharp faceted crystal/icicle gem spire with inner refraction."""
    cv = g.Canvas(16, 16)
    pts = [(8.0, 0.8), (12.8, 5.4), (11.6, 12.6), (8.0, 15.0), (4.4, 12.6), (3.2, 5.4)]
    m = g.poly_mask(pts, 16, 16)
    for (x, y) in m:
        px, py = x + 0.5, y + 0.5
        if abs(px - 8.0) < 0.7 and py < 12.5:
            cv.set(x, y, 6)
        elif px < 8.0:
            cv.set(x, y, 5 if py < 7.5 else 4 if px < 6.0 else 9)
        else:
            cv.set(x, y, 4 if py < 6.0 else 8 if py < 10.5 else 3 if py < 13.0 else 2)
    for (x, y) in [(6, 4), (7, 3), (7, 5), (8, 2)]:
        cv.set(x, y, 6)
    g.fx_outline(cv, 1)
    return cv


def fx_chain(g):
    """Interlocking forged/spectral chain links on the diagonal."""
    cv = g.Canvas(16, 16)
    ang = -math.pi / 4.0
    # two outer links + one central connecting bar
    for (cx, cy, rx, ry, inner_r) in [(4.6, 11.4, 3.8, 2.5, 1.3), (11.4, 4.6, 3.8, 2.5, 1.3)]:
        for y in range(16):
            for x in range(16):
                u, v = g.rot_uv(x + 0.5, y + 0.5, cx, cy, ang)
                do = (u / rx) ** 2 + (v / ry) ** 2
                di = (u / (rx - inner_r)) ** 2 + (v / (ry - inner_r)) ** 2
                if do <= 1.0 and di >= 1.0:
                    cv.set(x, y, 5 if v < -0.5 else 4 if u < 0.8 else 3 if v < 1.2 else 2)
    # bridging center link
    pts = [(5.4, 10.6), (10.6, 5.4)]
    g.stroke(cv, pts, lambda s: 2.8, [(0.38, 6), (0.72, 9), (1.0, 8)])
    for (x, y) in [(3, 10), (10, 3)]:
        cv.set(x, y, 6)
    g.fx_outline(cv, 1)
    return cv


def fx_shield(g):
    """A beveled heraldic ward buckler with a glowing core crest."""
    cv = g.Canvas(16, 16)
    pts = [(8.0, 1.2), (13.8, 3.2), (13.2, 9.2), (8.0, 14.8), (2.8, 9.2), (2.2, 3.2)]
    m = g.poly_mask(pts, 16, 16)
    dist = g.inner_dist(m)
    for (x, y), d in dist.items():
        px, py = x + 0.5, y + 0.5
        if d <= 1:
            cv.set(x, y, 5 if px + py < 14 else 3 if px + py < 21 else 2)
        elif abs(px - 8.0) < 1.1 and 4.0 <= py <= 11.5:
            cv.set(x, y, 6 if py < 8 else 9)
        elif abs(py - 7.0) < 1.0 and 4.8 <= px <= 11.2:
            cv.set(x, y, 9 if px < 8 else 8)
        else:
            cv.set(x, y, 4 if px < 8 else 3)
    for (x, y) in [(4, 4), (5, 3), (7, 6)]:
        cv.set(x, y, 6)
    g.fx_outline(cv, 1)
    return cv


def fx_sigil(g):
    """A crisp glowing 16x16 arcane star-ring glyph."""
    cv = g.Canvas(16, 16)
    cx = cy = 7.5
    for y in range(16):
        for x in range(16):
            px, py = x + 0.5 - cx, y + 0.5 - cy
            d = math.hypot(px, py)
            if 5.5 <= d <= 6.8:
                a = math.atan2(py, px)
                node = abs(math.sin(a * 2)) < 0.22
                cv.set(x, y, 6 if node else 4)
            elif d <= 2.1:
                cv.set(x, y, 6 if d <= 1.2 else 9)
    # inscribed 4-point star
    pts = g.star_poly(cx, cy, [5.6 if i % 2 == 0 else 2.2 for i in range(8)], rot=-math.pi / 2)
    for i in range(8):
        a, b = pts[i], pts[(i + 1) % 8]
        for s in range(12):
            x = int(a[0] + (b[0] - a[0]) * s / 11.0)
            y = int(a[1] + (b[1] - a[1]) * s / 11.0)
            if cv.get(x, y) is None:
                cv.set(x, y, 8 if i % 2 else 5)
    g.fx_outline(cv, 2)
    return cv


def fx_thorn(g):
    """A wicked curved thorny spike/barb with razor edge."""
    cv = g.Canvas(16, 16)
    pts = g.bezier((2.2, 13.8), (6.0, 5.2), (14.4, 2.0), n=28)
    g.stroke(cv, pts, lambda s: 4.8 * (1.0 - s) ** 0.72 + 0.7, [(0.3, 6), (0.65, 5), (1.0, 3)])
    # small secondary barb jutting from the lower curve
    g.stroke(cv, [(5.0, 10.0), (10.6, 12.2)], lambda s: 2.3 * (1.0 - s) + 0.5, [(0.5, 9), (1.0, 8)], only_empty=True)
    for (x, y) in [(12, 3), (13, 2)]:
        cv.set(x, y, 6)
    g.fx_outline(cv, 1)
    return cv


def fx_tendril(g):
    """A curling shadow/abyssal tendril whip with eerie trailing wisps."""
    cv = g.Canvas(16, 16)
    pts = g.bezier((1.5, 13.5), (4.0, 3.0), (12.5, 10.5), n=32, p3=(14.2, 2.2))
    g.stroke(cv, pts, lambda s: 3.6 * (1.0 - 0.65 * s) + 0.5, [(0.32, 9), (0.68, 4), (1.0, 2)])
    for (x, y) in [(3, 7), (10, 11), (13, 5), (7, 4)]:
        if cv.get(x, y) is None:
            cv.set(x, y, 8)
    g.fx_outline(cv, 1, skip=(8,))
    return cv


def fx_halo(g):
    """A radiant solar/sonic corona ring with spiky rays."""
    cv = g.Canvas(16, 16)
    cx = cy = 7.5
    for y in range(16):
        for x in range(16):
            px, py = x + 0.5 - cx, y + 0.5 - cy
            d = math.hypot(px, py)
            a = math.atan2(py, px)
            spike = max(0.0, math.cos(a * 8)) ** 3
            if 3.2 <= d <= 5.0:
                cv.set(x, y, 6 if abs(d - 4.1) < 0.55 else 5)
            elif 5.0 < d <= 5.2 + 2.5 * spike:
                cv.set(x, y, 9 if d < 6.4 else 4)
    g.fx_outline(cv, 3)
    return cv


def fx(g):
    return [
        ("SHADOW", fx_shadow(g)), ("EMBER", fx_ember(g)), ("PETAL", fx_petal(g)),
        ("CRESCENT", fx_crescent(g)), ("SWIRL", fx_swirl(g)), ("SPLASH", fx_splash(g)),
        ("GLOW", fx_glow(g)), ("HEX", fx_hex(g)), ("CHUNK", fx_chunk(g)), ("PRISM", fx_prism(g)),
        ("CRYSTAL", fx_crystal(g)), ("CHAIN", fx_chain(g)), ("SHIELD", fx_shield(g)),
        ("SIGIL", fx_sigil(g)), ("THORN", fx_thorn(g)), ("TENDRIL", fx_tendril(g)), ("HALO", fx_halo(g)),
    ]


# ---- big 32x32 particles ------------------------------------------------------

def fxb_wave(g):
    """A shockwave: a bright leading ring with a dithered wake inside it.
    Laid flat on the ground it races outward."""
    cv = g.Canvas(32, 32)
    for y in range(32):
        for x in range(32):
            d = math.hypot(x + 0.5 - 16.0, y + 0.5 - 16.0)
            dither = (x + y) & 1 == 0
            if 13.2 <= d <= 15.4:
                cv.set(x, y, 6 if 13.8 <= d <= 14.8 else 5)
            elif 11.6 <= d < 13.2:
                cv.set(x, y, 4)
            elif 9.4 <= d < 11.6 and dither:
                cv.set(x, y, 3)
            elif 7.0 <= d < 9.4 and (x & 1) == 0 and (y & 1) == 0:
                cv.set(x, y, 2)
    return cv


def fxb_vortex(g):
    """A three-armed whirlpool seen from above; spun and squashed it lies
    on the ground and turns."""
    cv = g.Canvas(32, 32)
    for arm in range(3):
        pts = []
        for i in range(33):
            t = i / 32.0
            a = arm * 2 * math.pi / 3 + t * 4.2
            r = 2.0 + t * 13.4
            pts.append((16.0 + r * math.cos(a), 16.0 + r * math.sin(a)))
        g.stroke(cv, pts, lambda s: 1.0 + 3.6 * g.sinp(min(1.0, 0.15 + s)), [(0.35, 6), (0.7, 5), (1.0, 4)],
                 only_empty=True)
    for y in range(32):
        for x in range(32):
            d = math.hypot(x + 0.5 - 16.0, y + 0.5 - 16.0)
            if d <= 2.4:
                cv.set(x, y, 2)
            elif cv.get(x, y) is None and d <= 14.5 and (x + y) % 4 == 0:
                cv.set(x, y, 8)
    g.fx_outline(cv, 3, skip=(8,))
    return cv


def fxb_flare(g):
    """A dramatic eight-pointed Golden-Sun-style lens flare starburst."""
    cv = g.Canvas(32, 32)

    def ray(u, v, length, width):
        au = abs(u)
        return au <= length and abs(v) <= width * (1.0 - au / length) ** 1.1

    r2 = math.sqrt(0.5)
    for y in range(32):
        for x in range(32):
            px, py = x + 0.5 - 16.0, y + 0.5 - 16.0
            d = math.hypot(px, py)
            du, dv = (px + py) * r2, (px - py) * r2
            main = ray(px, py, 15.8, 3.8) or ray(py, px, 15.8, 3.8)
            diag = ray(du, dv, 13.0, 2.8) or ray(dv, du, 13.0, 2.8)
            if d <= 3.8:
                cv.set(x, y, 6)
            elif main:
                cv.set(x, y, 6 if d < 8.0 else 5 if d < 12.0 else 4)
            elif diag:
                cv.set(x, y, 6 if d < 5.5 else 9 if d < 9.5 else 8)
            elif d <= 6.8:
                cv.set(x, y, 5 if d < 5.2 else 4 if (x + y) & 1 == 0 else 3)
            elif 8.5 <= d <= 10.2 and (x + y) % 2 == 0:
                cv.set(x, y, 9 if d < 9.4 else 4)
    return cv


def fx_big(g):
    return [("WAVE", fxb_wave(g)), ("VORTEX", fxb_vortex(g)), ("FLARE", fxb_flare(g))]


# ---- dynamic 32x32 spectacle setpieces (uploaded on demand to OBJ 128..255) ----

def fxdb_sigil(g):
    """Intricate 32x32 celestial/arcane mandala circle."""
    cv = g.Canvas(32, 32)
    cx = cy = 16.0
    for y in range(32):
        for x in range(32):
            px, py = x + 0.5 - cx, y + 0.5 - cy
            d = math.hypot(px, py)
            a = math.atan2(py, px)
            k = (a + math.pi) / (2 * math.pi) * 8.0
            node = abs(k - round(k)) < 0.1
            if 13.8 <= d <= 15.3:
                cv.set(x, y, 6 if node else 5 if d > 14.5 else 4)
            elif 10.0 <= d <= 11.2:
                cv.set(x, y, 9 if int(k * 2) % 2 == 0 else 4)
            elif 11.2 < d < 13.8 and abs(k - math.floor(k) - 0.5) < 0.12:
                cv.set(x, y, 6 if 11.8 <= d <= 13.2 else 5)
            elif d <= 2.4:
                cv.set(x, y, 6 if d <= 1.3 else 9)
    # twin rotated squares (8-point star)
    for rot in (0.0, math.pi / 4.0):
        pts = [(cx + 9.8 * math.cos(rot + q * math.pi / 2), cy + 9.8 * math.sin(rot + q * math.pi / 2))
               for q in range(4)]
        for q in range(4):
            a, b = pts[q], pts[(q + 1) % 4]
            for s in range(28):
                x = int(round(a[0] + (b[0] - a[0]) * s / 27.0 - 0.5))
                y = int(round(a[1] + (b[1] - a[1]) * s / 27.0 - 0.5))
                if cv.get(x, y) is None:
                    cv.set(x, y, 8 if rot else 5)
    g.fx_outline(cv, 2)
    return cv


def fxdb_pillar(g):
    """Colossal 32x32 vertical raging energy/fire/water/light column (tiles Y)."""
    cv = g.Canvas(32, 32)
    for y in range(32):
        wob = 1.6 * math.sin(2 * math.pi * y / 32.0)
        wob2 = 1.4 * math.cos(4 * math.pi * y / 32.0)
        for x in range(32):
            dx = abs(x + 0.5 - 16.0 - wob * 0.45)
            if dx <= 3.6 + 0.5 * wob2:
                cv.set(x, y, 6)
            elif dx <= 6.8 + 0.6 * wob:
                cv.set(x, y, 5 if (x + y) % 3 else 6)
            elif dx <= 10.2 + wob2:
                cv.set(x, y, 9 if (x + y * 2) % 5 == 0 else 4)
            elif dx <= 13.0 + wob:
                cv.set(x, y, 3 if (x + y) % 2 == 0 else 8 if (x * 3 + y) % 7 == 0 else 2)
            elif dx <= 15.0 and (x + y) % 3 == 0:
                cv.set(x, y, 2)
    # rising luminous core strands
    for k in range(2):
        for y in range(32):
            sx = int(round(16.0 + (7.5 if k == 0 else -7.5) * math.sin(2 * math.pi * y / 32.0 + k * 1.5)))
            cv.set(sx, y, 6 if k == 0 else 9)
    return cv


def fxdb_claw(g):
    """Ferocious 32x32 sweeping triple-claw rend arc."""
    cv = g.Canvas(32, 32)
    for idx, (off, bow, w) in enumerate([(-7.2, -3.5, 4.0), (0.0, -4.5, 5.2), (7.2, -3.5, 4.0)]):
        a = (26.5 + off * 0.65, 3.0 + off * 0.65)
        b = (3.5 + off * 0.65, 26.5 + off * 0.65)
        pts = g.slash_pts(a, b, bow)
        g.stroke(cv, pts, lambda s, w=w: w * g.sinp(s) ** 0.72 + 0.4,
                 [(0.35, 6), (0.68, 5 if idx == 1 else 9), (1.0, 4 if idx == 1 else 8)])
    for (x, y) in [(24, 9), (9, 24), (19, 14), (14, 19), (27, 6), (6, 27)]:
        if cv.get(x, y) is None:
            cv.set(x, y, 9)
    g.fx_outline(cv, 1, skip=(9,))
    return cv


def fxdb_boulder(g):
    """Colossal 32x32 jagged magma/meteor/granite boulder with glowing cracks."""
    cv = g.Canvas(32, 32)
    pts = [(3.0, 16.0), (5.0, 8.0), (11.5, 3.0), (20.5, 3.5), (27.5, 8.5),
           (29.5, 17.0), (26.0, 25.5), (18.0, 29.0), (9.0, 27.5), (4.0, 22.5)]
    m = g.poly_mask(pts, 32, 32)
    facets = [(10.0, 9.0, 0.16), (20.0, 8.0, -0.05), (15.5, 16.0, 0.10),
              (8.5, 21.0, -0.14), (23.0, 19.0, -0.06), (17.0, 25.0, -0.18)]
    for (x, y) in m:
        k = min(range(len(facets)), key=lambda i: (facets[i][0] - x - 0.5) ** 2 + (facets[i][1] - y - 0.5) ** 2)
        nx = max(-1.0, min(1.0, (x + 0.5 - 16.0) / 14.0))
        ny = max(-1.0, min(1.0, (y + 0.5 - 16.0) / 14.0))
        b = g.sphere_b(nx * 0.9, ny * 0.9) + facets[k][2]
        cv.set(x, y, [2, 3, 4, 5][g.quant(b, (0.0, 0.42, 0.82))])
    # glowing magma/energy fissures
    for crack in [[(12, 6), (14, 12), (18, 15), (24, 14)], [(18, 15), (16, 22), (20, 26)], [(8, 17), (14, 12)]]:
        for i in range(len(crack) - 1):
            for (cx, cy) in g.line_pts(*crack[i], *crack[i + 1]):
                if (cx, cy) in m:
                    cv.set(cx, cy, 9)
                    if (cx + 1, cy) in m:
                        cv.set(cx + 1, cy, 8)
    for (x, y) in [(10, 7), (11, 7), (11, 8), (15, 13)]:
        cv.set(x, y, 6)
    g.fx_outline(cv, 1)
    return cv


def fxdb_crest(g):
    """Dramatic 32x32 Hokusai-style curling tsunami wave wall with frothy foam claws."""
    cv = g.Canvas(32, 32)
    # rising sweeping wave body curving up and forward to the right
    outer = g.bezier((1.5, 29.0), (4.5, 6.0), (22.5, 3.0), n=40, p3=(28.0, 14.5))
    inner = g.bezier((12.0, 28.0), (13.0, 14.0), (23.0, 12.0), n=40, p3=(24.5, 18.0))
    pts = outer + list(reversed(inner)) + [(1.5, 29.0)]
    m = g.poly_mask(pts, 32, 32)
    # base surge along bottom
    for y in range(23, 31):
        for x in range(1, 31):
            if y >= 25.0 - 2.0 * math.sin(x * 0.25):
                m.add((x, y))
    for (x, y) in m:
        d_out, s_out = g.poly_dist(x + 0.5, y + 0.5, outer)
        if d_out <= 2.4:
            cv.set(x, y, 6 if d_out < 1.3 or s_out > 0.72 else 5)
        elif d_out <= 5.0:
            cv.set(x, y, 5 if (x + y) % 3 else 6 if s_out > 0.65 else 4)
        elif y >= 27:
            cv.set(x, y, 2 if y >= 29 else 3)
        else:
            cv.set(x, y, 4 if (x + y * 2) % 6 == 0 else 3 if x < 22 else 2)
    # foam claws reaching off the curling tip + spray drops
    for (ax, ay, bx, by) in [(24.5, 8.5, 30.2, 10.5), (26.5, 12.0, 30.8, 15.5), (26.0, 15.0, 29.2, 19.2),
                             (19.0, 5.2, 24.5, 3.2)]:
        g.stroke(cv, [(ax, ay), (bx, by)], lambda s: 2.2 * (1 - 0.6 * s), [(0.55, 6), (1.0, 5)])
    for (fx, fy, c) in [(14, 3, 6), (27, 5, 9), (30, 8, 9), (29, 21, 9), (21, 20, 9), (6, 25, 5), (16, 26, 5), (24, 27, 4)]:
        cv.set(fx, fy, c)
    g.fx_outline(cv, 1, skip=(9,))
    return cv


def fxdb_crown(g):
    """Blazing 32x32 solar corona / supernova halo with 12 sweeping rays."""
    cv = g.Canvas(32, 32)
    cx = cy = 16.0
    for y in range(32):
        for x in range(32):
            px, py = x + 0.5 - cx, y + 0.5 - cy
            d = math.hypot(px, py)
            a = math.atan2(py, px)
            # swirling corona tongues
            r_spike = 8.4 + 6.8 * (max(0.0, math.cos(a * 6 - d * 0.12)) ** 2.2)
            r_mid = 7.4 + 4.8 * (max(0.0, -math.cos(a * 6 + d * 0.08)) ** 2.0)
            if 5.2 <= d <= 7.8:
                cv.set(x, y, 6 if 5.9 <= d <= 7.1 else 5)
            elif d < 5.2:
                cv.set(x, y, 9 if d > 3.6 and (x + y) % 2 == 0 else 6 if d < 2.2 else 4)
            elif d <= r_spike and d <= 15.6:
                cv.set(x, y, 6 if d < 9.5 else 5 if d < 12.2 else 4)
            elif d <= r_mid and d <= 14.5:
                cv.set(x, y, 9 if d < 10.5 else 8)
    g.fx_outline(cv, 3)
    return cv


def fxdb_shield(g):
    """Gleaming 32x32 hexagonal energy aegis dome barrier."""
    cv = g.Canvas(32, 32)
    cx = cy = 16.0
    for y in range(32):
        for x in range(32):
            px, py = x + 0.5 - cx, y + 0.5 - cy
            d = math.hypot(px, py)
            if d > 15.2:
                continue
            if d >= 13.0:
                cv.set(x, y, 6 if px + py < -4 else 5 if px + py < 6 else 4)
            else:
                # crisp hex-grid cells inside the dome
                hx = (px + 16.0) / 5.5
                hy = (py + 16.0) / 4.8
                grid = abs((hx + (0.5 if int(hy) % 2 else 0)) % 1.0 - 0.5) > 0.39 or abs(hy % 1.0 - 0.5) > 0.40
                if grid:
                    cv.set(x, y, 9 if px + py < -2 else 4)
                elif px + py < -7.5 and d < 12.0:
                    cv.set(x, y, 6 if d > 9.0 else 5)
                elif (x + y) % 2 == 0:
                    cv.set(x, y, 3 if px + py > 4 else 8)
    g.fx_outline(cv, 2)
    return cv


def fxdb_skull(g):
    """Haunting 32x32 spectral phantom skull with blazing eye sockets & aura."""
    cv = g.Canvas(32, 32)
    cranium = g.ellipse_mask(16.0, 12.5, 11.2, 10.2)
    cheek = g.poly_mask([(6.5, 16.0), (25.5, 16.0), (22.5, 25.0), (9.5, 25.0)], 32, 32)
    jaw = g.rect_mask(10, 23, 21, 28, r=2)
    m = cranium | cheek | jaw
    for (x, y) in m:
        nx = max(-1.0, min(1.0, (x + 0.5 - 16.0) / 11.5))
        ny = max(-1.0, min(1.0, (y + 0.5 - 14.0) / 13.0))
        b = g.sphere_b(nx, ny)
        cv.set(x, y, [2, 3, 4, 5][g.quant(b, (-0.15, 0.3, 0.72))])
    # hollow dark eye sockets with blazing secondary core pupils
    for ex in (11.2, 20.8):
        for (x, y) in g.ellipse_mask(ex, 15.2, 3.2, 3.6):
            cv.set(x, y, 1)
        for (x, y) in g.ellipse_mask(ex, 15.5, 1.4, 1.8):
            cv.set(x, y, 9)
        cv.set(int(ex), 15, 6)
    # nasal cavity
    for (x, y) in g.poly_mask([(16.0, 18.5), (14.2, 21.8), (17.8, 21.8)], 32, 32):
        cv.set(x, y, 1)
    # teeth slits
    for tx in (11, 14, 17, 20):
        for ty in range(25, 29):
            cv.set(tx, ty, 1)
    for (x, y) in [(9, 6), (10, 5), (11, 5), (12, 4), (8, 8)]:
        cv.set(x, y, 6)
    g.fx_outline(cv, 1)
    return cv


def fxdb_spike(g):
    """Jagged 32x32 erupting crystal/ice/stone/magma stalagmite spire."""
    cv = g.Canvas(32, 32)
    # central massive spire + two flanking jagged shards
    spires = [
        ([(16.0, 1.2), (22.5, 16.0), (24.5, 30.5), (7.5, 30.5), (9.5, 16.0)], 16.0),
        ([(5.5, 11.0), (10.5, 21.0), (11.0, 30.5), (2.0, 30.5), (3.5, 20.0)], 6.0),
        ([(26.5, 11.0), (28.5, 20.0), (30.0, 30.5), (21.0, 30.5), (21.5, 21.0)], 26.0),
    ]
    for idx, (pts, axis) in enumerate(spires):
        m = g.poly_mask(pts, 32, 32)
        for (x, y) in m:
            px = x + 0.5
            if abs(px - axis) < 0.9:
                cv.set(x, y, 6 if y < 18 else 9)
            elif px < axis:
                cv.set(x, y, 5 if y < 16 else 4)
            else:
                cv.set(x, y, 8 if idx == 0 and 10 < y < 22 and px < axis + 3.5 else 3 if px < axis + 5.0 else 2)
    for (x, y) in [(15, 4), (15, 6), (15, 8), (5, 14), (25, 14)]:
        cv.set(x, y, 6)
    g.fx_outline(cv, 1)
    return cv


def fxdb_sword(g):
    """Sweeping 32x32 gleaming crescent blade / energy cleaver slash."""
    cv = g.Canvas(32, 32)
    # wide blazing crescent arc opening to the left/bottom
    for y in range(32):
        for x in range(32):
            px, py = x + 0.5, y + 0.5
            do = math.hypot(px - 14.0, py - 16.0)
            di = math.hypot(px - 19.5, py - 16.0)
            if do <= 14.2 and di >= 12.2:
                edge = di - 12.2
                tip = abs(py - 16.0) / 14.2
                if edge < 1.8 and tip < 0.78:
                    cv.set(x, y, 6)
                elif edge < 3.6:
                    cv.set(x, y, 5)
                elif edge < 5.6:
                    cv.set(x, y, 9 if tip > 0.45 else 4)
                else:
                    cv.set(x, y, 3 if (x + y) % 2 == 0 else 8)
    for (x, y) in [(6, 8), (4, 15), (6, 23), (12, 4), (12, 27)]:
        if cv.get(x, y) is None:
            cv.set(x, y, 9)
    g.fx_outline(cv, 2, skip=(9,))
    return cv


def fxdb_tornado(g):
    """Swirling 32x32 gale/cyclone funnel segment with layered wind ribbons."""
    cv = g.Canvas(32, 32)
    for band in range(4):
        yc = 5.0 + band * 7.2
        rx = 13.5 - band * 1.4
        ry = 3.2
        pts = [(16.0 + rx * math.cos(t), yc + ry * math.sin(t)) for t in [i * math.pi / 16 for i in range(-12, 13)]]
        g.stroke(cv, pts, lambda s: 2.8 * g.sinp(s) + 0.8,
                 [(0.35, 6), (0.7, 5 if band % 2 == 0 else 9), (1.0, 4 if band % 2 == 0 else 8)])
    for (x, y) in [(3, 4), (28, 7), (5, 16), (26, 20), (8, 28), (22, 29)]:
        if cv.get(x, y) is None:
            cv.set(x, y, 9)
    g.fx_outline(cv, 3, skip=(9,))
    return cv


def fxdb_jaw(g):
    """Massive 32x32 monstrous upper jaw with curved interlocking fangs
    (draw VFLIP for lower jaw)."""
    cv = g.Canvas(32, 32)
    # arched gum/snout ridge at top
    for y in range(14):
        for x in range(2, 30):
            arch = 4.0 + 5.5 * ((x + 0.5 - 16.0) / 14.0) ** 2
            if arch <= y + 0.5 <= arch + 4.8:
                t = (y + 0.5 - arch) / 4.8
                cv.set(x, y, 9 if t < 0.35 else 8 if t < 0.72 else 7)
    # six menacing curved fangs (big outer canines + sharp inner teeth)
    fangs = [
        (3.5, 9.0, 26.5, 0.8), (8.8, 12.6, 17.5, 0.3), (12.4, 15.8, 15.5, 0.0),
        (16.2, 19.6, 15.5, 0.0), (19.4, 23.2, 17.5, -0.3), (23.0, 28.5, 26.5, -0.8),
    ]
    for (x0, x1, ty, lean) in fangs:
        e0 = 7.5 + 5.5 * ((x0 - 16.0) / 14.0) ** 2
        e1 = 7.5 + 5.5 * ((x1 - 16.0) / 14.0) ** 2
        mid = (x0 + x1) * 0.5 + lean
        m = g.poly_mask([(x0, e0), (x1, e1), (mid, ty)], 32, 32)
        for (x, y) in m:
            rel = (x + 0.5 - x0) / max(0.5, x1 - x0)
            cv.set(x, y, 6 if rel < 0.45 else 5 if rel < 0.75 else 3)
    g.fx_outline(cv, 1)
    return cv


def fx_dyn_big(g):
    return [
        ("SIGIL", fxdb_sigil(g)), ("PILLAR", fxdb_pillar(g)), ("CLAW", fxdb_claw(g)),
        ("BOULDER", fxdb_boulder(g)), ("CREST", fxdb_crest(g)), ("CROWN", fxdb_crown(g)),
        ("SHIELD", fxdb_shield(g)), ("SKULL", fxdb_skull(g)), ("SPIKE", fxdb_spike(g)),
        ("SWORD", fxdb_sword(g)), ("TORNADO", fxdb_tornado(g)), ("JAW", fxdb_jaw(g)),
    ]
