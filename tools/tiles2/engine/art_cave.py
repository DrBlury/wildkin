"""CAVE (Glimmer Caverns, Copper Mine, Starfall, Rootways) from tiles2 `cave`."""

import math
from core import Img
import paint as P
import terrain as T
import props as PR
import townprops as TP
import caveart as CA
import extras as X
import sets.cave as C

from .load import kit, over, rmxp_quad
from . import common as CM

SET = 'cave'

WOOD = ['k1', 'k2', 'k3', 'k4']
ROCK = ['cr1', 'cr2', 'cr3', 'cr4', 'cr5']


def _rmxp_border_cell(block, n, s, w, e):
    img = Img(16, 16)
    for c in range(4):
        vs = not (n if c < 2 else s)
        hs = not (w if c % 2 == 0 else e)
        v = 0 if (vs and hs) else (2 if vs else (3 if hs else 4))
        q = rmxp_quad(block, c, v)
        ox, oy = (c & 1) * 8, (c >> 1) * 8
        for y in range(8):
            for x in range(8):
                img.p[oy + y][ox + x] = q[y * 8 + x]
    return img


def _wall_crystal(k):
    """Rock wall face with a glowing cyan crystal vein (all Bank 3)."""
    tex = k.paint(T.lump_texture(['cr0', 'cr1', 'cr2', 'cr3'], 16, 16, 7, rx=4.2, ry=3.0, sx=6, sy=4))
    cr = k.img('crystal', 0)
    for y in range(16):
        for x in range(16):
            if cr.p[y][x] is not None:
                tex.p[y][x] = cr.p[y][x]
    for x in range(16):
        tex.p[0][x] = k.role('cr0')
        tex.p[15][x] = k.role('cr0')
    return tex


def _mouth(k, floor):
    """Daylight spilling onto the cave floor at the exit (Bank 0)."""
    img = floor.copy()
    hi, lt, mid = k.role('bn2'), k.role('bn1'), k.role('cf5')
    for y in range(16):
        for x in range(16):
            v = y + 0.5 + 1.8 * math.sin(x * 0.65)
            if v > 13.5:
                img.p[y][x] = hi if (x + y) % 3 else lt
            elif v > 10.5:
                img.p[y][x] = lt if (x + y) % 2 else mid
            elif v > 8.0:
                img.p[y][x] = mid
    return img


def _stairs_down(k, floor):
    """1x1 stairwell cut into the cave floor (Bank 0)."""
    img = floor.copy()
    out, dk, mid, lt = k.role('v0'), k.role('cf0'), k.role('cf2'), k.role('cf4')
    for y in range(1, 16):
        for x in range(2, 14):
            img.p[y][x] = out
    for y in range(1, 16):
        img.p[y][1] = dk
        img.p[y][14] = dk
    for i, y in enumerate((12, 9, 6, 3)):
        for x in range(2 + i, 14 - i):
            img.p[y][x] = lt if i < 2 else mid
            img.p[y + 1][x] = mid if i < 2 else dk
    return img


def _stairs_up(k):
    """1x1 wooden steps climbing into the rock wall (Bank 5)."""
    img = k.paint(T.lump_texture(['cf0', 'cf1', 'cf2', 'cf3'], 16, 16, 5, rx=4.2, ry=3.0, sx=6, sy=4))
    out, dk, mid, lt = k.role('cf0'), k.role('k0'), k.role('k1'), k.role('k2')
    for y in range(2, 16):
        for x in range(3, 13):
            img.p[y][x] = out
    for i, y in enumerate((13, 10, 7, 4)):
        x0, x1 = 3 + (i > 2), 12 - (i > 2)
        for x in range(x0, x1 + 1):
            img.p[y][x] = lt
            if y + 1 < 16:
                img.p[y + 1][x] = mid if i < 3 else dk
    for y in range(3, 16):
        img.p[y][2] = dk
        img.p[y][13] = dk
    return img


def _crack(k):
    """1x1 violet-lit fissure in the rock wall (Bank 3)."""
    img = k.paint(T.lump_texture(['cr0', 'cr1', 'cr2', 'cr3'], 16, 16, 9, rx=4.2, ry=3.0, sx=6, sy=4))
    out, a0, a1, a2, hi = k.role('cr0'), k.role('am0'), k.role('am1'), k.role('am2'), k.role('am3')
    for y in range(2, 16):
        half = 1.4 + 2.2 * math.sin(math.pi * (y - 1) / 15.0)
        cx = 8.0 + 0.7 * math.sin(y * 0.9)
        for x in range(16):
            d = abs(x + 0.5 - cx)
            if d < half - 1.1:
                img.p[y][x] = hi if d < 0.7 else (a2 if d < 1.3 else a1)
            elif d < half:
                img.p[y][x] = out if y < 14 else a0
    return img


def _fungal_shelf_2x2(k):
    """2x2 luminous tiered fungal shelf (Bank 3)."""
    img = Img(32, 32)
    cap = ['gc1', 'gc1', 'gc2']
    stem = 'cr3'
    out = 'cr0'
    for (ox, oy) in ((2, 0), (14, 10), (4, 14)):
        img.paste(k.paint(X.fungal_shelf(cap, stem, out)), ox, oy)
    return img


def _star_pool(k):
    """Starlit pool texture (Bank 2)."""
    block = k.img('pool', 0)
    fill = CM.cell_of(block, 1, 2).copy()
    stars = [(2, 3, 'uw5'), (9, 1, 'uw4'), (13, 6, 'uw5'), (5, 9, 'uw5'), (11, 12, 'uw4'), (14, 14, 'uw5')]
    for (x, y, r) in stars:
        fill.p[y][x] = k.role(r)
    return block, fill


