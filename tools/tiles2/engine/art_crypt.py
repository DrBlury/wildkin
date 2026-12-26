"""CRYPT (Barrows, Lantern Crypt, Ossuary, Bone Throne) drawn from tiles2 `crypt`."""

from core import Img, hash32
import dungeonart as DG
import gothart as GO
import extras as X
import sets.crypt as CR

from .load import kit, over
from . import common as CM

SET = 'crypt'


def bone_wall_tile(k):
    img = Img(16, 16, 'v0')
    for band, y0 in enumerate((0, 8)):
        for x in range(16):
            img.set(x, y0 + 6, 'bn0')
            img.set(x, y0 + 7, 'bn1' if x % 3 else 'bn2')
        for m in range(2):
            sx = m * 8 + (4 if band else 0)
            skull = ['.BBB.', 'BWBBb', 'Bvbvb', 'bBBBb', '.bbb.']
            for dy, row in enumerate(skull):
                for dx, ch in enumerate(row):
                    c = {'W': 'bn2', 'B': 'bn1', 'b': 'bn0', 'v': 'v0'}.get(ch)
                    if c:
                        img.p[y0 + dy][(sx + 1 + dx) % 16] = c
    for x in range(16):
        img.p[15][x] = 'cs0'
    return k.paint(img)


def wisp_wall_tile(k, wall):
    img = wall.copy()
    crack = ((9, 0), (9, 1), (8, 2), (8, 3), (7, 4), (7, 5), (8, 6), (8, 7),
             (9, 8), (8, 9), (7, 10), (7, 11), (6, 12))
    w1, w0 = k.role('ws1'), k.role('ws0')
    for (x, y) in crack:
        img.p[y][x] = w1 if y % 3 else w0
        if x + 1 < 16:
            img.p[y][x + 1] = w0
    return img


def block_tile(k):
    img = Img(16, 16)
    for y in range(10):
        for x in range(16):
            if y == 0 or x == 0:
                c = 'cs3'
            elif y == 1 or x == 1:
                c = 'cs2'
            elif x == 15:
                c = 'v0'
            else:
                c = 'cs0' if (hash32(x, y, 23) & 15) > 2 else 'cs1'
            img.p[y][x] = c
    for y in range(10, 16):
        for x in range(16):
            yy = y - 10
            if yy == 0:
                c = 'cs4'
            elif yy == 5:
                c = 'cs0'
            elif yy == 3 or (x + (4 if yy > 3 else 0)) % 8 == 7:
                c = 'cs1'
            else:
                c = 'cs3' if x > 1 else 'cs4'
            img.p[y][x] = c
    return k.paint(img)


def doormat_tile(k, floor):
    img = floor.copy()
    hi, md, dk = k.role('cf4'), k.role('cf2'), k.role('cf1')
    for y in range(3, 16):
        for x in range(2, 14):
            if y == 3:
                img.p[y][x] = hi
            elif x in (2, 13) or y == 15:
                img.p[y][x] = dk
            else:
                img.p[y][x] = md if (x + y) % 5 else k.role('cf3')
    return img


def carpet_strip(k):
    left = k.cells('carpet', 0, 2)
    right = k.cells('carpet', 2, 2)
    img = Img(16, 16)
    img.paste(left.crop(0, 0, 8, 16), 0, 0)
    img.paste(right.crop(8, 0, 8, 16), 8, 0)
    return img


def stairs_tile(k, down):
    img = Img(16, 16, 'v0')
    for y in range(16):
        for x in (0, 1, 14, 15):
            img.p[y][x] = 'cs2' if x in (1, 14) else 'cs1'
    for x in range(16):
        img.p[0][x] = 'cs1'
    if down:
        for idx, y in enumerate((13, 10, 7, 5)):
            lip = ['cf4', 'cf3', 'cf2', 'cf1'][idx]
            face = ['cf2', 'cf1', 'cs0', 'v0'][idx]
            for x in range(2 + idx, 14 - idx):
                img.p[y][x] = lip
                if y + 1 < 16:
                    img.p[y + 1][x] = face
    else:
        for y in (12, 9, 6, 3):
            for x in range(2, 14):
                img.p[y][x] = 'cf4'
                img.p[y + 1][x] = 'cf3'
                img.p[y + 2][x] = 'cf1'
        for x in range(2, 14):
            img.p[15][x] = 'cf3'
    return k.paint(img)


def arch_tile(k, wall):
    img = wall.copy()
    v0, cs0, cf1 = k.role('v0'), k.role('cs0'), k.role('cf1')
    for y in range(1, 16):
        for x in range(3, 13):
            if y < 5 and abs(x - 7.5) > (y + 0.5) * 1.5:
                continue
            edge = x in (3, 12) or (y < 5 and abs(x - 7.5) > (y - 0.5) * 1.5)
            img.p[y][x] = cs0 if edge else v0
    for x in range(3, 13):
        img.p[15][x] = cf1
    return img


