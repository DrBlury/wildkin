"""CITY (Lumen City) drawn from tiles2 `city`."""

import math

from core import Img
import terrain as T
import flora as F
import props as PR
import townprops as TP
import buildings as B
import farmart as FA
import cityart as CT
import extras as X
import sets.city as CTY

from .load import kit, over, minus
from . import common as CM

SET = 'city'


def _pave_grate(k):
    img = k.cells('pavement').copy()
    for y in range(4, 12):
        for x in range(3, 13):
            if y in (4, 11) or x in (3, 12):
                r = 'pv0'
            elif y % 2 == 1:
                r = 'pv1'
            else:
                r = 'pv0'
            img.p[y][x] = k.role(r)
    for x in range(4, 13):
        img.p[12][x] = k.role('pv4')
    return img


def _wall_top(k):
    img = Img(16, 16)
    for y in range(16):
        for x in range(16):
            lx = (x + (8 if y >= 8 else 0)) % 16
            if y in (7, 15) or lx == 15:
                r = 'pv0'
            elif y in (0, 8) or lx == 0:
                r = 'pv4'
            else:
                r = 'pv3' if (x + y * 3) % 7 else 'pv2'
            img.p[y][x] = k.role(r)
    return img


def _wall_face(k):
    img = Img(16, 16)
    for y in range(16):
        for x in range(16):
            row = y // 5
            lx = (x + (8 if row % 2 else 0)) % 16
            ly = y % 5
            if ly == 4 or lx == 15:
                r = 'pv0'
            elif ly == 0 or lx == 0:
                r = 'pv3'
            else:
                r = 'pv2' if y < 12 else 'pv1'
            img.p[y][x] = k.role(r)
    for x in range(16):
        img.p[15][x] = k.role('pv0')
    return img


def _city_elev(k, pave):
    """Stone retaining walls, rims, stairs, ledges, and stone bridge decks."""
    import elevation as EL
    rock = ['pv0', 'pv1', 'pv2', 'pv3', 'pv4']
    face_tex = T.lump_texture(rock, 32, 32, 1, rx=5.5, ry=4.2, sx=8, sy=6.5)
    rim_full = k.paint(T.cliff_rim(pave, pave, rock, 'pv0', face_tex=face_tex, bevel='pv4', drip='pv1'))
    rim = minus(rim_full, pave)
    face9 = k.paint(T.cliff_face(rock, 'pv0', pave, tufts=['pv4', 'pv3'], tex=face_tex))
    face1 = k.paint(T.cliff_face_single(rock, 'pv0', pave, face_tex, tufts=['pv4', 'pv3']))
    st = k.paint(T.stairs('pv4', 'pv3', 'pv1', 'pv0', 'pv2', 1, 1))
    st = over(Img(16, 16), st)
    stw = st.rot90()
    ste = stw.flip_h()
    ledge = minus(k.paint(T.ledge_block(pave, ['pv4', 'pv3', 'pv2', 'pv1', 'pv0', 'pv1'])), pave)
    deck_map = {'d_out': 'pv0', 'd_hi': 'pv4', 'd_lt': 'pv3', 'd_base': 'pv2', 'd_dk': 'pv1', 'd_dkr': 'pv0'}
    # Pack 4x2 deck variants (48x32 and 32x48) compatible with CM.elev_art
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
    return {
        'rim': rim, 'face9': face9, 'face1': face1,
        'stairs': [st, st, stw, ste],
        'deck_h': dh, 'deck_v': dv,
        'mouth': CM.mouth(CM.cell_of(face1, 1, 0), k.role('pv0'), k.role('pv1')),
        'ledge': ledge, 'shadow': CM.shadow(k.role('pv1')),
    }


def _row_houses_7x4(k):
    """7x4 terrace of two brick/slate houses with doors at col 1 and col 5."""
    st = CTY.SLATE
    img = B.house(112, 64, st, door_at=24, windows=[(42, 4), (60, 4), (42, 18), (60, 18), (8, 4), (96, 4)],
                  roof_style='slate', storeys=2, beams=True, chimney=52)
    # Add second door at col 5 (x=88 centre)
    B._door(img, 88 - 5, 64 - 3 - 15, 10, 15, st)
    return k.paint(img.outline(st['out']))


def _bike_1x1(k):
    img = Img(16, 16)
    for cx in (4, 11):
        img.ellipse(cx, 11, 2.5, 2.5, 'm0')
        img.set(cx, 11, 'm2')
    img.line(4, 11, 7, 6, 'm2')
    img.line(7, 6, 11, 6, 'm2')
    img.line(11, 6, 11, 11, 'm2')
    img.line(7, 6, 8, 11, 'm1')
    img.hline(5, 7, 5, 'm0')
    img.hline(10, 12, 5, 'm0')
    return k.paint(img.outline('m0'))


