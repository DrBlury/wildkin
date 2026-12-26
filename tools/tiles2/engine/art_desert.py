"""DESERT (Saffron Dunes, Sunwell) drawn from tiles2 `desert`."""

from core import Img
from pixelart import hash2
import paint as P
import desertart as DS

from .load import kit
from . import common as CM

SET = 'desert'


def _adobe_wall(k):
    img = Img(16, 16)
    for y in range(16):
        for x in range(16):
            row = y // 4
            if y == 15 or (y % 4 == 3 and (x + row * 3) % 7 == 0):
                r = 'ad0'
            elif y % 4 == 0:
                r = 'ad3'
            elif (hash2(x, y, 5) & 15) == 0:
                r = 'ad1'
            else:
                r = 'ad2'
            img.p[y][x] = k.role(r)
    return img


def _adobe_door(k):
    img = _adobe_wall(k).copy()
    for y in range(3, 16):
        for x in range(3, 13):
            if y == 3 and x in (3, 12):
                continue
            if y == 3 or x in (3, 12) or (y == 4 and x in (4, 11)):
                r = 'ad0'
            else:
                r = 'cb1' if y < 6 and 5 <= x <= 10 else ('k1' if x % 3 else 'k0')
            img.p[y][x] = k.role(r)
    return img


def _desert_elev(k, sand):
    import elevation as EL
    E = CM.elev(k, sand, ('st5', 'st4', 'st1', 'st0', 'st3'), rock_out='st0', rock_dk='st1')
    deck_map = {'d_out': 'st0', 'd_hi': 'st5', 'd_lt': 'st4', 'd_base': 'st3', 'd_dk': 'st2', 'd_dkr': 'st0'}
    dh = Img(48, 32)
    for col, (el, eh) in enumerate(((True, False), (False, False), (False, True))):
        for row, (rl, rh) in enumerate(((True, False), (False, True))):
            cell = k.paint(EL.deck_styled('stone', False, rl, rh, el, eh).replace(deck_map))
            dh.paste(cell, col * 16, row * 16)
    dv = Img(32, 48)
    for row, (el, eh) in enumerate(((True, False), (False, False), (False, True))):
        for col, (rl, rh) in enumerate(((True, False), (False, True))):
            cell = k.paint(EL.deck_styled('stone', True, rl, rh, el, eh).replace(deck_map))
            dv.paste(cell, col * 16, row * 16)
    E['deck_h'] = dh
    E['deck_v'] = dv
    return E


def art(ctx):
    k = kit(SET)
    sand = k.cells('sand')
    garden = k.paint(P.grass({'dk': 'pl1', 'mid': 'pl1', 'base': 'ds3', 'lt': 'pl2', 'hi': 'pl3', 'out': 'pl1'},
                             3, tufts=4, flecks=2))

    terrain = {
        'SAND': sand,
        'SAND2': k.cells('sand_b'),
        'DUNE': k.cells('dunes'),
        'DRY_WASH': k.cells('hardpan'),
        'SCRUB': k.cells('scrub'),
        'GARDEN': garden,
        'ROCK': CM.cell_of(k.img('cliff_face_single'), 1, 0),
        'ROCK2': CM.cell_of(k.img('cliff_face'), 1, 1),
        'ADOBE_WALL': _adobe_wall(k),
        'DOOR': _adobe_door(k),
    }

    decor = CM.decor_table(k, ctx.decor, {
        'DESERT_WAYPOST': 'signpost',
        'DESERT_CACTUS': 'saguaro',
        'DESERT_CACTUS_BLOOM': 'saguaro_bloom',
        'DESERT_DUNE_TUFT': 'dry_tuft',
        'DESERT_ADOBE_HUT': 'adobe_hut',
        'DESERT_WELL': 'well',
        'DESERT_JAR': 'jars',
        'DESERT_CARAVAN_CANOPY': k.paint(DS.canopy(['cl0', 'cl1', 'cl2'], ['k1', 'k2', 'k3', 'k4'], 'k0', w=32, h=32)),
    })

    return {
        'set': SET,
        'terrain': terrain,
        'water': k.frames('oasis')[:3], 'water_period': 20,
        'path': CM.blend_block(k, k.cells('hardpan'), sand, rim_in='hp1', rim_out='ds2', lip='ds4', seed=3),
        'stamps': {},
        'elev': _desert_elev(k, sand),
        'decor': decor,
    }
