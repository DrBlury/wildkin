"""FARM (Willow Acre homestead) drawn from tiles2 `farm`."""

import math

from core import Img
from pixelart import hash2
import paint as P
import terrain as T
import flora as F
import props as PR
import townprops as TP
import farmart as FA
import extras as X
import sets.farm as FM

from .load import kit, over
from . import common as CM

SET = 'farm'

# Crop order matches ts_farm.py / src/game/farm.c
CROPS = ['GLOWBERRY', 'EMBERBERRY', 'TIDEBERRY', 'RADISH', 'CARROT', 'POTATO',
         'PUMPKIN', 'CHILI', 'TOMATO', 'CORN', 'SUNFLOWER', 'MOTEBLOOM',
         'STRAWBERRY', 'MELON', 'EGGPLANT', 'SNOWPEA']
TREES = ['YOUNG', 'FRUIT', 'APPLE', 'PEACH']


# ---------------------------------------------------------------------------
# soil & mounds (all in Bank 1 so blends & dynamic soil_quads fit cleanly)
# ---------------------------------------------------------------------------

def soil_img(seed=0):
    """Untilled field soil in Bank 1 roles (d2, d3, so1..so3, g2, g3)."""
    img = P.speckle_ground({'dk': 'so1', 'mid': 'so2', 'base': 'so3', 'lt': 'd2', 'hi': 'd3'},
                           seed=91 + seed, dots=7, pebbles=1)
    # tiny grass sprig
    sx, sy = (12, 5) if not seed else (2, 7)
    for dx, dy, r in ((0, 0, 'g2'), (1, -1, 'g3'), (-1, -1, 'g3'), (0, 1, 'g1')):
        if 0 <= sx + dx < 16 and 0 <= sy + dy < 16:
            img.p[sy + dy][sx + dx] = r
    return img


def tilled_img(k, wet=False, fert=False):
    img = k.cells('soil_wet' if wet else 'soil').copy()
    if fert:
        for x, y in ((2, 2), (6, 1), (10, 3), (13, 1), (4, 10), (8, 9), (12, 11), (15, 10), (1, 13), (9, 12)):
            img.p[y][x] = k.role('g5')
        for x, y in ((7, 2), (3, 11), (14, 3), (11, 10)):
            img.p[y][x] = k.role('g1')
    return img


def mound_img(k, grass):
    """Round soil mound over grass in Bank 1 roles."""
    img = grass.copy()
    cx, cy, rx, ry = 8.0, 9.0, 6.6, 5.4
    for y in range(16):
        for x in range(16):
            nx, ny = (x + 0.5 - cx) / rx, (y + 0.5 - cy) / ry
            d = nx * nx + ny * ny
            if d > 1.0:
                if d < 1.35 and ny > 0.2:
                    img.p[y][x] = k.role('g1')
                continue
            b = -(nx * 0.5 + ny * 0.8) + 0.2
            r = 'd3' if b > 0.55 else 'd2' if b > 0.05 else 'so3' if b > -0.45 else 'so2'
            if d > 0.78 and ny > 0.1:
                r = 'so1'
            img.p[y][x] = k.role(r)
    for x, y in ((6, 7), (10, 10), (8, 12)):
        img.p[y][x] = k.role('so1')
    return img


# ---------------------------------------------------------------------------
# fences (from tiles2/farm fence block)
# ---------------------------------------------------------------------------

def fence_pieces(k):
    fb = k.img('fence')
    fh_mid = fb.crop(32, 0, 16, 16)
    f_post = fb.crop(0, 0, 16, 16)
    f_end = fb.crop(48, 0, 16, 16)
    fv = fb.crop(16, 16, 16, 16)
    # FENCE_H: post + continuous rails across the full 16px width
    fh = fh_mid.copy()
    for y in range(3, 15):
        for x in range(5, 11):
            c = f_post.p[y][x]
            if c is not None:
                fh.p[y][x] = c
    # vertical top stub for SW/SE/V joins
    stub = Img(16, 16)
    for y in range(0, 5):
        for x in range(5, 11):
            stub.p[y][x] = fv.p[y][x]
    return {
        'FENCE_H': fh,
        'FENCE_V': over(fv, stub),
        'FENCE_END': f_end,
        'FENCE_SW': over(fh, stub),
        'FENCE_SE': over(f_end, stub),
    }


