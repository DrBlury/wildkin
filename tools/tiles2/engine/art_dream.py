"""DREAM (Mistfen, Moonveil, Dreamspire, Mirror Hall, Dust Library) from tiles2 `dream`."""

from core import Img, G
import terrain as T
import flora as F
import props as PR
import townprops as TP
import dreamart as DR
import interiorart as IN
import extras as X
import sets.dream as D

from .load import kit, over
from . import common as CM

SET = 'dream'

STYLE = {
    'out': 'mb0',
    'roof': ['mw1', 'mw2', 'mw3', 'mw4', 'ml2'],
    'wall': ['mb1', 'mb2', 'mb3'],
    'trim': ['au0', 'au1', 'au2'],
    'glass': ['mw1', 'mw3', 'ml2'],
    'found': ['mb0', 'mb1', 'mb2'],
    'chimney': ['mb0', 'mb1', 'mb2'],
    'door': ['au0', 'mw2', 'mw3'],
}
ROSE = dict(STYLE, roof=['cp0', 'cp1', 'cp2', 'cp3', 'ml2'])

SLUMBAKU_STATUE = '''
................
.....OOOO.......
....OhllbO......
...OhllllbO.....
..OhlOllOlbO....
..OhlllllllbOOO.
.OhllllllllbbbdO
.OhlmllllllbbbdO
.OhllmmllllbbddO
OhlllllmmmbbbddO
OhllllllbbbbddO.
OhlllllbbbbdddO.
.OhlllbbbbbddO..
..OOhlbbbddOO...
....OOOOOOO.....
..OOOOOOOOOOOO..
.OhhhhhhhhhhhlO.
.OlllCllllCllbO.
.OlllllllllllbO.
.ObbbbbbbbbbbdO.
.OOOOOOOOOOOOOO.
'''


def _dream_statue(k):
    body = G(SLUMBAKU_STATUE, {
        '.': None, 'O': 'mb0', 'h': 'mb3', 'l': 'mb2', 'b': 'mb1', 'm': 'mp2', 'd': 'mb0', 'C': 'mw3',
    })
    img = Img(16, 32)
    img.paste(body, 0, 32 - body.h - 1)
    return k.paint(img)


def _mirror_wall(k):
    """Tall silver-framed mirror panel on the lower Mirror Hall wall (Bank 3)."""
    full = k.paint(IN.wall_face(['mw2', 'mw3', 'mw4'], ['mb0', 'mb1', 'mb2'], ['mb0', 'mb1'], pattern='panel'))
    top = full.crop(0, 0, 16, 16)
    low = full.crop(0, 16, 16, 16)
    out, f0, f1 = k.role('mb0'), k.role('au1'), k.role('au2')
    g0, g1, g2 = k.role('mw2'), k.role('mw3'), k.role('ml2')
    for y in range(2, 13):
        for x in range(3, 13):
            if y in (2, 12) or x in (3, 12):
                low.p[y][x] = out
            elif y == 3 or x == 4:
                low.p[y][x] = f1
            elif y == 11 or x == 11:
                low.p[y][x] = f0
            elif (x + y) % 5 == 0:
                low.p[y][x] = g2
            elif y < 7:
                low.p[y][x] = g1
            else:
                low.p[y][x] = g0
    return top, low


def _lib_dust_layers(k, lib_floor):
    """Drifts of paper dust and fallen pages in the Dust Library (Bank 2)."""
    bot = lib_floor.copy()
    top = Img(16, 16)
    p0, p1, p2 = k.role('mp1'), k.role('mp2'), k.role('cp3')
    ink = k.role('dg0')
    pages = [(2, 3), (9, 5), (4, 11), (11, 12)]
    for i, (px, py) in enumerate(pages):
        for dy in range(3):
            for dx in range(4):
                c = p2 if dy == 0 else (p1 if dy == 1 else p0)
                if dx == 0 or dy == 0:
                    c = p2
                if (dx, dy) == (1, 1):
                    c = ink
                bot.p[(py + dy) % 16][(px + dx) % 16] = c
                if py + dy >= 10:
                    top.p[(py + dy) % 16][(px + dx) % 16] = c
    return bot, top


