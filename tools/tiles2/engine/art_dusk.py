"""DUSK (Gravewood) drawn from tiles2 `dusk`."""

from core import Img
import paint as P
import terrain as T
import flora as F
import props as PR
import townprops as TP
import gothart as GO
import extras as X
import sets.dusk as D

from .load import kit
from . import common as CM

SET = 'dusk'


def scorch_tile(k):
    return k.paint(P.speckle_ground({'dk': 'fl0', 'mid': 'fl1', 'base': 'fl2', 'lt': 'fl3', 'hi': 'fl3'},
                                    17, dots=6, pebbles=2, cracks=2))


def embers_frames(k):
    base = scorch_tile(k)
    frames = []
    cracks = ((3, 4), (4, 5), (5, 5), (6, 6), (10, 11), (11, 12), (12, 12), (12, 13))
    for f in range(2):
        im = base.copy()
        for i, (x, y) in enumerate(cracks):
            hot = (i + f) % 2 == 0
            im.p[y][x] = k.role('lf3' if hot else 'lf2')
            if y + 1 < 16 and im.p[y + 1][x] not in (k.role('lf2'), k.role('lf3')):
                im.p[y + 1][x] = k.role('lf1')
        frames.append(im)
    return frames


def mud_tile(k, puddle=False):
    img = k.paint(P.speckle_ground({'dk': 'bg0', 'mid': 'bg1', 'base': 'fl1', 'lt': 'fl2', 'hi': 'fl3'},
                                   23 + int(puddle), dots=7, pebbles=0))
    if puddle:
        for y in range(4, 8):
            for x in range(8, 13):
                if (x - 10) ** 2 + (y - 5.5) ** 2 <= 4.5:
                    img.p[y][x] = k.role('bg3' if x < 11 else 'bg2')
        img.p[5][9] = k.role('ws0')
        img.p[12][3] = k.role('ws0')
    return img


def moss_tile(k):
    return k.paint(P.grass({'dk': 'bg1', 'mid': 'bg2', 'base': 'bg3', 'lt': 'bg4', 'hi': 'bg5', 'out': 'bg0'},
                           29, tufts=3, flecks=4))


def deck_tile(k):
    img = Img(16, 16)
    PR.plank_fill(img, 0, 0, 15, 15, D.BARK + ['bk3'], horizontal=True, seam='bk0', seed=3)
    return k.paint(img)


def snag_img(k):
    return k.paint(F.dead_tree(16, 32, D.BARK, 'bk0', seed=4))


def cypress_img(k):
    img = F.round_tree('mid', ['tv2', 'tv3', 'tv4', 'tv5'], 'tv0', D.BARK, 'bk0', seed=7)
    for (x, y0, n) in ((2, 13, 5), (5, 15, 4), (10, 14, 5), (13, 12, 4)):
        for dy in range(n):
            if y0 + dy < 30:
                img.set(x, y0 + dy, 'tv4' if dy < n - 1 else 'tv3')
    return k.paint(img)


def bone_gate_5x4(k):
    inner = k.paint(X.bone_gate(['fl4', 'fl5', 'gs4'], 'fl1', 'gs0', w=48, h=48))
    mound = k.paint(GO.barrow(['fl1', 'fl2', 'fl3', 'fl4', 'fl5'], 'gs0', w=80, h=64))
    out = Img(80, 64)
    for y in range(64):
        for x in range(80):
            if y >= 14:
                out.p[y][x] = mound.p[y][x]
    out.paste(inner, 16, 16)
    return out


def lantern_frames(k):
    base = k.img('lantern')
    dim = base.copy()
    hi, lo = k.role('ln1'), k.role('ln0')
    for y in range(32):
        for x in range(16):
            if dim.p[y][x] == hi:
                dim.p[y][x] = lo
    return [base, dim]


def bell_1x2(k):
    img = Img(16, 32)
    for y in range(2, 9):
        half = 2 + (y - 2)
        for x in range(8 - half, 8 + half):
            img.set(x, y, 'tv4' if x < 8 else 'tv2')
    img.hline(2, 13, 9, 'tv1')
    for x in (3, 12):
        img.rect(x, 10, x + 1, 28, 'bk1')
        img.vline(x, 10, 28, 'bk2')
    for y in range(12, 21):
        half = 2 + (y - 12) // 3
        for x in range(8 - half, 8 + half):
            img.set(x, y, 'ln1' if x < 8 else 'ln0')
    img.hline(4, 11, 21, 'ln0')
    img.rect(2, 28, 13, 30, 'gs1')
    img.hline(2, 13, 28, 'gs3')
    return k.paint(img.outline('gs0'))


def memorial_2x2(k):
    pill = k.img('memorial')
    out = Img(32, 32)
    plinth = Img(32, 10)
    plinth.rect(3, 4, 28, 8, 'gs1')
    plinth.hline(3, 28, 4, 'gs3')
    plinth.rect(6, 1, 25, 4, 'gs2')
    plinth.hline(6, 25, 1, 'gs4')
    plinth = k.paint(plinth.outline('gs0'))
    out.paste(plinth, 0, 22)
    out.paste(pill, 8, 0)
    return out