# ---------------------------------------------------------------------------
# dynamic soil autotile tables (farm.c soil_quads)
# ---------------------------------------------------------------------------

SOIL_DRY = 5


def _variant(h, v, d):
    return (0 if d else 1) if (h and v) else (2 if v else (3 if h else 4))


def _soil_combos():
    combos = [(t, SOIL_DRY) for t in range(5)]
    for h in range(3):
        for v in range(3):
            for d in range(3):
                c = (_variant(h > 0, v > 0, d > 0), _variant(h == 2, v == 2, d == 2))
                if c not in combos:
                    combos.append(c)
    return combos


def _soil_quad_pix(gf, c, tvar, wvar, fert, soil, imgs):
    wet = wvar != SOIL_DRY
    tex = imgs[('TILLED_WET' if wet else 'TILLED') + ('_FERT' if fert else '')]
    wet_tex = imgs['TILLED_WET_FERT' if fert else 'TILLED_WET']
    dry_tex = imgs['TILLED_FERT' if fert else 'TILLED']
    qx, qy = (c & 1) * 8, (c >> 1) * 8
    pix = []
    lip_col = dry_tex.p[1][0]  # Bank 1 dark soil lip (so1/so2)
    for y in range(8):
        for x in range(8):
            lx = x if not (c & 1) else 7 - x
            ly = y if not (c >> 1) else 7 - y
            X_, Y_ = qx + x, qy + y
            nt = ((hash2(X_, Y_, 41) & 255) / 255.0 - 0.5) * 1.2
            dt = gf.blend_depth(tvar, lx, ly, 1.6, 0.4, amp=0.35) if tvar else 9.0
            if dt + nt <= 0:
                col = soil.p[Y_][X_]
                if dt + nt > -1.2 and hash2(X_, Y_, 43) % 3:
                    col = lip_col
                pix.append(col)
                continue
            if not wet:
                pix.append(tex.p[Y_][X_])
                continue
            nw = ((hash2(X_, Y_, 47) & 255) / 255.0 - 0.5) * 1.6
            dw = gf.blend_depth(wvar, lx, ly, 1.2, 2.7, amp=0.5) if wvar else 9.0
            pix.append((wet_tex if dw + nw > 0 else dry_tex).p[Y_][X_])
    return pix


def add_soil_quads(gf, ts, out, art):
    imgs = art['_soil_imgs']
    soil = imgs['SOIL']
    combos = _soil_combos()
    q = [[ts.add(_soil_quad_pix(gf, c, t, w, False, soil, imgs), (1,), 'farm.soil[%d][%d,%d]' % (c, t, w))
          for (t, w) in combos] for c in range(4)]
    fert = [[ts.add(_soil_quad_pix(gf, c, 0, w, True, soil, imgs), (1,), 'farm.soil_fert[%d][%d]' % (c, w))
             for w in (SOIL_DRY, 0, 1, 2, 3, 4)] for c in range(4)]
    table = [[combos.index((t, w)) if (t, w) in combos else 0 for w in range(6)] for t in range(5)]
    lines = [
        '/* Tilled / watered soil per 8x8 quadrant (farm.c soil_quads): */',
        '#define FARM_SOIL_COMBOS %d' % len(combos),
        '#define FARM_SOIL_DRY %d' % SOIL_DRY,
        'static const u8 farm_soil_combo[5][6] = {',
    ]
    lines += ['    {' + ', '.join(str(v) for v in row) + '},' for row in table]
    lines += ['};', 'static const u16 farm_soil_q[4][FARM_SOIL_COMBOS] = {']
    lines += ['    {' + ', '.join('0x%04X' % v for v in row) + '},' for row in q]
    lines += ['};', 'static const u16 farm_soil_fert_q[4][6] = {']
    lines += ['    {' + ', '.join('0x%04X' % v for v in row) + '},' for row in fert]
    lines += ['};']
    out.setdefault('c_extra', []).extend(lines)


# ---------------------------------------------------------------------------
# crops & orchard trees (16 crops + stages + 4 orchard trees + sprinkler)
# ---------------------------------------------------------------------------

def _tall_halves(img):
    """16x32 role/color Img -> (bottom 16x16, top 16x16)."""
    return img.crop(0, 16, 16, 16), img.crop(0, 0, 16, 16)