def art(ctx):
    k = kit(SET)
    floor = k.cells('floor')
    face1 = k.img('cliff_face_single')
    pool_block, pool_fill = _star_pool(k)

    terrain = {
        'FLOOR': floor,
        'FLOOR2': k.cells('floor_b'),
        'FLOOR3': k.cells('floor_c'),
        'FLOOR_D': k.cells('floor_d'),
        'MOSS': k.cells('floor_moss'),
        'ROCK': k.cells('rock_top'),
        'WALL': CM.cell_of(face1, 1, 0),
        'WALL_CRYSTAL': _wall_crystal(k),
        'CRYSTAL': ('fit', over(floor, k.img('crystal', 0))),
        'LEDGE': k.cells('ledge', 1, 0),
        'LEDGE_L': k.cells('ledge', 0, 0),
        'LEDGE_R': k.cells('ledge', 2, 0),
        'MOUTH': _mouth(k, floor),
        'VOID': Img(16, 16, k.role('v0')),
        'POOL': pool_fill,
        'POOL_N': _rmxp_border_cell(pool_block, 1, 0, 0, 0),
        'POOL_S': _rmxp_border_cell(pool_block, 0, 1, 0, 0),
        'POOL_W': _rmxp_border_cell(pool_block, 0, 0, 1, 0),
        'POOL_E': _rmxp_border_cell(pool_block, 0, 0, 0, 1),
        'POOL_NW': _rmxp_border_cell(pool_block, 1, 0, 1, 0),
        'POOL_NE': _rmxp_border_cell(pool_block, 1, 0, 0, 1),
        'POOL_SW': _rmxp_border_cell(pool_block, 0, 1, 1, 0),
        'POOL_SE': _rmxp_border_cell(pool_block, 0, 1, 0, 1),
    }

    stamps = {
        'STAIRS_DOWN': _stairs_down(k, floor),
        'STAIRS_UP': _stairs_up(k),
        'CRACK': _crack(k),
    }

    bh = k.paint(PR.bridge_h(WOOD, 'k0'))
    bv = k.paint(PR.bridge_v(WOOD, 'k0'))
    elev = CM.elev(k, floor, ('cf5', 'cf4', 'cf1', 'cr0', 'cf2'), rock_out='cr0', rock_dk='cr1')
    elev['deck_h'] = bh
    elev['deck_v'] = bv

    gravel = k.paint(P.speckle_ground({'dk': 'cf2', 'mid': 'cf3', 'base': 'cf4', 'lt': 'cf5', 'hi': 'cf5'}, 17))
    path = CM.blend_block(k, gravel, floor, rim_in='cf3', rim_out='cf1', seed=5)

    decor = CM.decor_table(k, ctx.decor, {
        'AMETHYST': ([k.img('amethyst', f) for f in range(min(3, k.nframes('amethyst')))], 24),
        'BARREL': 'barrel',
        'BOULDER': 'boulder',
        'BRIDGE_H': CM.bridge_cell_h(bh),
        'BRIDGE_V': CM.bridge_cell_v(bv),
        'CAMPFIRE': ([k.paint(PR.campfire(WOOD, 'k0', ('fy', 'fo', 'co1'), f)) for f in range(3)], 10),
        'CAVE_CRYSTAL': ([k.img('crystal', f) for f in range(min(3, k.nframes('crystal')))], 20),
        'CAVE_FUNGAL_SHELF': _fungal_shelf_2x2(k),
        'CRATE': 'crate',
        'CRATE_STACK': k.paint(X.crate_stack(WOOD, 'k0')),
        'CRYSTAL_PILLAR': 'crystal_pillar',
        'GLOWCAP': ([k.img('glowcaps', f) for f in range(min(2, k.nframes('glowcaps')))], 30),
        'LANTERN_POST': k.paint(TP.lamp_post(['k1', 'k2', 'k3'], 'k0', ['fo', 'fo', 'fy'])),
        'LOG': k.paint(TP.woodpile(WOOD, ['k2', 'k3', 'k4'], 'k0')),
        'MINE_CART': 'mine_cart',
        'MOONBEAM': 'moonbeam',
        'MOTH_DAIS': 'moth_dais',
        'ORE_CART': 'mine_cart',
        'ORE_PILE': 'ore_copper',
        'ORE_ROCKS': 'ore_copper',
        'PEBBLES': 'pebbles',
        'RAILS_H': 'rails@0,0',
        'RAILS_V': 'rails@1,0',
        'ROCK': 'rock',
        'SACKS': k.paint(TP.sacks(['cr2', 'cr3', 'cr4'], 'k0', 'k1')),
        'SIGNPOST': 'signpost',
        'SIGN_ARROW': k.paint(PR.arrow_sign(WOOD, 'k0')),
        'STALAGMITE': k.paint(CA.stalagmite(['cr1', 'cr2', 'cr3', 'cr4'], 'cr0', h=16)),
    })

    return {
        'set': SET,
        'terrain': terrain,
        'add_terrain': ['FLOOR_D'],
        'ground': ['FLOOR_D'],
        'legend': {'.': [('FLOOR', 9), ('FLOOR2', 3), ('FLOOR_D', 2), ('FLOOR3', 2)]},
        'water': k.frames('pool')[:3],
        'water_period': 18,
        'path': path,
        'stamps': stamps,
        'elev': elev,
        'grass_colors': {
            'mo_hi': 'ms2', 'mo_base': 'ms1', 'mo_dk': 'cr2',
            'cv_mid': 'cf2', 'cv_dk': 'cf1', 'cv_dkr': 'cf0',
            'cr_hi': 'bn2', 'cr_lt': 'ms2', 'cr_base': 'ms1',
        },
        'decor': decor,
    }
