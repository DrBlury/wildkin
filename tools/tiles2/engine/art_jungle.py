"""JUNGLE (Rootcoil Jungle, Canopy Hearth) drawn from tiles2 `jungle`."""

from core import Img, hash32
import paint as P
import props as PR
import flora as F
import extras as X
import jungleart as J
import sets.jungle as JU

from .load import kit, over
from . import common as CM

SET = 'jungle'


def roots_tile(k):
    img = k.cells('loam').copy()
    for y in (4, 10, 14):
        for x in range(16):
            yy = (y + (1 if (x // 4) % 2 else 0)) % 16
            img.p[yy][x] = k.role('md2' if yy == y else 'md1')
            img.p[(yy + 1) % 16][x] = k.role('md0')
    return img


def canopy_tile(k):
    img = k.cells('forest', 1, 1).copy()
    dark = k.role('jl0')
    for y in range(16):
        for x in range(16):
            if img.p[y][x] is None:
                img.p[y][x] = dark
    return img


def vine_wall_tile(k):
    base = canopy_tile(k)
    vines = k.cells('vines', 0, 0)
    return over(base, vines)


def platform_tile(k):
    img = Img(16, 16)
    for y in range(16):
        for x in range(16):
            row = y % 4
            if row == 3 or (x + (y // 4) * 5) % 8 == 0:
                c = 'k0'
            elif row == 0:
                c = 'k4' if (hash32(x, y, 5) & 3) else 'k3'
            else:
                c = 'k3' if (x + y) % 3 else 'k2'
            img.p[y][x] = c
    return k.paint(img)


def door_tile(k):
    img = Img(16, 16, 'wv1')
    for y in range(4, 15):
        for x in range(3, 13):
            edge = x in (3, 12) or y in (4, 14)
            img.p[y][x] = 'k0' if edge else ('wv2' if y % 3 else 'wv1')
    img.p[9][10] = 'wv3'
    img.p[10][10] = 'wv3'
    for x in range(3, 13):
        img.p[15][x] = 'wv3'
    return k.paint(img)


def buttress_2x3(k):
    img = Img(32, 48)
    for side in (-1, 1):
        for s in (5, 9, 13):
            for t in range(14):
                u = t / 13.0
                x = 16 + side * (1.5 + s * u ** 1.5)
                y = 32 + t
                img.set(int(x), int(y), 'k2' if side < 0 else 'k1')
                img.set(int(x - side), int(y), 'k3')
    F.trunk(img, 16, 20, 45, 5, JU.BARK, 'k0', roots=2, seed=4)
    cl = [(16, 12, 9), (8, 15, 7), (24, 15, 7), (12, 7, 6), (20, 7, 6), (16, 19, 8)]
    crown = P.clump_crown(32, 48, cl, JU.LEAF, 'jl0', seed=4, gdark=0.45)
    img.paste(crown, 0, 0)
    return k.paint(img.outline('k0'))


def canopy_3x2(k):
    cl = [(11, 16, 10), (24, 11, 12), (37, 17, 10), (18, 19, 9), (30, 19, 9)]
    return k.paint(P.clump_crown(48, 32, cl, JU.LEAF, 'jl0', seed=5, gdark=0.45))


def root_bridge_2x1(k):
    img = Img(32, 16)
    for dy, y0 in enumerate((4, 7, 10)):
        for x in range(1, 31):
            y = y0 + (1 if (x + dy * 3) % 10 < 5 else 0)
            img.set(x, y - 1, 'k0')
            img.set(x, y, 'k3' if (x + dy) % 4 else 'k2')
            img.set(x, y + 1, 'k2' if (x + dy) % 3 else 'k1')
            img.set(x, y + 2, 'k0')
    for x in range(3, 29, 6):
        img.set(x, 4, 'jl3')
        img.set(x + 2, 10, 'jl3')
    return k.paint(img)


def art(ctx):
    k = kit(SET)
    loam = k.cells('loam')
    terrain = {
        'LOAM': loam,
        'LOAM2': k.cells('loam_b'),
        'ROOTS': roots_tile(k),
        'THICKET': k.cells('thicket'),
        'BOULDER': over(loam, k.img('rock')),
        'CANOPY': canopy_tile(k),
        'VINE_WALL': vine_wall_tile(k),
        'PLATFORM': platform_tile(k),
        'DOOR': door_tile(k),
    }
    decor = CM.decor_table(k, ctx.decor, {
        'JUNGLE_WAYPOST': 'waypost',
        'JUNGLE_BUTTRESS': buttress_2x3(k),
        'JUNGLE_VINES': 'vines',
        'JUNGLE_CANOPY': canopy_3x2(k),
        'JUNGLE_WOVEN_HUT': 'stilt_hut',
        'JUNGLE_ORCHID': 'orchid',
        'JUNGLE_ROOT_BRIDGE': root_bridge_2x1(k),
    })
    elev = CM.elev(k, loam, ('ms3', 'ms2', 'ms0', 'jg0', 'ms1'), rock_out='ms0', rock_dk='ms1')
    elev['deck_h'] = k.paint(PR.bridge_h(JU.WOOD, 'k0'))
    elev['deck_v'] = k.paint(PR.bridge_v(JU.WOOD, 'k0'))
    return {
        'set': SET,
        'terrain': terrain,
        'water': k.frames('river')[:3], 'water_period': 18,
        'path': k.img('mud_path'),
        'stamps': {},
        'elev': elev,
        'decor': decor,
    }