def _crop_tall(k, kind, stage):
    """16x32 tall crop (bottom y=16..31, crown y=0..15) in Bank 3 roles."""
    img = Img(16, 32)
    L = ['cg0', 'cg1', 'cg2', 'cg3']
    out = 'cg0'
    if kind == 'CORN':
        top = 18 if stage == 0 else (12 if stage == 1 else 6)
        img.rect(7, top, 8, 31, L[1])
        img.vline(7, top, 31, L[2])
        for y in range(top + 3, 30, 4):
            img.line(8, y, 13, y - 3, L[2])
            img.line(7, y + 1, 2, y - 2, L[3])
        if stage == 2:
            img.rect(9, 19, 11, 24, 'gd2')
            img.vline(9, 19, 24, 'gd3')
            img.vline(11, 20, 24, 'gd1')
            img.set(9, 18, L[3])
            for x, y in ((6, 5), (8, 4), (10, 5), (7, 5), (9, 5)):
                img.set(x, y, 'gd2')
        return k.paint(img.outline(out))
    if kind == 'SUNFLOWER':
        top = 20 if stage == 0 else (14 if stage == 1 else 10)
        img.vline(8, top + 4, 30, L[1])
        img.vline(7, top + 4, 30, L[2])
        for y in (26, 22, 18):
            if y > top + 4:
                img.line(7, y, 4, y - 2, L[2])
                img.line(9, y - 1, 12, y - 3, L[3])
        if stage >= 1:
            r = 3.6 if stage == 2 else 2.2
            col = 'gd2' if stage == 2 else L[2]
            img.ellipse(8.5, top + 3.0, r + 1.0, r + 1.0, col)
            if stage == 2:
                img.ellipse(8.0, top + 2.5, r, r, 'gd3')
            img.ellipse(8.5, top + 3.0, 1.8 if stage == 2 else 1.2, 1.8 if stage == 2 else 1.2, 'k1')
            img.set(8, top + 2, 'k2')
        return k.paint(img.outline(out))
    if kind == 'TOMATO':
        top = 20 if stage == 0 else (13 if stage == 1 else 9)
        img.vline(8, top, 30, 'k2')
        img.vline(9, top, 30, 'k1')
        cl = [(8, top + 4, 3.5), (5, top + 9, 3), (11, top + 10, 3), (8, 25, 4)] if stage > 0 else [(8, 25, 3)]
        leaves = P.clump_crown(16, 32, cl, L, None, speck=False, gdark=0.3)
        img.paste(leaves, 0, 0)
        if stage == 2:
            for x, y in ((5, 13), (10, 15), (5, 22), (10, 24), (7, 27)):
                img.set(x, y, 'po3')
                img.set(x + 1, y, 'fr')
                img.set(x, y + 1, 'fr')
                img.set(x + 1, y + 1, 'po1')
        return k.paint(img.outline(out))
    if kind == 'MOTEBLOOM':
        top = 22 if stage == 0 else (17 if stage == 1 else 12)
        img.vline(8, top + 4, 30, L[1])
        img.line(8, 26, 4, 24, L[2])
        img.line(8, 25, 12, 23, L[3])
        if stage == 2:
            for a in range(5):
                ang = -math.pi / 2 + a * 2 * math.pi / 5
                img.ellipse(8.0 + 3.0 * math.cos(ang), top + 3.0 + 2.8 * math.sin(ang), 1.8, 1.8, 'pr2')
            img.ellipse(8.0, top + 3.0, 1.4, 1.4, 'gd3')
            img = img.outline(out)
            for sx, sy in ((2, 12), (13, 11), (3, 18), (13, 19)):
                img.set(sx, sy, 'gd3')
            return k.paint(img)
        img.ellipse(8.0, top + 3.0, 1.8, 2.5, 'pr1' if stage == 0 else 'pr2')
        return k.paint(img.outline(out))
    if kind == 'SNOWPEA':
        top = 20 if stage == 0 else (14 if stage == 1 else 10)
        img.vline(11, top, 30, 'k2')
        img.vline(12, top, 30, 'k1')
        for y in range(top + 3, 29, 4):
            img.line(10, y, 5, y - 2, L[2])
            img.line(10, y + 1, 7, y + 2, L[3])
        if stage == 2:
            for x, y in ((4, 14), (6, 20), (13, 16), (13, 23)):
                img.rect(x, y, x + 1, y + 3, L[3])
                img.set(x + 1, y + 3, L[2])
            for x, y in ((3, 12), (7, 17), (13, 13)):
                img.set(x, y, 'gd3')
        return k.paint(img.outline(out))
    raise KeyError(kind)


