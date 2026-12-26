"""VOLCANIC (Caldera, Cindermoor, Ember Tunnel, Anvil Hall) drawn from tiles2 `volcanic`."""

from core import Img
from pixelart import hash2
import paint as P
import terrain as T
import flora as F
import props as PR
import townprops as TP
import buildings as B
import caveart as CA
import fireart as FI
import extras as X
import sets.volcanic as VO

from .load import kit, over, rmxp_quad
from . import common as CM

SET = 'volcanic'

# 3x3 neighbour connectivity for the 16 LAVA_* terrain pieces (from terrain_far.py)
LAVA_PIECES = {
    'LAVA': ['###', '###', '###'],
    'LAVA_N': ['...', '###', '###'],
    'LAVA_S': ['###', '###', '...'],
    'LAVA_W': ['.##', '.##', '.##'],
    'LAVA_E': ['##.', '##.', '##.'],
    'LAVA_NW': ['...', '.##', '.##'],
    'LAVA_NE': ['...', '##.', '##.'],
    'LAVA_SW': ['.##', '.##', '...'],
    'LAVA_SE': ['##.', '##.', '...'],
    'LAVA_INW': ['.##', '###', '###'],
    'LAVA_INE': ['##.', '###', '###'],
    'LAVA_ISW': ['###', '###', '.##'],
    'LAVA_ISE': ['###', '###', '##.'],
    'LAVA_H': ['...', '###', '...'],
    'LAVA_V': ['.#.', '.#.', '.#.'],
    'LAVA_POOL': ['...', '.#.', '...'],
}


def _piece_variants(rows):
    out = []
    for c in range(4):
        sx = -1 if (c & 1) == 0 else 1
        sy = -1 if (c >> 1) == 0 else 1
        h = rows[1][1 + sx] == '#'
        v = rows[1 + sy][1] == '#'
        d = rows[1 + sy][1 + sx] == '#'
        out.append((0 if d else 1) if (h and v) else (2 if v else (3 if h else 4)))
    return out


