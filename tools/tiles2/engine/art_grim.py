"""GRIM (Ashen Fields, Hollow Downs, Scorchwaste 2, Duskmere) drawn from tiles2 `grim`."""

from core import Img
import paint as P
import terrain as T
import flora as F
import props as PR
import townprops as TP
import buildings as B
import gothart as GO
import extras as X
import sets.grim as GR

from .load import kit, over
from . import common as CM

SET = 'grim'


def scorch_tile(k):
    img = k.paint(P.speckle_ground({'dk': 'wg0', 'mid': 'wg1', 'base': 'gp1', 'lt': 'gp2', 'hi': 'gp2'},
                                   17, dots=6, pebbles=2, cracks=2))
    for (x, y) in ((3, 4), (4, 5), (5, 5), (6, 7), (10, 11), (11, 12), (12, 12)):
        img.p[y][x] = k.role('wg0')
    return img


def embers_frames(k):
    base = scorch_tile(k)
    frames = []
    cracks = ((3, 4), (4, 5), (5, 5), (6, 6), (10, 11), (11, 12), (12, 12), (12, 13))
    for f in range(2):
        im = base.copy()
        for i, (x, y) in enumerate(cracks):
            hot = (i + f) % 2 == 0
            im.p[y][x] = k.role('pk2' if hot else 'pk1')
            if y + 1 < 16 and im.p[y + 1][x] not in (k.role('pk1'), k.role('pk2')):
                im.p[y + 1][x] = k.role('pk0')
        frames.append(im)
    return frames


def grave_soil_tile(k, seed=0):
    img = k.paint(P.speckle_ground({'dk': 'wg0', 'mid': 'wg1', 'base': 'gp1', 'lt': 'gp2', 'hi': 'dl2'},
                                   19 + seed, dots=5, pebbles=1))
    pts = ((3, 3), (11, 9), (6, 12)) if seed == 0 else ((10, 3), (2, 10), (13, 13))
    for (x, y) in pts:
        img.p[y][x] = k.role('dl3')
        img.p[y][(x + 1) % 16] = k.role('dl2')
        img.p[(y + 1) % 16][x] = k.role('pk0')
    return img


def mud_tile(k, puddle=False):
    img = k.paint(P.speckle_ground({'dk': 'wg0', 'mid': 'wg1', 'base': 'dm0', 'lt': 'dm1', 'hi': 'wg2'},
                                   23 + int(puddle), dots=7, pebbles=0))
    if puddle:
        for y in range(4, 8):
            for x in range(8, 13):
                if (x - 10) ** 2 + (y - 5.5) ** 2 <= 4.5:
                    img.p[y][x] = k.role('dm2' if x < 11 else 'dm1')
        img.p[5][9] = k.role('ws0')
        img.p[12][3] = k.role('ws0')
    return img


def moss_tile(k):
    return k.paint(P.grass({'dk': 'wg1', 'mid': 'wg2', 'base': 'dl2', 'lt': 'dl3', 'hi': 'wg4', 'out': 'wg0'},
                           29, tufts=3, flecks=4))


def deck_tile(k):
    img = Img(16, 16)
    PR.plank_fill(img, 0, 0, 15, 15, GR.WOOD, horizontal=True, seam='wd0', seed=3)
    return k.paint(img)


def snag_img(k):
    img = F.dead_tree(16, 32, ['wd0', 'wd1', 'wd2'], 'wd0', seed=4)
    for (x, y) in ((7, 22), (8, 24), (7, 26), (8, 28)):
        if img.get(x, y) is not None:
            img.set(x, y, 'pk1' if (y % 4 == 0) else 'pk2')
    return k.paint(img)


def gnarl_img(k):
    return k.paint(GO.twisted_tree(['wd1', 'wd2', 'wd3'], 'wd0', leaf=['dl1', 'dl2', 'dl3'], w=16, h=32, seed=3))


def cypress_img(k):
    img = F.round_tree('mid', ['wg1', 'wg2', 'dl2', 'dl3'], 'wd0', ['wd1', 'wd2', 'wd3'], 'wd0', seed=7)
    for (x, y0, n) in ((2, 13, 5), (5, 15, 4), (10, 14, 5), (13, 12, 4)):
        for dy in range(n):
            if y0 + dy < 30:
                img.set(x, y0 + dy, 'wg3' if dy < n - 1 else 'wg2')
    return k.paint(img)


def bone_gate_5x4(k):
    inner = k.paint(X.bone_gate(['gp2', 'gp4', 'wg5'], 'dm0', 'wg0', w=48, h=48))
    mound = k.paint(GO.barrow(['wg0', 'wg1', 'wg2', 'wg3', 'wg4'], 'wg0', w=80, h=64))
    out = Img(80, 64)
    for y in range(64):
        for x in range(80):
            if y >= 14:
                out.p[y][x] = mound.p[y][x]
    out.paste(inner, 16, 16)
    return out


def lantern_frames(k):
    base = k.img('lamp')
    dim = base.copy()
    hi, mid, lo = k.role('ln2'), k.role('ln1'), k.role('ln0')
    for y in range(16):
        for x in range(16):
            if dim.p[y][x] == hi:
                dim.p[y][x] = mid
            elif dim.p[y][x] == mid:
                dim.p[y][x] = lo
    return [base, dim]