def _bush_crop(k, kind, stage):
    """Bush crops: GLOWBERRY, EMBERBERRY, TIDEBERRY (Bank 3 or Bank 2)."""
    if kind == 'TIDEBERRY':
        L = ['g0', 'g1', 'g2', 'g3']
        out = 'g0'
        berries = ('w5', 'w3', 'w2')
    else:
        L = ['cg0', 'cg1', 'cg2', 'cg3']
        out = 'cg0'
        berries = ('gd3', 'gd2', 'gd1') if kind == 'GLOWBERRY' else ('po3', 'fr', 'po1')
    img = Img(16, 32)
    r = 3.2 if stage == 0 else (4.2 if stage == 1 else 5.2)
    cl = [(8, 25 - stage, r), (5, 27, r * 0.72), (11, 27, r * 0.72)]
    crown = P.clump_crown(16, 32, cl, L, None, speck=False, gdark=0.35)
    img.paste(crown, 0, 0)
    if stage == 2:
        for bx, by in ((4, 24), (9, 21), (11, 25), (6, 27), (9, 28)):
            img.set(bx, by, berries[0])
            img.set(bx + 1, by, berries[1])
            img.set(bx, by + 1, berries[1])
            img.set(bx + 1, by + 1, berries[2])
        if kind == 'GLOWBERRY':
            img.set(3, 19, 'gd3')
            img.set(13, 20, 'gd3')
    return k.paint(img.outline(out))


def _low_crop(k, kind, stage):
    """16x16 low crops (Bank 3) -> returned in bottom cell, empty top."""
    L = ['cg0', 'cg1', 'cg2', 'cg3']
    out = 'cg0'
    img = Img(16, 16)
    if kind == 'RADISH':
        # turnip/radish with bright red root
        return k.paint(FA.crop('turnip', stage + 1, dict(FM.CROP, root={'turnip': ['po1', 'fr', 'po3']})))
    if kind == 'POTATO':
        cl = [(8, 9, 3.2 + stage * 0.7), (5, 11, 2.4 + stage * 0.4), (11, 11, 2.4 + stage * 0.4)]
        img = P.clump_crown(16, 16, cl, L, None, speck=False, gdark=0.3)
        if stage == 2:
            for fx, fy in ((6, 6), (10, 7), (8, 9)):
                img.set(fx, fy, 'pr2')
                img.set(fx + 1, fy, 'pr1')
                img.set(fx, fy + 1, 'gd3')
            img.ellipse(12, 13, 2.0, 1.5, 'k2')
            img.set(11, 12, 'po3')
        return k.paint(img.outline(out))
    if kind == 'CHILI':
        top = 8 if stage == 0 else (6 if stage == 1 else 4)
        img.vline(8, top, 14, L[1])
        for y in (11, 9, 7):
            if y >= top + 1:
                img.line(8, y, 4, y - 2, L[2])
                img.line(8, y - 1, 12, y - 3, L[3])
        if stage == 2:
            for px, py in ((4, 9), (11, 8), (6, 11), (10, 11)):
                img.set(px, py, 'fr')
                img.set(px, py + 1, 'fr')
                img.set(px, py + 2, 'po1')
        return k.paint(img.outline(out))
    if kind == 'STRAWBERRY':
        cl = [(8, 10, 3.4 + stage * 0.6), (5, 12, 2.4), (11, 12, 2.4)]
        img = P.clump_crown(16, 16, cl, L, None, speck=False, gdark=0.3)
        if stage == 1:
            for fx, fy in ((5, 8), (11, 9)):
                img.set(fx, fy, 'gd3')
                img.set(fx + 1, fy, 'gd2')
        elif stage == 2:
            for bx, by in ((4, 11), (11, 12), (7, 12)):
                img.set(bx, by, 'po3')
                img.set(bx + 1, by, 'fr')
                img.set(bx, by + 1, 'fr')
                img.set(bx + 1, by + 1, 'po1')
        return k.paint(img.outline(out))
    if kind == 'MELON':
        cl = [(7, 10, 3.0 + stage * 0.5), (11, 11, 2.8 + stage * 0.4)]
        img = P.clump_crown(16, 16, cl, L, None, speck=False, gdark=0.3)
        if stage == 2:
            img.ellipse(9.0, 10.5, 4.8, 3.8, L[2])
            img.ellipse(8.0, 9.5, 3.2, 2.5, L[3])
            for x in (6, 9, 12):
                img.vline(x, 8, 13, L[1])
            img.set(7, 7, 'gd3')
        elif stage == 1:
            img.ellipse(10, 11, 2.2, 1.8, L[3])
        return k.paint(img.outline(out))
    if kind == 'EGGPLANT':
        top = 8 if stage == 0 else (6 if stage == 1 else 4)
        img.vline(8, top, 14, L[1])
        for y in (11, 8, 6):
            if y >= top:
                img.line(8, y, 4, y - 2, L[2])
                img.line(8, y - 1, 12, y - 3, L[3])
        if stage == 2:
            for cx, cy in ((5, 11), (11, 10), (8, 13)):
                img.ellipse(cx, cy, 1.6, 2.2, 'pr1')
                img.set(cx, cy - 1, 'pr2')
                img.set(cx, cy - 2, L[1])
        return k.paint(img.outline(out))
    raise KeyError(kind)


