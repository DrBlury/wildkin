"""TIDE (Current Hall, Drowned Bell, Reed Tunnel) from tiles2 `tide`."""

import math
from core import Img
import props as PR
import dungeonart as DG
import interiorart as IN
import desertart as DS

from .load import kit, over
from . import common as CM

SET = 'tide'


def _porthole(k):
    """Masonry wall with a bronze-rimmed porthole (Bank 4)."""
    img = k.paint(DG.masonry(['ts0', 'ts1', 'ts2', 'ts3'], w=16, h=16, bw=16, bh=8, seed=4))
    cx, cy = 8.0, 8.0
    out, br0, br1, br2 = k.role('ts0'), k.role('br0'), k.role('br1'), k.role('br2')
    w0, w1, w2 = k.role('ts1'), k.role('tw4'), k.role('tw5')
    for y in range(16):
        for x in range(16):
            d = math.hypot(x + 0.5 - cx, y + 0.5 - cy)
            if d > 6.5:
                continue
            if d > 5.7:
                img.p[y][x] = out
            elif d > 4.2:
                img.p[y][x] = br2 if (x + y) < 15 else br1 if x < 11 else br0
            elif d > 3.5:
                img.p[y][x] = out
            else:
                img.p[y][x] = w2 if (x + y) < 14 and y < 7 else (w1 if y < 10 else w0)
    return img


def _glow_pool_frames(k):
    """3-frame bioluminescent pool in Bank 3."""
    ts0, ts1, tw3, tw4, tw5, gc = (k.role(r) for r in ('ts0', 'ts1', 'tw3', 'tw4', 'tw5', 'gc'))
    base = Img(16, 16, ts0)
    for y in range(16):
        for x in range(16):
            if (x + y * 3) % 7 == 0:
                base.p[y][x] = ts1
            elif (x * 5 + y * 2) % 13 == 0:
                base.p[y][x] = tw3
    specks = [(2, 2), (6, 5), (11, 3), (14, 7), (3, 9), (8, 11), (12, 13), (5, 14), (9, 8)]
    frames = []
    for f in range(3):
        img = base.copy()
        for i, (x, y) in enumerate(specks):
            p = (i + f) % 3
            if p == 0:
                img.p[y][x] = tw5
                if x + 1 < 16:
                    img.p[y][x + 1] = gc
            elif p == 1:
                img.p[y][x] = gc
            else:
                img.p[y][x] = tw4
        frames.append(img)
    return frames


def _whale_carving_3x2(k):
    """48x32 star-whale relief carving on wet temple stone (Bank 4)."""
    img = Img(48, 32)
    out, dk, mid, lt, hi = k.role('ts0'), k.role('ts1'), k.role('ts2'), k.role('ts3'), k.role('ts4')
    eye, star = k.role('tw5'), k.role('gc')
    for y in range(2, 30):
        for x in range(2, 46):
            if y in (2, 29) or x in (2, 45):
                img.p[y][x] = out
            elif x < 5 or y < 5:
                img.p[y][x] = lt
            elif x > 42 or y > 26:
                img.p[y][x] = dk
            else:
                img.p[y][x] = mid
    for y in range(8, 24):
        for x in range(8, 37):
            if ((x - 21) / 13.5) ** 2 + ((y - 16) / 6.2) ** 2 <= 1.0:
                img.p[y][x] = hi if y < 14 else lt
    for (x, y) in ((37, 14), (38, 13), (39, 12), (40, 11), (37, 17), (38, 18), (39, 19), (40, 20),
                   (36, 15), (36, 16), (40, 12), (40, 19)):
        img.p[y][x] = hi
    for x in range(12, 31, 3):
        img.p[20][x] = mid
        img.p[21][x] = mid
    img.p[14][13] = eye
    for (x, y) in ((9, 5), (20, 6), (33, 5), (42, 8), (6, 25), (27, 25), (39, 25)):
        img.p[y][x] = star
    return img


def art(ctx):
    k = kit(SET)
    hall_floor = k.cells('floor')
    grot_floor = k.cells('floor_barnacles')
    wall_top = k.cells('wall_top')
    face1 = k.img('cliff_face_single')
    face9 = k.img('cliff_face')

    terrain = {
        'HALL_FLOOR': hall_floor,
        'HALL_WALL_TOP': wall_top,
        'HALL_WALL': CM.cell_of(face1, 1, 0),
        'HALL_PORTHOLE': _porthole(k),
        'HALL_MAT': over(hall_floor, k.paint(IN.door_mat(['kp0', 'kp1', 'kp2'], 'ts0'))),
        'HALL_POOL': k.cells('pool', 1, 2, 1, 1, 0),
        'CUR_DOWN': ('anim', k.frames('current_s'), 6),
        'CUR_UP': ('anim', k.frames('current_n'), 6),
        'CUR_LEFT': ('anim', k.frames('current_w'), 6),
        'CUR_RIGHT': ('anim', k.frames('current_e'), 6),
        'GROT_TOP': wall_top,
        'GROT_WALL': CM.cell_of(face9, 1, 1),
        'GROT_FLOOR': grot_floor,
        'GROT_GLOW': k.cells('floor_kelp'),
        'TEMPLE': k.paint(DG.floor_slabs(['ts0', 'ts1', 'ts2', 'ts3'], seed=3)),
        'GLOW_POOL': ('anim', _glow_pool_frames(k), 16),
        'GROT_MAT': over(grot_floor, k.paint(IN.door_mat(['sh0', 'sh1', 'sh2'], 'ts0'))),
        'VOID': Img(16, 16, k.role('v0')),
    }

    decor = CM.decor_table(k, ctx.decor, {
        'DROWNED_BELL': k.paint(DG.bell(['br0', 'br1', 'br2', 'br3'], 'ts0', w=48, h=48)),
        'GLOW_CORAL': ([k.img('glow_coral', f) for f in range(min(3, k.nframes('glow_coral')))], 20),
        'GROT_PILLAR': k.paint(PR.rock_column(['co0', 'co1', 'co1', 'co2', 'co2'], 'ts0',
                                              w=16, h=32, seed=3, taper=0.1)),
        'HALL_COLUMN': k.paint(DS.pillar(['ts1', 'ts2', 'ts3', 'ts4', 'ts5'], 'ts0', w=16, h=32)),
        'SHELL_LAMP': 'shell_lamp',
        'WHALE_CARVING': _whale_carving_3x2(k),
    })

    return {
        'set': SET,
        'terrain': terrain,
        'stamps': {},
        'decor': decor,
        'backdrop': (8, 20, 28),
    }
