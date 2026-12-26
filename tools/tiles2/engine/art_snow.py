"""SNOW (Frostpine, Frosthollow, Whitecrown, Sky Isle, Rime Hall) from tiles2 `snow`."""

from core import Img
import terrain as T
import flora as F
import props as PR
import townprops as TP
import buildings as B
import snowart as SN
import dungeonart as DG
import interiorart as IN
import farmart as FA
import extras as X
import sets.snow as S

from .load import kit, over, rmxp_quad
from . import common as CM

SET = 'snow'

WOOD = ['k1', 'k2', 'k3', 'k4']
ROCK = ['b1', 'b2', 'b3', 'b4', 'b5']
HALL_STYLE = {
    'out': 'b0',
    'roof': ['ic1', 'ic2', 'sn4', 'sn5', 'sn5'],
    'wall': ['b2', 'b3', 'b4'],
    'trim': ['b0', 'b1', 'b2'],
    'glass': ['ic1', 'ic2', 'ic3'],
    'found': ['b0', 'b1', 'b2'],
    'chimney': ['b0', 'b1', 'b2'],
    'door': ['ic0', 'ic1', 'ic2'],
}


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


def _snow_cave_mouth(k):
    """48x32 (3x2) cave opening in a snow-capped granite face."""
    face1 = k.cells('cliff_face_single', 1, 0)
    face9 = k.cells('cliff_face', 1, 1)
    img = Img(48, 32)
    for cx in range(3):
        img.paste(face1, cx * 16, 0)
        img.paste(face9, cx * 16, 16)
    dark, rim, hi = k.role('b0'), k.role('b2'), k.role('b4')
    for y in range(8, 32):
        for x in range(12, 36):
            dx = (x + 0.5 - 24.0) / 11.0
            dy = (y + 0.5 - 32.0) / 22.0
            d = dx * dx + dy * dy
            if d < 1.0:
                img.p[y][x] = dark
            elif d < 1.25:
                img.p[y][x] = hi if x < 24 else rim
    return img


def _hall_mat(k, floor):
    mat = k.paint(IN.door_mat(['ic0', 'ic1', 'ic2'], 'b0'))
    return over(floor, mat)


def _ice_rock(k, ice):
    rock = k.paint(PR.small_rock(['b0', 'b1', 'b2', 'b3', 'b4'], 'b0', 7))
    return over(ice, rock)


def _frozen_tree(k):
    img = k.paint(F.dead_tree(32, 32, ['k1', 'k2', 'k3'], 'k0', seed=9))
    out = Img(16, 32)
    out.paste(img.crop(8, 0, 16, 32), 0, 0)
    return out


def _steam_1x1(k, f):
    return k.cells('steam', 0, 0, 1, 1, f)