def _seeded(k):
    img = Img(16, 16)
    for x, y in ((4, 10), (8, 12), (11, 9)):
        img.set(x, y, 'gd3')
        img.set(x + 1, y, 'gd2')
    return k.paint(img.outline('cg0'))


def _sprout(k):
    return k.img('crop_carrot_0')


def _sapling(k):
    img = Img(16, 16)
    img.vline(8, 6, 14, 'k2')
    img.vline(7, 6, 14, 'k1')
    img.line(8, 9, 11, 6, 'k2')
    img.ellipse(8, 5, 2.5, 2.0, 'cg2')
    img.set(7, 4, 'cg3')
    img.ellipse(11, 6, 2.0, 1.5, 'cg2')
    img.ellipse(5, 8, 2.0, 1.5, 'cg3')
    return k.paint(img.outline('cg0'))


def _withered(k):
    img = Img(16, 16)
    img.vline(8, 8, 14, 'k1')
    img.line(8, 9, 12, 11, 'k2')
    img.line(8, 10, 4, 12, 'k2')
    img.rect(11, 10, 13, 12, 'po1')
    img.rect(3, 11, 5, 13, 'gd1')
    return k.paint(img.outline('cg0'))


def _sprinkler(k):
    img = Img(16, 16)
    img.ellipse(8, 9, 4.5, 3.2, 'sl1')
    img.ellipse(7.5, 8.2, 3.2, 2.0, 'sl2')
    img.rect(7, 4, 8, 8, 'sl3')
    img.rect(5, 3, 10, 4, 'sl2')
    for x, y in ((3, 3), (12, 3), (4, 1), (11, 1)):
        img.set(x, y, 'gl2')
    return k.paint(img.outline('k0'))


def _orchard_tree(k, kind):
    """16x32 orchard tree in Bank 6 (t0..t5, k0..k4, fr, frd, fp)."""
    if kind == 'YOUNG':
        return k.img('tree_small')
    fruit = None
    if kind == 'APPLE':
        fruit = ('fr', 'frd', 5)
    elif kind == 'PEACH':
        fruit = ('fp', 'frd', 5)
    return k.paint(F.round_tree('small', FM.LEAF, 't0', FM.BARK, 'k0', seed=11, fruit=fruit))


# ---------------------------------------------------------------------------
# art(ctx)
# ---------------------------------------------------------------------------