def _basalt_hex(k, seed=0):
    img = Img(16, 16)
    for y in range(16):
        for x in range(16):
            row = y // 6
            lx = (x + (4 if row % 2 else 0)) % 8
            ly = y % 6
            if ly == 5 or lx == 7:
                r = 'bs0'
            elif ly == 0 or lx == 0:
                r = 'bs4' if (hash2(x, y, seed + 1) & 3) else 'bs5'
            else:
                h = hash2(x // 4, y // 3, seed + 5) & 7
                r = 'bs3' if h < 3 else ('bs2' if h < 7 else 'bs1')
            img.p[y][x] = k.role(r)
    return img


def _cave_wall_top(k):
    return k.paint(T.lump_texture(['bs0', 'bs1', 'bs2', 'bs3'], 16, 16, 7, rx=4.5, ry=4.5))


def _cave_wall_face(k):
    img = CM.cell_of(k.img('cliff_face'), 1, 1).copy()
    for x in range(16):
        if x % 3 != 1:
            img.p[14][x] = k.role('lv2')
        if x % 4 == 0:
            img.p[15][x] = k.role('lv3')
        else:
            img.p[15][x] = k.role('bs0')
    return img


def _exit_mat(k, base, border, glow):
    img = base.copy()
    for y in range(4, 13):
        for x in range(2, 14):
            if y in (4, 12) or x in (2, 13):
                r = 'bs0'
            elif y == 5 or x == 3:
                r = glow
            else:
                r = border
            img.p[y][x] = k.role(r)
    return img


def _hall_floor(k, vent=False):
    img = Img(16, 16)
    for y in range(16):
        for x in range(16):
            lx, ly = x % 8, y % 8
            if ly == 7 or lx == 7:
                r = 'bs0'
            elif ly == 0 or lx == 0:
                r = 'sl2'
            elif (lx in (1, 6) and ly in (1, 6)):
                r = 'sl3'
            else:
                r = 'sl1'
            img.p[y][x] = k.role(r)
    if vent:
        for y in range(4, 12):
            for x in range(4, 12):
                if y in (4, 11) or x in (4, 11):
                    img.p[y][x] = k.role('bs0')
                else:
                    img.p[y][x] = k.role('sl0' if y % 2 else 'sl2')
    return img


def _hall_wall_top(k):
    img = Img(16, 16)
    for y in range(16):
        for x in range(16):
            row = y // 4
            if y in (0, 15):
                r = 'bs0'
            elif y % 4 == 3 or (x + (row % 2) * 4) % 8 == 7:
                r = 'bk0'
            elif y % 4 == 0:
                r = 'bk2'
            else:
                r = 'bk1'
            img.p[y][x] = k.role(r)
    return img


def _hall_wall(k):
    img = _hall_wall_top(k)
    for x in range(16):
        img.p[11][x] = k.role('bs0')
        img.p[12][x] = k.role('sl2' if x % 4 else 'sl3')
        img.p[13][x] = k.role('sl1')
        img.p[14][x] = k.role('sl0')
        img.p[15][x] = k.role('bs0')
    return img


def _volcanic_elev(k, ash):
    import elevation as EL
    E = CM.elev(k, ash, ('a5', 'a4', 'bs1', 'bs0', 'a3'), rock_out='bs0', rock_dk='bs1')
    deck_map = {'d_out': 'bs0', 'd_hi': 'sl3', 'd_lt': 'sl2', 'd_base': 'sl1', 'd_dk': 'sl0', 'd_dkr': 'bs0'}
    dh = Img(48, 32)
    for col, (el, eh) in enumerate(((True, False), (False, False), (False, True))):
        for row, (rl, rh) in enumerate(((True, False), (False, True))):
            cell = k.paint(EL.deck_styled('iron', False, rl, rh, el, eh).replace(deck_map))
            dh.paste(cell, col * 16, row * 16)
    dv = Img(32, 48)
    for row, (el, eh) in enumerate(((True, False), (False, False), (False, True))):
        for col, (rl, rh) in enumerate(((True, False), (False, True))):
            cell = k.paint(EL.deck_styled('iron', True, rl, rh, el, eh).replace(deck_map))
            dv.paste(cell, col * 16, row * 16)
    E['deck_h'] = dh
    E['deck_v'] = dv
    return E


def _brazier_1x1(k, f):
    img = Img(16, 16)
    img.rect(4, 10, 11, 14, 'sl1')
    img.hline(4, 11, 10, 'sl2')
    img.rect(3, 8, 12, 10, 'sl2')
    img.hline(3, 12, 14, 'sl0')
    shapes = [
        ['..d.d..', '.dmhmd.', '.dhhhm.', '..mhm..'],
        ['...d...', '.ddmhd.', '.dmhhm.', '..mhm..'],
        ['.d...d.', '.dmddm.', '.dmhhm.', '..mhm..'],
    ]
    for j, r in enumerate(shapes[f % 3]):
        for i, ch in enumerate(r):
            if ch != '.':
                img.set(4 + i, 3 + j, {'h': 'lv4', 'm': 'lv3', 'd': 'lv2'}[ch])
    return k.paint(img.outline('bs0'))


def _coal_1x1(k):
    img = Img(16, 16)
    img.ellipse(8, 11, 6, 3.8, 'bs0')
    img.ellipse(7.5, 9.8, 4.8, 3.0, 'bs1')
    for x, y in ((5, 9), (8, 8), (10, 10), (7, 11)):
        img.set(x, y, 'bs3')
    return k.paint(img.outline('bs0'))


def _tool_rack_1x1(k):
    img = Img(16, 16)
    img.rect(1, 2, 14, 3, 'k2')
    for x in (2, 13):
        img.vline(x, 2, 14, 'k1')
    for x in (5, 8, 11):
        img.vline(x, 4, 12, 'k3')
    img.rect(4, 4, 6, 5, 'sl2')
    img.rect(7, 8, 9, 12, 'sl3')
    img.rect(10, 10, 12, 13, 'sl2')
    return k.paint(img.outline('k0'))


def _salamander_1x2(k):
    img = Img(16, 32)
    img.rect(2, 24, 13, 29, 'bs1')
    img.hline(2, 13, 24, 'bs2')
    img.hline(2, 13, 29, 'bs0')
    body = PR.rock(16, 26, ['bs1', 'bs2', 'bs3'], 'bs0', 5,
                   parts=[(8, 19, 4.5, 4.2), (6, 14, 3.2, 3.0), (11, 16, 2.5, 4.5)])
    img.paste(body, 0, 0)
    img.set(5, 13, 'lv3')
    img.set(6, 13, 'lv3')
    img.set(9, 16, 'bs3')
    img.set(9, 18, 'bs3')
    return k.paint(img.outline('bs0'))


def art(ctx):
    k = kit(SET)
    # Use Bank 7 for hot-spring mineral water + railway ballast + wood props
    banks = [list(b) for b in k.banks]
    banks[7] = [k.role(r) for r in ('a1', 'a2', 'a3', 'a4', 'a5', 'bs0', 'bs1',
                                     'sl0', 'sl1', 'sl2', 'sl3', 'k0', 'k1', 'k2', 'k3')]

    ash = k.cells('ash')
    basalt = _basalt_hex(k, 0)
    basalt2 = _basalt_hex(k, 3)
    cave_fl = k.paint(P.speckle_ground({'dk': 'bs1', 'mid': 'bs2', 'base': 'bs3', 'lt': 'a1', 'hi': 'a2'}, 7, dots=8))
    cave_fl2 = k.paint(P.speckle_ground({'dk': 'bs1', 'mid': 'bs2', 'base': 'bs3', 'lt': 'a1', 'hi': 'a2'}, 11, dots=6, pebbles=2))
    hall_fl = _hall_floor(k, vent=False)
    crag = k.paint(PR.standing_stone(['bs1', 'bs2', 'bs3', 'bs4', 'bs5'], 'bs0', w=16, h=32, seed=4))
    dead = k.img('charred_small')

    terrain = {
        'ASH': ash,
        'ASH2': k.cells('ash_b'),
        'ASH3': k.cells('ash_c'),
        'BASALT': basalt,
        'BASALT2': basalt2,
        'SETTS': k.paint(T.cobbles(['bs1', 'bs2', 'bs3', 'bs4'], 'bs0', seed=3)),
        'SULFUR': k.cells('sulfur'),
        'EMBERBRUSH': k.cells('scorch'),
        'CLIFF': CM.cell_of(k.img('cliff_face_single'), 1, 0),
        'CLIFF_FACE': CM.cell_of(k.img('cliff_face'), 1, 1),
        'LEDGE': k.cells('ledge', 1, 0),
        'LEDGE_L': k.cells('ledge', 0, 0),
        'LEDGE_R': k.cells('ledge', 2, 0),
        'RAIL_H': k.cells('railway', 0, 0),
        'RAIL_V': k.cells('railway', 1, 0),
        'CRAG_TOP': ('overlay', crag.crop(0, 0, 16, 16), True),
        'CRAG_BOTTOM': ('overlay', crag.crop(0, 16, 16, 16), False),
        'DEADTREE_TOP': ('overlay', dead.crop(0, 0, 16, 16), True),
        'DEADTREE_BOTTOM': ('overlay', dead.crop(0, 16, 16, 16), False),
        'CAVE_FLOOR': cave_fl,
        'CAVE_FLOOR2': cave_fl2,
        'CAVE_WALL': _cave_wall_top(k),
        'CAVE_FACE': _cave_wall_face(k),
        'CAVE_EXIT': _exit_mat(k, cave_fl, 'a2', 'lv2'),
        'EMBERMOSS': cave_fl,
        'HALL_FLOOR': hall_fl,
        'HALL_VENT': _hall_floor(k, vent=True),
        'HALL_WALL_TOP': _hall_wall_top(k),
        'HALL_WALL': _hall_wall(k),
        'HALL_MAT': _exit_mat(k, hall_fl, 'bk1', 'gw1'),
    }

    # Lava rmxp16 animated block (3 frames) -> all 16 LAVA_* terrains share these quads
    lava_frames = k.frames('lava')[:3]
    lava_qf = [[[rmxp_quad(b, c, v) for v in range(5)] for c in range(4)] for b in lava_frames]
    # Placeholder terrain specs; replaced by shared animated lava_q in extra()
    for nm in LAVA_PIECES:
        terrain[nm] = Img(16, 16, k.role('lv2'))

    def _lava_extra(gf, ts, out, art_):
        from .assemble import anim_quads
        lq, anim = anim_quads(ts, lava_qf, 'lava')
        first, frames, _ = anim
        if frames and frames[0]:
            out['anims'].append((first, frames, 14))
        for nm, rows in LAVA_PIECES.items():
            idx = out['terrain'].index(nm)
            vs = _piece_variants(rows)
            out['meta_b'][idx] = [lq[c][vs[c]] for c in range(4)]

    # Hot spring water (3 frames in Bank 7)
    spring_w = {'deep': 'sl0', 'base': 'sl1', 'lt': 'sl2', 'hi': 'sl3', 'foam': 'a5', 'dark': 'bs0'}
    water = [k.paint(T.water_autotile(spring_w, ash, f, edge='bs1', wet='a2')) for f in range(3)]

    F_ = VO.FORGE
    stamps = {
        'HEARTH': CM.hearth(k, F_, 5, 4, 2, ('gw2', 'gw1', 'gw0'), roof_style='slate', siding='brick'),
        'SHOP': k.img('shop'),
        'FORGE': CM.house(k, F_, 5, 4, 2, roof_style='slate', siding='brick',
                          windows=[(8, 6), (60, 6)], chimney=12),
        'HOUSE': CM.house(k, dict(F_, wall=['k1', 'k2', 'k3']), 5, 4, 2, roof_style='slate',
                          siding='plank', windows=[(8, 6), (60, 6)], chimney=58),
        'HOUSE_RUST': CM.house(k, dict(F_, roof=['bs0', 'bk0', 'bk1', 'bk2', 'bk2']), 5, 4, 2,
                               roof_style='tile', siding='plank', windows=[(8, 6), (60, 6)]),
        'ANVIL_HALL': k.img('anvil_hall'),
        'CAVE_MOUTH': k.img('cave_mouth').crop(0, 16, 48, 32),
        'TUNNEL_ARCH': k.img('tunnel_arch').crop(0, 16, 48, 32),
    }

    wood = VO.WOOD
    metal = VO.METAL
    lantern = [k.paint(TP.lamp_post(metal, 'k0', ['lv2', 'lv3', 'lv4'])) for _ in range(2)]
    lantern[1].set(7, 4, k.role('lv4'))
    lantern[1].set(8, 5, k.role('lv3'))
    bell_2x2 = k.paint(X.big_bell(['sl0', 'sl1', 'sl2', 'sl3'], ['k0', 'k1', 'k2'], 'bs0')).crop(0, 8, 32, 32)

    decor = CM.decor_table(k, ctx.decor, {
        'SIGNPOST': 'signpost',
        'FENCE': 'fence@2,0',
        'FENCE_END': 'fence@0,0',
        'BENCH': k.paint(TP.bench(wood, ['sl0', 'sl1'], 'k0')),
        'BARREL': 'barrel',
        'CRATE': 'crate',
        'CRATE_STACK': k.paint(X.crate_stack(wood, 'k0')),
        'SACKS': k.paint(TP.sacks(['k2', 'k3', 'k4'], 'k0', 'k1')),
        'WATER_TROUGH': k.paint(TP.trough(wood, metal, 'k0')),
        'LANTERN_POST': (lantern, 12),
        'CAMPFIRE': ([k.paint(PR.campfire(wood, 'k0', ('lv2', 'lv3', 'lv4'), f)) for f in range(3)], 8),
        'WOODPILE': k.paint(TP.woodpile(wood, wood[1:], 'k0')),
        'STEAM_VENT': (k.frames('vent')[:3], 10),
        'OBSIDIAN': 'obsidian',
        'EMBER_ROCK': 'ember_rock',
        'LAVA_ORE_CART': k.paint(CA.mine_cart(metal, 'k0', ore=['bs0', 'lv2', 'lv3'])),
        'FORGE_ANVIL': 'anvil',
        'FURNACE': ([k.paint(X.furnace(['bk0', 'bk1'], ['gw0', 'gw1', 'gw2'], metal, 'bs0', f))
                     for f in range(3)], 9),
        'BIG_BELL': bell_2x2,
        'BRAZIER': ([_brazier_1x1(k, f) for f in range(3)], 8),
        'COAL_PILE': _coal_1x1(k),
        'TOOL_RACK': _tool_rack_1x1(k),
        'SALAMANDER_STATUE': _salamander_1x2(k),
        'SMOKE': ([k.paint(FI.smoke(['sm1', 'sm2'], f, w=16, h=16)) for f in range(3)], 12),
        'HALL_BANNER': k.paint(__import__('dungeonart').banner(['lv0', 'lv1', 'lv3'], ['k1', 'k2', 'k3'], 'lv4', 'bs0')),
    })

    return {
        'set': SET,
        'banks': banks,
        'terrain': terrain,
        'water': water, 'water_period': 22,
        'path': CM.blend_block(k, k.cells('ash_b'), ash, rim_in='a1', rim_out='a2', lip='a4', seed=3),
        'blends': {
            'BASALT': CM.blend_block(k, basalt, ash, rim_in='bs1', rim_out='a2', seed=3),
            'SULFUR': CM.blend_block(k, k.cells('sulfur'), ash, rim_in='su1', rim_out='a2', seed=5),
        },
        'stamps': stamps,
        'elev': _volcanic_elev(k, ash),
        'grass_colors': {
            'eb_hi': 'su2', 'eb_lt': 'lv3', 'eb_base': 'lv2', 'eb_dk': 'bs2', 'vb_dk': 'bs1',
            'vb_out': 'bs0', 'vb_base': 'bs1', 'va_dk': 'a1', 'su_y': 'su2',
        },
        'decor': decor,
        'extra': _lava_extra,
    }