def pillar_tiles(k, floor):
    top = Img(16, 16)
    bot = Img(16, 16)
    ramp = ['cs0', 'cs4', 'cs3', 'cs3', 'cs3', 'cs2', 'cs2', 'cs1']
    for y in range(16):
        for x in range(16):
            if 2 <= y <= 6:
                if x < 1 or x > 14:
                    c = None
                elif y == 2:
                    c = 'cs4'
                elif y == 6:
                    c = 'cs0'
                else:
                    c = 'cs3' if x < 12 else 'cs2'
            elif y > 6 and 3 <= x <= 12:
                c = 'cs0' if x in (3, 12) else ramp[min(7, (x - 3) * 8 // 10)]
            else:
                c = None
            top.p[y][x] = c
            if 3 <= x <= 12:
                c2 = 'cs0' if x in (3, 12) else ramp[min(7, (x - 3) * 8 // 10)]
                if y >= 12:
                    c2 = 'cs2' if y == 12 else ('cs1' if y < 15 else 'cs0')
                bot.p[y][x] = c2
            elif y >= 12 and 1 <= x <= 14:
                bot.p[y][x] = 'cs2' if y == 12 else ('cs1' if y < 15 else 'cs0')
    return over(floor, k.paint(top)), over(floor, k.paint(bot))


def statue_1x2(k):
    img = Img(16, 32)
    # hooded warden statue in Bank 4 (cs0..cs3, ws0..ws2)
    img.ellipse(8, 7, 4.5, 5, 'cs2')
    img.ellipse(8, 8, 2.5, 3, 'cs0')
    img.set(7, 8, 'ws1')
    img.set(9, 8, 'ws0')
    img.rect(4, 12, 11, 26, 'cs2')
    img.vline(4, 12, 26, 'cs3')
    img.vline(11, 12, 26, 'cs1')
    img.rect(2, 26, 13, 30, 'cs1')
    img.hline(2, 13, 26, 'cs3')
    return k.paint(img.outline('cs0'))


def throne_3x3(k):
    inner = k.paint(DG.throne(CR.STONE, ['rd0', 'rd1', 'rd2'], ['au0', 'au1', 'au2'], 'cs0', w=32, h=44))
    dais = Img(48, 48)
    dais.rect(3, 38, 44, 46, 'cs1')
    dais.hline(3, 44, 38, 'cs4')
    dais.rect(7, 34, 40, 38, 'cs2')
    dais.hline(7, 40, 34, 'cs5')
    dais = k.paint(dais.outline('cs0'))
    dais.paste(inner, 8, 2)
    return dais


def pedestal_frames(k):
    frames = []
    for f in range(2):
        img = Img(16, 16)
        img.rect(5, 7, 10, 13, 'cs2')
        img.vline(5, 7, 13, 'cs3')
        img.rect(3, 13, 12, 14, 'cs1')
        img.rect(4, 6, 11, 7, 'cs3')
        img.set(7, 4 - f, 'fl2')
        img.set(8, 4, 'fl1')
        img.set(7, 5, 'fl1')
        img.set(8, 5, 'fl0')
        frames.append(k.paint(img.outline('cs0')))
    return frames


def skulls_1x1(k):
    img = Img(16, 16)
    for (sx, sy) in ((5, 4), (1, 9), (8, 9)):
        skull = ['.WWb.', 'Wvbvb', 'bBBBb', '.bbb.']
        for dy, row in enumerate(skull):
            for dx, ch in enumerate(row):
                c = {'W': 'bn2', 'B': 'bn1', 'b': 'bn0', 'v': 'v0'}.get(ch)
                if c:
                    img.set(sx + dx, sy + dy, c)
    return k.paint(img.outline('cs0'))


def plaque_1x1(k):
    img = Img(16, 16)
    img.rect(2, 3, 13, 13, 'cs2')
    img.hline(2, 13, 3, 'cs4')
    img.vline(2, 3, 13, 'cs3')
    img.hline(2, 13, 13, 'cs1')
    for y in (6, 8, 10):
        img.hline(4, 11, y, 'cs1')
    return k.paint(img.outline('cs0'))


def art(ctx):
    k = kit(SET)
    floor = k.cells('floor')
    wall = k.cells('cliff_face', 1, 1)
    ptop, pbot = pillar_tiles(k, floor)
    terrain = {
        'VOID': Img(16, 16, k.role('v0')),
        'WALL_TOP': k.cells('wall_top'),
        'WALL': wall,
        'NICHE': ('fit', over(wall, k.img('skull_niche'))),
        'BONE_WALL': bone_wall_tile(k),
        'WISP_WALL': ('fit', wisp_wall_tile(k, wall)),
        'FLOOR': floor,
        'FLOOR2': k.cells('floor_cracked'),
        'BLOCK': block_tile(k),
        'FAKE_BLOCK': block_tile(k),
        'GHOST_FLOOR': floor.copy(),
        'DOORMAT': doormat_tile(k, floor),
        'CARPET': carpet_strip(k),
        'STAIRS_UP': stairs_tile(k, False),
        'STAIRS_DOWN': stairs_tile(k, True),
        'ARCH': arch_tile(k, wall),
        'PILLAR_TOP': ptop,
        'PILLAR': pbot,
        'BONEDUST': k.cells('floor_bones'),
    }
    sarc = k.paint(DG.sarcophagus(CR.STONE, 'cs0', trim='au1', w=16, h=32))
    chains = k.paint(DG.chains(['cs1', 'cs2', 'cs3'], 'cs0', w=16, h=16))
    decor = CM.decor_table(k, ctx.decor, {
        'CR_SKULLS': skulls_1x1(k),
        'CR_CANDLES': (k.frames('candles')[:2], 14),
        'CR_SARCOPHAGUS': sarc,
        'CR_COFFIN': 'coffin',
        'CR_BRAZIER': (k.frames('brazier')[:3], 8),
        'CR_URN': 'urn',
        'CR_STATUE': statue_1x2(k),
        'CR_BANNER': 'banner',
        'CR_CHAINS': chains,
        'CR_THRONE': throne_3x3(k),
        'CR_PEDESTAL': (pedestal_frames(k), 14),
        'CR_PLAQUE': plaque_1x1(k),
    })
    return {
        'set': SET,
        'terrain': terrain,
        'stamps': {},
        'decor': decor,
    }