def art(ctx):
    k = kit(SET)
    snow = k.cells('snow')
    ice = k.cells('ice')
    ice_patch = k.img('ice_patch')
    pines = CM.forest_render(k, ['p0', 'p1', 'p2', 'p3', 'p4'], 'p0', ['k1', 'k2', 'k3'], 'k0',
                             seed=2, r=4.8, snow=('sn5', 'sn3'))
    face1 = k.img('cliff_face_single')
    face9 = k.img('cliff_face')
    crag = over(snow, k.cells('snowbank', 4, 2))
    cloud = k.paint(SN.snow_ground(['sn2', 'sn3', 'sn4', 'sn5', 'sn5'], 21, sparkle=0))
    stone = k.paint(T.flagstones(['b1', 'b2', 'b3', 'b4'], seed=3))
    hall_floor = k.paint(DG.floor_slabs(['b1', 'b2', 'b3', 'b4'], seed=4))
    hall_wall_full = k.paint(IN.wall_face(['ic1', 'ic2', 'ic3'], ['b1', 'b2', 'b3'], ['b0', 'b1'], pattern='brick'))

    terrain = {
        'SNOW': snow,
        'SNOW2': k.cells('snow_b'),
        'SNOW3': k.cells('snow_c'),
        'SNOW_D': k.cells('snow_d'),
        'DRIFT': k.cells('tundra'),
        'PINE_TOP': ('mass', 'pines'),
        'PINE_BOTTOM': ('mass', 'pines'),
        'LEDGE': k.cells('ledge', 1, 0),
        'LEDGE_L': k.cells('ledge', 0, 0),
        'LEDGE_R': k.cells('ledge', 2, 0),
        'CLIFF': CM.cell_of(face1, 1, 0),
        'CLIFF_FACE': CM.cell_of(face9, 1, 1),
        'CRAG': crag,
        'STONE': stone,
        'ICE': ice,
        'ICE_N': _rmxp_border_cell(ice_patch, 1, 0, 0, 0),
        'ICE_S': _rmxp_border_cell(ice_patch, 0, 1, 0, 0),
        'ICE_W': _rmxp_border_cell(ice_patch, 0, 0, 1, 0),
        'ICE_E': _rmxp_border_cell(ice_patch, 0, 0, 0, 1),
        'ICE_NW': _rmxp_border_cell(ice_patch, 1, 0, 1, 0),
        'ICE_NE': _rmxp_border_cell(ice_patch, 1, 0, 0, 1),
        'ICE_SW': _rmxp_border_cell(ice_patch, 0, 1, 1, 0),
        'ICE_SE': _rmxp_border_cell(ice_patch, 0, 1, 0, 1),
        'ICE_ROCK': _ice_rock(k, ice),
        'CLOUD': cloud,
        'HALL_FLOOR': hall_floor,
        'HALL_WALL_TOP': hall_wall_full.crop(0, 0, 16, 16),
        'HALL_WALL': hall_wall_full.crop(0, 16, 16, 16),
        'HALL_MAT': _hall_mat(k, hall_floor),
        'VOID': Img(16, 16, k.role('b0')),
    }

    stamps = {
        'HOUSE': CM.house(k, S.LOG, 5, 4, 2, windows=[(8, 6), (58, 6)], chimney=58, roof_style='snow', siding='log'),
        'HEARTH': CM.hearth(k, S.LOG, 5, 4, 2, ('gw2', 'gw1', 'fr'), windows=[(6, 6), (62, 6)],
                            roof_style='snow', siding='log'),
        'SHOP': CM.house(k, S.LOG, 5, 4, 2, windows=[(6, 8), (62, 8)], roof_style='snow', siding='log',
                         awning=(24, 55, ['sn2', 'sn4', 'sn5'])),
        'BATHS': CM.house(k, S.LOG, 5, 4, 2, windows=[(6, 6), (62, 6)], gable=True, roof_style='snow',
                          siding='log', door_w=12),
        'HALL': CM.house(k, HALL_STYLE, 7, 5, 3, windows='auto', roof_style='snow', siding='stone',
                         storeys=2, beams=True, door_w=16),
        'CAVE': _snow_cave_mouth(k),
    }

    bh = k.paint(PR.bridge_h(WOOD, 'k0'))
    bv = k.paint(PR.bridge_v(WOOD, 'k0'))
    elev = CM.elev(k, snow, ('sn5', 'sn4', 'b2', 'b0', 'b3'), rock_out='b0', rock_dk='b1')
    elev['deck_h'] = bh
    elev['deck_v'] = bv

    dock = k.paint(PR.dock_block(WOOD, 'k0', 'k0'))
    decor = CM.decor_table(k, ctx.decor, {
        'AURORA_STONE': ([k.img('aurora_stone', f) for f in range(min(3, k.nframes('aurora_stone')))], 16),
        'BARREL': 'barrel',
        'BENCH': k.paint(TP.bench(['k1', 'k2', 'k3'], ['b1', 'b2', 'b3'], 'b0')),
        'BOULDER': 'boulder',
        'BRIDGE_H': CM.bridge_cell_h(bh),
        'BRIDGE_V': CM.bridge_cell_v(bv),
        'CAMPFIRE': ([k.paint(PR.campfire(WOOD, 'k0', ('gw2', 'gw1', 'fr'), f)) for f in range(3)], 10),
        'CART': CM.at_bottom(k.paint(TP.cart(WOOD, ['k0', 'k2'], 'k0', load=[['k2', 'k3', 'k4']])), 2, 2),
        'CLOTHESLINE': k.paint(TP.clothesline(['k1', 'k2', 'k3'], 'sn3',
                                              [['fr', 'fr', 'gw2'], ['sn2', 'sn3', 'sn4'], ['k2', 'k3', 'k4']], 'k0', w=32).crop(0, 8, 32, 16)),
        'CRATE': 'crate',
        'CRATE_STACK': k.paint(X.crate_stack(WOOD, 'k0')),
        'DOCK': CM.cell_of(dock, 1, 1),
        'DOCK_EDGE': CM.cell_of(dock, 1, 2),
        'DOCK_POST': CM.cell_of(dock, 0, 2),
        'FENCE': 'fence@2,0',
        'FENCE_END': 'fence@0,0',
        'FROST_BANNER': 'frost_banner',
        'FROZEN_TREE': _frozen_tree(k),
        'GATE': 'fence@3,1',
        'HAY_BALE': k.paint(FA.hay_round(['gw0', 'gw1', 'gw2'], 'k0')),
        'HOT_SPRING': ([k.paint(SN.hot_spring(['hs0', 'hs1', 'hs2'], ['b0', 'b2', 'b3', 'b4'],
                                              'sn5', 'b0', f, w=64, h=48)) for f in range(3)], 16),
        'ICE_BLOCKS': 'ice_blocks',
        'ICE_CRYSTAL': k.paint(SN.ice_crystal(['ic0', 'ic1', 'ic2', 'ic3'], 'ic0', w=16, h=16)),
        'ICE_STATUE': k.paint(X.ice_statue(['ic0', 'ic1', 'ic2', 'ic3'], 'ic0', ['b1', 'b2', 'b3'])).crop(8, 16, 16, 32),
        'KIN_STATUE': k.paint(TP.statue(['b1', 'b2', 'b3', 'b4'], 'b0', ['b0', 'b1', 'b2'])).crop(8, 16, 16, 32),
        'LAMP': 'lamp',
        'LANTERN_POST': k.paint(TP.lamp_post(['b1', 'b2', 'b3'], 'b0', ['fo', 'fo', 'sn5'])),
        'LOG': 'woodpile',
        'NOTICE_BOARD': k.paint(PR.notice_board(WOOD, 'k0', 'sn5', 'sn3', 'fr')),
        'PEBBLES': 'pebbles',
        'PICNIC_TABLE': k.paint(X.picnic_table(['k1', 'k2', 'k3'], 'k0')),
        'RIME_PILLAR': k.cells('rime_pillar', 0, 0, 1, 2),
        'ROCK': 'rock',
        'SACKS': k.paint(TP.sacks(['sn2', 'sn3', 'sn4'], 'k0', 'k1')),
        'SHRINE': k.paint(X.shrine(['k1', 'k2', 'k3'], ['b1', 'b2', 'b3'], ['b1', 'b2', 'b3'], 'fr', 'b0', w=16, h=32)),
        'SIGNPOST': 'signpost',
        'SIGN_ARROW': k.paint(PR.arrow_sign(WOOD, 'k0')),
        'SKI_RACK': 'ski_rack@0,1',
        'SKY_ARCH': k.paint(X.sky_arch(['b1', 'b2', 'b3'], ['ic0', 'ic1', 'ic2', 'ic3'], 'b0', w=48, h=32)),
        'SLED': 'sled@0,0',
        'SNOWMAN': 'snowman',
        'SNOW_CAIRN': 'cairn',
        'STEAM': ([_steam_1x1(k, f) for f in range(3)], 12),
        'STONE_LANTERN': k.paint(X.stone_lantern(['b1', 'b2', 'b3'], ['fo', 'sn5'], 'b0')),
        'STUMP': k.paint(F.dead_tree(16, 16, ['k1', 'k2', 'k3'], 'k0', seed=4)),
        'TELESCOPE': k.paint(X.telescope(['b1', 'b2', 'b3'], ['k1', 'k2', 'k3'], 'b0')),
        'WASH_BUCKET': 'wash_bucket',
        'WATER_TROUGH': k.paint(TP.trough(WOOD, ['sn1', 'sn2', 'sn4'], 'k0')),
        'WEATHER_VANE': k.paint(TP.weather_vane(['b1', 'b2', 'b3'], 'b0', 'fr')),
        'WELL': k.paint(TP.well(['b1', 'b2', 'b3', 'b4'], ['k1', 'k2', 'k3'], ['b3', 'b4', 'sn5'],
                                'b0', ['b0', 'b1', 'b2', 'b3'])),
        'WOLF_STATUE': k.paint(X.wolf_statue(['b1', 'b2', 'b3', 'b4'], 'b0', ['b0', 'b1', 'b2'])).crop(8, 16, 16, 32),
        'WOODPILE': 'woodpile',
    })

    return {
        'set': SET,
        'terrain': terrain,
        'add_terrain': ['SNOW_D'],
        'ground': ['SNOW_D'],
        'legend': {'.': [('SNOW', 9), ('SNOW2', 3), ('SNOW_D', 2), ('SNOW3', 2)]},
        'water': k.frames('lake')[:3],
        'water_period': 18,
        'path': k.img('trail'),
        'stamps': stamps,
        'masses': {'pines': CM.forest_mass(pines, 'PINE_TOP', 'PINE_BOTTOM')},
        'elev': elev,
        'grass_colors': {
            'fg_hi': 'mo3', 'fg_base': 'mo2', 'fg_dk': 'mo1', 'fg_dkr': 'sn0',
            'sn_hi': 'sn5', 'sn_lt': 'sn4', 'sn_mid': 'sn2', 'sn_dk': 'sn1',
        },
        'decor': decor,
    }