def _script_pedestal_1x1(k):
    """16x16 pedestal holding an open glowing tome (Bank 3)."""
    img = Img(16, 16)
    out, h, l, b = k.role('mb0'), k.role('mb3'), k.role('mb2'), k.role('mb1')
    pg, gl = k.role('ml2'), k.role('au2')
    for y in range(7, 15):
        for x in range(4, 12):
            img.p[y][x] = out if (y in (7, 14) or x in (4, 11)) else (h if x == 5 else (b if x == 10 else l))
    for y in range(2, 7):
        for x in range(2, 14):
            if y in (2, 6) or x in (2, 7, 13):
                img.p[y][x] = out
            else:
                img.p[y][x] = gl if (x + y) % 3 == 0 else pg
    return img


def art(ctx):
    k = kit(SET)
    grass = k.cells('grass')
    forest = CM.forest_render(k, ['dg0', 'ct0', 'ct1', 'ct2', 'ct3'], 'dg0',
                              ['bk1', 'bk2', 'bk3'], 'bk1', seed=5)
    face1 = k.img('cliff_face_single')
    face9 = k.img('cliff_face')

    mirror_floor = k.paint(IN.checker('mb2', 'mb3', 'mb1'))
    mirror_star = k.paint(IN.checker('mb2', 'mw4', 'mb1'))
    mirror_star.p[7][7] = k.role('ml2')
    mirror_star.p[8][8] = k.role('ml2')
    mirror_star.p[7][8] = k.role('au2')
    mirror_star.p[8][7] = k.role('au2')
    mirror_top, mirror_low = _mirror_wall(k)
    mirror_mat = over(mirror_floor, k.paint(IN.door_mat(['mw2', 'mw3', 'ml2'], 'mb0')))

    lib_floor = k.paint(IN.wood_floor(['dg0', 'bk1', 'bk2', 'bk3']))
    lib_shelf = over(Img(16, 32, k.role('dg0')),
                     k.paint(IN.bookshelf(['bk1', 'bk2', 'bk3'],
                                          [('cp0', 'cp1', 'cp2'), ('ct0', 'ct1', 'ct2'), ('mp1', 'mp2', 'cp3')],
                                          'dg0', w=16, h=32)))
    lib_dust_b, lib_dust_t = _lib_dust_layers(k, lib_floor)
    lib_mat = over(lib_floor, k.paint(IN.door_mat(['cp0', 'cp1', 'cp2'], 'dg0')))

    terrain = {
        'GRASS': grass,
        'GRASS2': k.cells('grass_b'),
        'GRASS3': k.cells('grass_stars'),
        'GRASS_D': k.cells('grass_c'),
        'STONE': k.cells('moonstone'),
        'STONE2': k.paint(T.flagstones(['mp1', 'mp2', 'mp3', 'mp4'], seed=9)),
        'MOONPETAL': k.cells('tallgrass'),
        'MOONFLOWER': ('anim', k.frames('moon_lilies')[:3], 24),
        'CLIFF': CM.cell_of(face1, 1, 0),
        'CLIFF_FACE': CM.cell_of(face9, 1, 1),
        'LEDGE': k.cells('ledge', 1, 0),
        'LEDGE_L': k.cells('ledge', 0, 0),
        'LEDGE_R': k.cells('ledge', 2, 0),
        'BLOSSOM_TOP': ('mass', 'forest'),
        'BLOSSOM_BOTTOM': ('mass', 'forest'),
        'MIRROR_FLOOR': mirror_floor,
        'MIRROR_STAR': mirror_star,
        'MIRROR_WALL_TOP': mirror_top,
        'MIRROR_WALL': mirror_low,
        'MIRROR_MAT': mirror_mat,
        'LIB_FLOOR': lib_floor,
        'LIB_SHELF_TOP': lib_shelf.crop(0, 0, 16, 16),
        'LIB_SHELF': lib_shelf.crop(0, 16, 16, 16),
        'LIB_DUST': ('top', lib_dust_b, lib_dust_t),
        'LIB_MAT': lib_mat,
    }

    stamps = {
        'HEARTH': CM.hearth(k, ROSE, 5, 4, 2, ('au2', 'au1', 'cp2'), windows=[(6, 6), (62, 6)],
                            roof_style='tile', siding='stone'),
        'SHOP': CM.house(k, STYLE, 5, 4, 2, windows=[(6, 8), (62, 8)], roof_style='slate', siding='stone',
                         awning=(24, 55, ['mw2', 'mb3', 'mw4'])),
        'HOUSE': CM.house(k, STYLE, 5, 4, 2, windows=[(8, 6), (58, 6)], roof_style='slate', siding='stone'),
        'HOUSE_ROSE': CM.house(k, ROSE, 5, 4, 2, windows=[(8, 6), (58, 6)], roof_style='tile', siding='stone'),
        'TOWER': k.paint(DR.spire(D.MARBLE, ['mw1', 'mw2', 'mw3'], D.GOLD, ['mw1', 'mw3', 'ml2'], 'mb0',
                                  w=48, h=80)),
        'TOWER_ROSE': k.paint(DR.spire(D.MARBLE, ['cp1', 'cp2', 'cp3'], D.GOLD, ['mw1', 'mw3', 'ml2'], 'mb0',
                                       w=48, h=80)),
        'MIRROR_HALL': CM.house(k, STYLE, 7, 5, 3, windows='auto', roof_style='slate', siding='stone',
                                storeys=2, door_w=18, beams=True),
        'LIBRARY': CM.house(k, ROSE, 7, 5, 3, windows='auto', roof_style='tile', siding='stone',
                            storeys=2, door_w=18, beams=True),
    }

    elev = CM.elev(k, grass, ('mb3', 'mb2', 'mb0', 'dg0', 'mb1'), rock_out='dg0', rock_dk='mp0')
    elev['deck_h'] = k.paint(PR.bridge_h(['mp0', 'mp1', 'mp2', 'mp3'], 'dg0'))
    elev['deck_v'] = k.paint(PR.bridge_v(['mp0', 'mp1', 'mp2', 'mp3'], 'dg0'))

    fence = k.paint(PR.fence_block(['mb0', 'mb1', 'mb2', 'mb3'], 'dg0'))
    decor = CM.decor_table(k, ctx.decor, {
        'BARREL': k.paint(PR.barrel(['mp0', 'mp1', 'mp2', 'mp3'], 'mb1', 'mb0')),
        'BENCH': k.paint(TP.bench(['mp1', 'mp2', 'mp3'], ['mb0', 'mb1', 'mb2'], 'mb0')),
        'BOOKCASE': k.paint(IN.bookshelf(['mb0', 'mb1', 'mb2'],
                                         [('au0', 'au1', 'au2'), ('mw1', 'mw2', 'mw3'), ('mp0', 'mp1', 'mp2')],
                                         'mb0', w=16, h=32)),
        'BOOK_PILE': 'book_pile',
        'CRATE': k.paint(PR.crate(['mp0', 'mp1', 'mp2', 'mp3'], 'mb0')),
        'DREAM_STATUE': _dream_statue(k),
        'FENCE': CM.cell_of(fence, 2, 0),
        'FENCE_END': CM.cell_of(fence, 0, 0),
        'FLOAT_PAGES': ([k.img('pages', f) for f in range(min(3, k.nframes('pages')))], 14),
        'LANTERN_POST': 'moon_lantern',
        'MOONSTONE': ([k.img('moon_orb', f).crop(0, 0, 16, 16) for f in range(min(2, k.nframes('moon_orb')))], 24),
        'MOON_LANTERN': 'moon_lantern',
        'PETALS': 'petals',
        'READING_DESK': k.paint(X.desk(['mb0', 'mb1', 'mb2'], 'ml2', 'mb0')),
        'SCRIPT_PEDESTAL': _script_pedestal_1x1(k),
        'SIGNPOST': 'signpost',
        'STANDING_MIRROR': 'mirror',
    })

    return {
        'set': SET,
        'terrain': terrain,
        'add_terrain': ['GRASS_D'],
        'ground': ['GRASS_D'],
        'legend': {'.': [('GRASS', 9), ('GRASS2', 3), ('GRASS_D', 2), ('GRASS3', 2)]},
        'water': k.frames('mistlake')[:3],
        'water_period': 24,
        'path': k.img('path'),
        'blends': {
            'STONE': CM.blend_block(k, k.cells('moonstone'), grass, rim_in='mp0', rim_out='dg1', seed=3),
            'MOONFLOWER': CM.blend_block(k, k.cells('moon_lilies', 0, 0, 1, 1, 0), grass, seed=5),
        },
        'stamps': stamps,
        'masses': {'forest': CM.forest_mass(forest, 'BLOSSOM_TOP', 'BLOSSOM_BOTTOM')},
        'elev': elev,
        'grass_colors': {
            'dg_hi': 'dg5', 'dg_lt': 'dg4', 'dg_base': 'dg3', 'dg_mid': 'dg2', 'dg_dk': 'dg1',
            'ds_dk': 'dg0', 'dp_base': 'ml1', 'dp_hi': 'ml2', 'ds_hi': 'st', 'vcr_base': 'mw4',
        },
        'decor': decor,
    }