def _farm_elev(k, grass):
    import elevation as EL
    rock = ['d0', 'd1', 'd2', 'd3', 'd4']
    face_tex = T.lump_texture(rock, 32, 32, 1, rx=5.5, ry=4.2, sx=8, sy=6.5)
    rim = CM.minus(k.paint(T.cliff_rim(grass, grass, rock, 'd0', face_tex=face_tex, bevel='d4', drip='g1')), grass)
    face9 = k.paint(T.cliff_face(rock, 'd0', grass, tufts=['g4', 'g3'], tex=face_tex))
    face1 = k.paint(T.cliff_face_single(rock, 'd0', grass, face_tex, tufts=['g4', 'g3']))
    st = k.paint(T.stairs('d4', 'd3', 'd1', 'd0', 'd2', 1, 1))
    st = over(Img(16, 16), st)
    stw = st.rot90()
    ste = stw.flip_h()
    ledge = CM.minus(k.paint(T.ledge_block(grass, ['g5', 'g4', 'g3', 'g2', 'd0', 'g1'])), grass)
    deck_map = {'b_out': 'd0', 'wd_lt': 'd4', 'wd_base': 'd3', 'wd_dk': 'd1'}
    dh = Img(48, 32)
    for col, (el, eh) in enumerate(((True, False), (False, False), (False, True))):
        for row, (rl, rh) in enumerate(((True, False), (False, True))):
            cell = k.paint(EL.deck_img(False, rl, rh, el, eh).replace(deck_map))
            dh.paste(cell, col * 16, row * 16)
    dv = Img(32, 48)
    for row, (el, eh) in enumerate(((True, False), (False, False), (False, True))):
        for col, (rl, rh) in enumerate(((True, False), (False, True))):
            cell = k.paint(EL.deck_img(True, rl, rh, el, eh).replace(deck_map))
            dv.paste(cell, col * 16, row * 16)
    return {
        'rim': rim, 'face9': face9, 'face1': face1,
        'stairs': [st, st, stw, ste],
        'deck_h': dh, 'deck_v': dv,
        'mouth': CM.mouth(CM.cell_of(face1, 1, 0), k.role('d0'), k.role('d1')),
        'ledge': ledge, 'shadow': CM.shadow(k.role('g1')),
    }