def art(ctx):
    k = kit(SET)
    floor = k.cells('floor')
    scorch = scorch_tile(k)
    gsoil = k.cells('leaves')
    mud = mud_tile(k, False)
    moss = moss_tile(k)
    forest = CM.forest_render(k, D.LEAF, 'tv0', D.BARK, 'bk0', seed=6, r=7.0)
    sn = snag_img(k)
    cy = cypress_img(k)
    face1 = k.img('cliff_face_single')
    face9 = k.img('cliff_face')
    terrain = {
        'ASH': floor, 'ASH2': k.cells('floor_b'), 'ASH3': k.cells('floor_c'),
        'ASH_GRASS': k.cells('bramble'),
        'SCORCH': scorch,
        'EMBERS': ('anim', embers_frames(k), 20),
        'COBBLE': k.paint(T.cobbles(['gs1', 'gs2', 'gs3', 'gs4'], 'gs0', seed=3)),
        'GRAVE_SOIL': gsoil, 'GRAVE_SOIL2': k.cells('leaves_b'),
        'GRAVE_BRUSH': k.cells('bramble'),
        'MUD': mud, 'MUD2': mud_tile(k, True),
        'MOSS': moss,
        'MIRE_REEDS': k.cells('bramble'),
        'DECK': deck_tile(k),
        'GNARL_TOP': ('mass', 'forest'), 'GNARL_BOTTOM': ('mass', 'forest'),
        'SNAG_TOP': ('overlay', sn.crop(0, 0, 16, 16), True),
        'SNAG_BOTTOM': ('overlay', sn.crop(0, 16, 16, 16), False),
        'CYPRESS_TOP': ('overlay', cy.crop(0, 0, 16, 16), True),
        'CYPRESS_BOTTOM': ('overlay', cy.crop(0, 16, 16, 16), False),
        'LEDGE': k.cells('ledge', 1, 0),
        'LEDGE_L': k.cells('ledge', 0, 0),
        'LEDGE_R': k.cells('ledge', 2, 0),
        'CRAG': CM.cell_of(face1, 1, 0),
        'CRAG_FACE': CM.cell_of(face9, 1, 1),
    }
    stamps = {
        'HOUSE': CM.house(k, D.STYLE, 4, 4, 1, windows=[(42, 34)], chimney=12,
                          roof_style='slate', siding='stone'),
        'SHOP': CM.house(k, D.STYLE, 4, 4, 1, windows=[(42, 34)],
                         roof_style='slate', siding='stone', awning=(14, 54, ['tv2', 'ln1', 'tv4'])),
        'APOTHECARY': CM.house(k, D.STYLE, 4, 4, 1, windows=[(42, 34)], gable=True,
                               roof_style='slate', siding='stone', roof_h=28),
        'HEARTH': CM.hearth(k, D.STYLE, 5, 4, 2, ('ln1', 'ln0', 'bk2'),
                            windows=[(8, 6), (60, 6)], roof_style='slate', siding='stone'),
        'CRYPT_HALL': CM.house(k, D.STYLE, 5, 4, 2, windows=[(8, 8), (60, 8)], gable=True,
                               roof_style='slate', siding='stone', roof_h=30, door_w=16),
        'BONE_GATE': bone_gate_5x4(k),
    }
    decor = CM.decor_table(k, ctx.decor, {
        'GR_SIGN': 'signpost',
        'GR_GRAVE': 'grave_round',
        'GR_CROSS': 'grave_cross',
        'GR_FENCE': 'iron_fence@2,0',
        'GR_BONES': 'bones',
        'GR_SHRUB': 'shrub',
        'GR_STUMP': 'stump',
        'GR_CART': 'cart',
        'GR_LANTERN': (lantern_frames(k), 24),
        'GR_WISP': (k.frames('wisp')[:3], 12),
        'GR_BELL': bell_1x2(k),
        'GR_MOORING': 'mooring',
        'GR_PUMPKIN': 'pumpkin',
        'GR_MEMORIAL': memorial_2x2(k),
    })
    elev = CM.elev(k, floor, ('gs4', 'gs3', 'gs1', 'gs0', 'gs2'), rock_out='gs0', rock_dk='gs1')
    elev['deck_h'] = k.paint(PR.bridge_h(['bk0', 'bk1', 'bk2', 'bk3'], 'bk0'))
    elev['deck_v'] = k.paint(PR.bridge_v(['bk0', 'bk1', 'bk2', 'bk3'], 'bk0'))
    return {
        'set': SET,
        'terrain': terrain,
        'water': k.frames('bog')[:3], 'water_period': 20,
        'path': k.img('trail'),
        'blends': {
            'SCORCH': CM.blend_block(k, scorch, floor, rim_in='fl0', rim_out='fl1', seed=3),
            'MOSS': CM.blend_block(k, moss, floor, rim_out='fl1', seed=5),
            'GRAVE_SOIL': CM.blend_block(k, gsoil, floor, rim_out='fl1', seed=7),
            'MUD': CM.blend_block(k, mud, floor, rim_in='fl0', rim_out='fl1', seed=9),
        },
        'stamps': stamps,
        'masses': {'forest': CM.forest_mass(forest, 'GNARL_TOP', 'GNARL_BOTTOM')},
        'elev': elev,
        'grass_colors': {
            'grm_straw_hi': 'fl5', 'grm_straw': 'fl4', 'grm_straw_dk': 'fl3',
            'grm_ash_hi': 'fl5', 'grm_ash_lt': 'fl4', 'grm_ash_md': 'fl2',
            'grm_ash_dk': 'fl1', 'grm_ash_dkr': 'fl0', 'grm_soot': 'fl0',
            'grm_bone': 'fl5', 'grm_rust': 'lf2', 'grm_emb_dk': 'lf1',
            'grm_reed_hi': 'bg5', 'grm_reed': 'bg4',
            'grm_moss_hi': 'bg5', 'grm_moss_dk': 'bg2',
            'grm_mud_dk': 'bg1', 'grm_peat': 'bg0', 'grm_mud': 'bg2',
            'grm_wisp': 'ws0', 'grm_wisp_hi': 'ws1',
        },
        'decor': decor,
    }