def bell_1x2(k):
    img = Img(16, 32)
    for y in range(2, 9):
        half = 2 + (y - 2)
        for x in range(8 - half, 8 + half):
            img.set(x, y, 'sl3' if x < 8 else 'sl1')
    img.hline(2, 13, 9, 'sl0')
    for x in (3, 12):
        img.rect(x, 10, x + 1, 28, 'wd1')
        img.vline(x, 10, 28, 'wd2')
    for y in range(12, 21):
        half = 2 + (y - 12) // 3
        for x in range(8 - half, 8 + half):
            img.set(x, y, 'ln2' if x < 7 else ('ln1' if x < 9 else 'ln0'))
    img.hline(4, 11, 21, 'ln0')
    img.rect(2, 28, 13, 30, 'gs1')
    img.hline(2, 13, 28, 'gs3')
    return k.paint(img.outline('gs0'))


def memorial_2x2(k):
    pill = k.img('memorial')
    out = Img(32, 32)
    # symmetric plinth base at bottom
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
    grass = k.cells('grass')
    scorch = scorch_tile(k)
    gsoil = grave_soil_tile(k, 0)
    mud = mud_tile(k, False)
    moss = moss_tile(k)
    gn = gnarl_img(k)
    sn = snag_img(k)
    cy = cypress_img(k)
    face1 = k.img('cliff_face_single')
    face9 = k.img('cliff_face')
    terrain = {
        'ASH': grass, 'ASH2': k.cells('grass_b'), 'ASH3': k.cells('grass_c'),
        'ASH_GRASS': k.cells('tallgrass'),
        'SCORCH': scorch,
        'EMBERS': ('anim', embers_frames(k), 20),
        'COBBLE': k.paint(T.cobbles(['gs1', 'gs2', 'gs3', 'gs4'], 'gs0', seed=3)),
        'GRAVE_SOIL': gsoil, 'GRAVE_SOIL2': grave_soil_tile(k, 1),
        'GRAVE_BRUSH': k.cells('tallgrass'),
        'MUD': mud, 'MUD2': mud_tile(k, True),
        'MOSS': moss,
        'MIRE_REEDS': k.cells('tallgrass'),
        'DECK': deck_tile(k),
        'GNARL_TOP': ('overlay', gn.crop(0, 0, 16, 16), True),
        'GNARL_BOTTOM': ('overlay', gn.crop(0, 16, 16, 16), False),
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
        'HOUSE': CM.house(k, GR.HOUSE, 4, 4, 1, windows=[(42, 34)], chimney=12,
                          roof_style='slate', siding='stone'),
        'SHOP': CM.house(k, GR.HOUSE, 4, 4, 1, windows=[(42, 34)],
                         roof_style='slate', siding='stone', awning=(14, 54, ['sl1', 'ln1', 'sl3'])),
        'APOTHECARY': CM.house(k, GR.HOUSE, 4, 4, 1, windows=[(42, 34)], gable=True,
                               roof_style='slate', siding='stone', roof_h=28),
        'HEARTH': CM.hearth(k, GR.HOUSE, 5, 4, 2, ('ln2', 'ln1', 'ln0'),
                            windows=[(8, 6), (60, 6)], roof_style='slate', siding='stone'),
        'CRYPT_HALL': CM.house(k, GR.HOUSE, 5, 4, 2, windows=[(8, 8), (60, 8)], gable=True,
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
    elev = CM.elev(k, grass, ('gs5', 'gs4', 'gs1', 'gs0', 'gs3'), rock_out='gs0', rock_dk='gs1')
    elev['deck_h'] = k.paint(PR.bridge_h(GR.WOOD, 'wd0'))
    elev['deck_v'] = k.paint(PR.bridge_v(GR.WOOD, 'wd0'))
    return {
        'set': SET,
        'terrain': terrain,
        'water': k.frames('mere')[:3], 'water_period': 20,
        'path': k.img('road'),
        'blends': {
            'SCORCH': CM.blend_block(k, scorch, grass, rim_in='wg0', rim_out='wg1', seed=3),
            'MOSS': CM.blend_block(k, moss, grass, rim_out='wg1', seed=5),
            'GRAVE_SOIL': CM.blend_block(k, gsoil, grass, rim_out='wg1', seed=7),
            'MUD': CM.blend_block(k, mud, grass, rim_in='wg0', rim_out='wg1', seed=9),
        },
        'stamps': stamps,
        'elev': elev,
        'grass_colors': {
            'grm_straw_hi': 'wg5', 'grm_straw': 'wg4', 'grm_straw_dk': 'wg3',
            'grm_ash_hi': 'wg5', 'grm_ash_lt': 'wg4', 'grm_ash_md': 'wg2',
            'grm_ash_dk': 'wg1', 'grm_ash_dkr': 'wg0', 'grm_soot': 'wg0',
            'grm_bone': 'gp4', 'grm_rust': 'pk1', 'grm_emb_dk': 'pk0',
            'grm_reed_hi': 'dl3', 'grm_reed': 'dl2',
            'grm_moss_hi': 'wg5', 'grm_moss_dk': 'wg1',
            'grm_mud_dk': 'dm1', 'grm_peat': 'dm0', 'grm_mud': 'dm2',
            'grm_wisp': 'ws0', 'grm_wisp_hi': 'ws1',
        },
        'decor': decor,
    }