def art(ctx):
    k = kit(SET)
    grass = k.cells('grass')
    dirt = k.cells('dirt')
    soil = soil_img(0)
    soil2 = soil_img(1)
    soil_painted = k.paint(soil)
    soil2_painted = k.paint(soil2)
    tilled = tilled_img(k, wet=False, fert=False)
    tilled_wet = tilled_img(k, wet=True, fert=False)
    tilled_fert = tilled_img(k, wet=False, fert=True)
    tilled_wet_fert = tilled_img(k, wet=True, fert=True)
    mound = mound_img(k, grass)

    forest = CM.forest_render(k, FM.LEAF, 't0', FM.BARK, 'k0', seed=1)
    fl_red = [k.paint(F.flower_patch(grass, 'fr', 'fr', 'fy', 'g2', frame=f, seed=5, kind='daisy'))
              for f in range(2)]
    fl_yel = [k.paint(F.flower_patch(grass, 'fy', 'd2', 'fw', 'g2', frame=f, seed=9, kind='daisy'))
              for f in range(2)]

    terrain = {
        'GRASS': grass, 'GRASS2': k.cells('grass_b'), 'GRASS3': k.cells('grass_flowers'),
        'GRASS_C': k.cells('grass_c'),
        'FLOWER_RED': ('anim', fl_red, 32),
        'FLOWER_YELLOW': ('anim', fl_yel, 32),
        'DIRT': dirt,
        'SOIL': soil_painted, 'SOIL2': soil2_painted, 'SOIL_RIM': soil_painted,
        'TILLED': tilled, 'TILLED_WET': tilled_wet,
        'TILLED_FERT': tilled_fert, 'TILLED_WET_FERT': tilled_wet_fert,
        'ORCHARD': mound, 'BERRY_MOUND': mound,
        'TREE_TOP': ('mass', 'forest'), 'TREE_BOTTOM': ('mass', 'forest'),
        'SEEDED': ('overlay', _seeded(k), False),
        'SPROUT': ('overlay', _sprout(k), False),
        'SAPLING': ('overlay', _sapling(k), False),
        'WITHERED': ('overlay', _withered(k), False),
        'SPRINKLER': ('overlay', _sprinkler(k), False),
    }
    terrain.update({nm: ('overlay', im, False) for nm, im in fence_pieces(k).items()})

    blank16 = Img(16, 16)
    direct = {'CARROT': 'crop_carrot', 'PUMPKIN': 'crop_pumpkin'}
    tall_set = {'CORN', 'SUNFLOWER', 'TOMATO', 'MOTEBLOOM', 'SNOWPEA'}
    bush_set = {'GLOWBERRY', 'EMBERBERRY', 'TIDEBERRY'}

    for c in CROPS:
        for si, st in enumerate(('_YOUNG', '_GROW', '_RIPE')):
            if c in direct:
                bot, top = k.img('%s_%d' % (direct[c], si + 1)), blank16
            elif c in tall_set:
                bot, top = _tall_halves(_crop_tall(k, c, si))
            elif c in bush_set:
                bot, top = _tall_halves(_bush_crop(k, c, si))
            else:
                bot, top = _low_crop(k, c, si), blank16
            terrain[c + st] = ('overlay', bot, False)
            terrain[c + st + '_TOP'] = ('overlay', top, True)

    for t in TREES:
        im = _orchard_tree(k, t)
        terrain[t + '_TOP'] = ('overlay', im.crop(0, 0, 16, 16), True)
        terrain[t + '_BOTTOM'] = ('overlay', im.crop(0, 16, 16, 16), False)

    # Farm decor
    wood = FM.WOOD
    press_1x2 = Img(16, 32)
    cp_full = k.img('cider_press')
    press_1x2.paste(cp_full.crop(8, 0, 16, 32), 0, 0)
    drier_2x1 = k.img('drying_rack').crop(0, 12, 32, 16)
    bench = k.paint(TP.bench(wood, ['k0', 'k1'], 'k0'))
    sacks = k.paint(TP.sacks(['k2', 'k3', 'k4'], 'k0', 'k1'))
    pebbles = k.paint(PR.pebbles(['s1', 's2', 's3', 's4', 's5'], 's0', 5))
    small_fl = k.paint(X.small_flowers(['fr', 'fp', 'fw'], 't1'))
    wheelbarrow = k.paint(X.wheelbarrow(['k1', 'k2', 'k3'], ['s1', 's2', 's3'], 'k0', load=['k3', 'gd2', 'gd3']))
    log = k.paint(F.log_h(wood, 'k0', 'k4', 'k2'))
    hive = k.img('beehive')
    hive_b = hive.copy()
    hive_b.set(12, 6, None)
    hive_b.set(13, 5, None)
    hive_b.set(11, 5, k.role('fy'))
    hive_b.set(14, 6, k.role('fy'))

    decor = CM.decor_table(k, ctx.decor, {
        'SIGNPOST': 'signpost',
        'ROCK': 'rock',
        'BUSH': 'bush',
        'BENCH': bench,
        'BARREL': 'barrel',
        'CRATE': 'crate',
        'SACKS': sacks,
        'HAY_BALE': 'hay_round',
        'WATER_TROUGH': 'trough',
        'WOODPILE': 'woodpile',
        'STUMP': 'stump',
        'LOG': log,
        'PEBBLES': pebbles,
        'SMALL_FLOWERS': small_fl,
        'CART': CM.at_bottom(k.img('cart'), 2, 2),
        'WHEELBARROW': wheelbarrow,
        'SCARECROW': 'scarecrow',
        'BEEHIVE': ([hive, hive_b], 12),
        'PUMPKINS': 'crop_pumpkin_3',
        'SHIPPING_BIN': 'shipping_bin',
        'PRESERVES_JAR': 'preserves',
        'PRESS': press_1x2,
        'DRIER': drier_2x1,
        'FOR_SALE': 'for_sale',
        'FARM_GATE': 'fence@3,1',
    })

    return {
        'set': SET,
        'terrain': terrain,
        'add_terrain': ['GRASS_C'],
        'ground': ['GRASS_C'],
        'legend': {'.': [('GRASS', 9), ('GRASS2', 3), ('GRASS_C', 3), ('GRASS3', 1)]},
        'water': k.frames('water'), 'water_period': 16,
        'path': k.img('path'),
        'blends': {
            'SOIL': CM.blend_block(k, soil_painted, grass, rim_in='so2', rim_out='g2', seed=3),
            'DIRT': CM.blend_block(k, dirt, grass, rim_in='d2', rim_out='g2', seed=5),
        },
        'stamps': {'FARMHOUSE': k.img('farmhouse')},
        'masses': {'forest': CM.forest_mass(forest)},
        'elev': _farm_elev(k, grass),
        'decor': decor,
        '_soil_imgs': {
            'SOIL': soil_painted, 'TILLED': tilled, 'TILLED_WET': tilled_wet,
            'TILLED_FERT': tilled_fert, 'TILLED_WET_FERT': tilled_wet_fert,
        },
        'extra': add_soil_quads,
    }