def _cafe_table_1x2(k):
    img = Img(16, 32)
    for y in range(3, 10):
        half = 2 + (y - 3) * 0.9
        for x in range(int(8 - half), int(8 + half)):
            img.set(x, y, 'fw' if ((x - 8) // 2) % 2 else 'fr')
    img.hline(2, 13, 10, 'm0')
    img.vline(8, 10, 22, 'm1')
    img.ellipse(8, 22, 5, 2.2, 'pv3')
    img.ellipse(7.5, 21.5, 3.5, 1.5, 'fw')
    img.vline(8, 24, 28, 'm0')
    for x in (2, 13):
        img.rect(x, 22, x + 1, 28, 'm1')
    return k.paint(img.outline('m0'))


def _small_fountain_2x2(k, f):
    return k.paint(TP.fountain(['pv1', 'pv1', 'pv2', 'pv3'], ['cw1', 'cw2', 'cw4', 'cw5'], 'pv0', f, w=32, h=32))


def art(ctx):
    k = kit(SET)
    # Give Bank 7 room for animated grass flowers alongside tram rails
    banks = [list(b) for b in k.banks]
    banks[7] = [k.role(r) for r in ('rd0', 'rd1', 'rd2', 'rd3', 'm0', 'm1', 'm2',
                                     'g1', 'g2', 'g3', 'g4', 'g5', 'fr', 'fy', 'fw')]

    pave = k.cells('pavement')
    road = k.cells('road')
    lawn = k.cells('lawn')
    forest = CM.forest_render(k, ['t0', 't1', 't2', 't3', 't4', 't5'], 't0', ['k1', 'k2', 'k3'], 'k0', seed=1)
    fl_red = [k.paint(F.flower_patch(lawn, 'fr', 'fr', 'fy', 'g2', frame=f, seed=5, kind='daisy'))
              for f in range(2)]
    fl_yel = [k.paint(F.flower_patch(lawn, 'fy', 'g2', 'fw', 'g2', frame=f, seed=9, kind='daisy'))
              for f in range(2)]

    terrain = {
        'PAVE': pave,
        'PAVE2': _pave_grate(k),
        'COBBLE': k.paint(T.cobbles(['pv1', 'pv2', 'pv3', 'pv4'], 'pv0', seed=3)),
        'PLAZA': k.cells('pavement_b'),
        'GRASS': lawn,
        'GRASS2': k.cells('lawn_b'),
        'GRASS3': k.cells('lawn_c'),
        'GRASS_C': k.cells('lawn_d'),
        'TALLGRASS': k.cells('lawn_b'),
        'FLOWER_RED': ('anim', fl_red, 32),
        'FLOWER_YELLOW': ('anim', fl_yel, 32),
        'TREE_TOP': ('mass', 'forest'),
        'TREE_BOTTOM': ('mass', 'forest'),
        'WALL_TOP': _wall_top(k),
        'WALL': _wall_face(k),
    }

    stamps = {
        'HEARTH': CM.hearth(k, CTY.CLAY, 6, 4, 3, ('gl2', 'ra4', 'ra2'), roof_style='tile',
                            siding='stone', windows=[(8, 6), (76, 6)]),
        'MARKET': CM.house(k, CTY.COPPER, 8, 4, 4, roof_style='shingle', siding='brick',
                           windows=[(8, 8), (24, 8), (92, 8), (108, 8)],
                           awning=(44, 83, ['cu1', 'bk2', 'cu3'])),
        'VOLT_HALL': CM.house(k, CTY.SLATE, 9, 5, 4, roof_style='slate', siding='plaster',
                              storeys=2, beams=True, door_w=16, windows='auto'),
        'WORKS': CM.house(k, CTY.CLAY, 8, 4, 3, roof_style='tile', siding='stone',
                          chimney=104, windows='auto'),
        'BIKE_SHOP': CM.house(k, CTY.COPPER, 5, 4, 3, roof_style='shingle', siding='brick',
                              windows=[(6, 8), (22, 8)], awning=(42, 70, ['cu1', 'bk2', 'cu3'])),
        'INN': CM.house(k, CTY.CLAY, 6, 4, 3, roof_style='tile', siding='stone',
                        beams=True, chimney=12, windows='auto'),
        'HOUSE_A': CM.house(k, CTY.CLAY, 5, 4, 2, roof_style='tile', siding='stone', windows='auto'),
        'HOUSE_B': CM.house(k, CTY.COPPER, 5, 4, 2, roof_style='shingle', siding='brick', windows='auto'),
        'HOUSE_C': CM.house(k, CTY.SLATE, 4, 4, 1, roof_style='slate', siding='plaster', windows='auto'),
        'ROW_HOUSES': _row_houses_7x4(k),
        'CLOCK_TOWER': k.img('clock_tower'),
    }

    wood = ['k1', 'k2', 'k3', 'k4']
    leaf = ['t0', 't1', 't2', 't3', 't4', 't5']
    stone_pv = ['pv0', 'pv1', 'pv2', 'pv3', 'pv4']
    beacon_2x3 = []
    for f in range(2):
        im = Img(32, 48)
        im.paste(k.img('beacon', f), 8, 0)
        beacon_2x3.append(im)
    coil_1x2 = [k.paint(CT.tesla_beacon(CTY.METAL, ['k1', 'el0', 'el1'], ['el2', 'el3'], 'm0', f, h=32))
                for f in range(2)]
    stone_lantern = [k.paint(X.stone_lantern(['pv1', 'pv2', 'pv3'], ['el0', 'el1'], 'm0'))
                     for _ in range(2)]
    stone_lantern[1].set(7, 9, k.role('el1'))
    stone_lantern[1].set(8, 10, k.role('el0'))

    decor = CM.decor_table(k, ctx.decor, {
        'SIGNPOST': 'street_sign@0,1',
        'MAILBOX': k.paint(TP.mailbox('fr', 'k2', ['k1', 'k2', 'k2'], 'm0', 'fw')),
        'FENCE': 'railing@2,0',
        'FENCE_END': 'railing@0,0',
        'ROCK': k.paint(PR.small_rock(stone_pv, 'pv0', 1)),
        'BUSH': 'hedge_bush',
        'BENCH': 'bench',
        'BARREL': 'barrel',
        'CRATE': 'crate',
        'CRATE_STACK': k.paint(X.crate_stack(wood, 'k0')),
        'SACKS': k.paint(TP.sacks(['k2', 'k3', 'k4'], 'k0', 'k1')),
        'FLOWER_POT': 'flower_pot',
        'PLANTER': k.paint(TP.planter(wood, 'k0', leaf[1:], ['fr', 'fp', 'fy'], 'k0')),
        'MARKET_STALL': k.paint(TP.market_stall(wood, ['fr', 'fw', 'fr'],
                                                [('k2', 'fy', 'fw'), ('fr', 'fp', 'fw')], 'k0')),
        'LANTERN_POST': 'lamp',
        'STONE_LANTERN': (stone_lantern, 20),
        'BIG_TREE': 'tree',
        'HEDGE': CM.hedge_piece(k, leaf, 't0', 3, 't1', {(-1, 0), (1, 0)}),
        'HEDGE_END': CM.hedge_piece(k, leaf, 't0', 3, 't1', {(-1, 0)}),
        'PEBBLES': k.paint(PR.pebbles(stone_pv, 'pv0', 5)),
        'FALLEN_LEAVES': k.paint(X.fallen_leaves(['k3', 'fr', 'fy'])),
        'SMALL_FLOWERS': k.paint(X.small_flowers(['fr', 'fy', 'fw'], 't1')),
        'LILY_PADS': k.paint(F.lily_pad(['t2', 't3', 't4'], 't0', ('fp', 'fw'))),
        'BRIDGE_H': CM.bridge_cell_h(k.paint(PR.bridge_h(wood, 'k0'))),
        'BRIDGE_V': CM.bridge_cell_v(k.paint(PR.bridge_v(wood, 'k0'))),
        'FOUNTAIN': ([_small_fountain_2x2(k, f) for f in range(3)], 10),
        'NOTICE_BOARD': k.paint(PR.notice_board(wood, 'k0', 'fw', 'k3', 'fr')),
        'CART': CM.at_bottom(k.paint(TP.cart(wood, ['k0', 'k2'], 'k0', load=[('k3', 'fy', 'fw')])), 2, 2),
        'SIGN_ARROW': k.paint(PR.arrow_sign(wood, 'k0')),
        'BEEHIVE': k.paint(FA.beehive(['k2', 'k3', 'k4'], ['k1', 'k2', 'k3'], 'k0', 'fy')),
        'CITY_LAMP': k.img('lamp', 0),
        'TESLA_COIL': (coil_1x2, 8),
        'PARKED_BIKE': _bike_1x1(k),
        'CAFE_TABLE': _cafe_table_1x2(k),
        'RAILING': 'railing@2,0',
        'BEACON': (beacon_2x3, 6),
    })

    return {
        'set': SET,
        'banks': banks,
        'terrain': terrain,
        'add_terrain': ['GRASS_C'],
        'ground': ['GRASS_C'],
        'legend': {'g': [('GRASS', 9), ('GRASS2', 3), ('GRASS_C', 3), ('GRASS3', 1)]},
        'water': k.frames('canal'), 'water_period': 16,
        'path': CM.blend_block(k, road, pave, rim_in='pv0', rim_out='pv1', lip='pv4',
                               seed=1, E=3.0, amp=0.0, R=1.0),
        'blends': {'GRASS': k.img('lawn_bed')},
        'stamps': stamps,
        'masses': {'forest': CM.forest_mass(forest)},
        'elev': _city_elev(k, pave),
        'grass_colors': {'g_hi': 'g5', 'g_lt': 'g4', 'g_base': 'g3', 'g_mid': 'g2', 'g_dk': 'g1', 'g_dkr': 'g0'},
        'decor': decor,
    }
