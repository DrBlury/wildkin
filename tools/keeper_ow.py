"""Hand-crafted 1-tile (16x16) overworld sprites for all 20 keeper archetypes.

Each archetype walks the map as a crisp 16x16 GBA RPG chibi sprite with nine
frames (gen_field_gfx.py's layout: 0 down, 1-2 down walk, 3 up, 4-5 up walk,
6 left, 7-8 left walk; right = h-flipped left). Every sprite is authored
pixel-for-pixel directly in the 16-slot keeper palette so runtime colour
variations (keeper_palette in src/game/keeper.c) recolor skin, hair, cloth A,
cloth B and accents cleanly with zero downscale blur.
"""

from keeper_art import (T, OUT, WHITE, EYE, SKIN, SKIN_S, BLUSH, HAIR, HAIR_S, HAIR_L,
                        CA, CA_S, CB, CB_S, AC, AC_S)

OW_W, OW_H = 16, 16
VIEWS = (('down', 0), ('down', 1), ('down', 2), ('up', 0), ('up', 1), ('up', 2),
         ('left', 0), ('left', 1), ('left', 2))

SLOT_MAP = {
    '.': T,
    'o': OUT,
    'w': WHITE,
    'e': EYE,
    'k': SKIN,
    'K': SKIN_S,
    'u': BLUSH,
    'h': HAIR,
    'H': HAIR_S,
    'L': HAIR_L,
    'a': CA,
    'A': CA_S,
    'b': CB,
    'B': CB_S,
    'c': AC,
    'C': AC_S,
}


def _parse16(text):
    rows = [r.strip() for r in text.strip('\n').split('\n')]
    rows = [r for r in rows if r]
    for r in rows:
        if len(r) != 16:
            raise ValueError('keeper_ow row not 16 wide: %r' % r)
    return rows


# 3-row leg templates parameterized by (pants/leg, pants_shade, shoe, shoe_shade)
def _make_legs(leg, leg_s, shoe, shoe_s, style='pants'):
    if style == 'kid':
        down0 = f"""
            ....o{leg}{leg_s}o.o{leg}{leg_s}o...
            ....o{shoe}{shoe}o.o{shoe}{shoe}o...
            .....oo...oo....
        """
        down1 = f"""
            ....o{leg}{leg_s}o.o{shoe_s}{shoe_s}o...
            ....o{shoe}{shoe}o..oo....
            .....oo.........
        """
        left0 = f"""
            ......o{leg}{leg_s}o......
            .....o{shoe}{shoe}{shoe}{shoe_s}o.....
            ......oooo......
        """
        left1 = f"""
            .....o{leg}oo{leg}{leg_s}o....
            ....o{shoe}{shoe}o..o{shoe_s}{shoe_s}o..
            .....oo....oo...
        """
        left2 = f"""
            .....o{leg_s}oo{leg}{leg}o....
            ....o{shoe_s}{shoe_s}o.o{shoe}{shoe}o...
            .....oo...oo....
        """
    elif style == 'socks':
        down0 = f"""
            ...ow{leg}o..ow{leg}o...
            ...o{shoe}{shoe}o..o{shoe}{shoe}o...
            ....oo....oo....
        """
        down1 = f"""
            ...ow{leg}o..o{shoe_s}{shoe_s}o...
            ...o{shoe}{shoe}o...oo....
            ....oo..........
        """
        left0 = f"""
            .....oww{leg}{leg_s}o.....
            ....o{shoe}{shoe}{shoe}{shoe}{shoe_s}o.....
            .....ooooo......
        """
        left1 = f"""
            ....ow{leg}o.ow{leg_s}o...
            ...o{shoe}{shoe}o...o{shoe_s}{shoe_s}o..
            ....oo.....oo...
        """
        left2 = f"""
            ....ow{leg_s}o.ow{leg}o...
            ...o{shoe_s}{shoe_s}o..o{shoe}{shoe}o...
            ....oo....oo....
        """
    elif style == 'bare':
        down0 = f"""
            ....o{leg}{leg_s}o.o{leg}{leg_s}o...
            ...o{shoe}{shoe}o..o{shoe}{shoe}o...
            ....oo....oo....
        """
        down1 = f"""
            ....o{leg}{leg_s}o.o{shoe_s}{shoe_s}o...
            ...o{shoe}{shoe}o...oo....
            ....oo..........
        """
        left0 = f"""
            ......o{leg}{leg_s}o......
            .....o{shoe}{shoe}{shoe}{shoe_s}o.....
            ......oooo......
        """
        left1 = f"""
            .....o{leg}oo{leg}{leg_s}o....
            ....o{shoe}{shoe}o..o{shoe_s}{shoe_s}o..
            .....oo....oo...
        """
        left2 = f"""
            .....o{leg_s}oo{leg}{leg}o....
            ....o{shoe_s}{shoe_s}o.o{shoe}{shoe}o...
            .....oo...oo....
        """
    elif style == 'wide':
        down0 = f"""
            ..o{leg}{leg}{leg_s}o..o{leg}{leg}{leg_s}o..
            ..o{shoe}{shoe}{shoe_s}o..o{shoe}{shoe}{shoe_s}o..
            ...ooo....ooo...
        """
        down1 = f"""
            ..o{leg}{leg}{leg_s}o..o{shoe_s}{shoe_s}o...
            ..o{shoe}{shoe}{shoe_s}o...oo....
            ...ooo..........
        """
        left0 = f"""
            ....o{leg}{leg}{leg}{leg}{leg_s}o.....
            ...o{shoe}{shoe}{shoe}{shoe}{shoe}{shoe_s}o.....
            ....oooooo......
        """
        left1 = f"""
            ...o{leg}{leg}{leg_s}oo{leg}{leg_s}{leg_s}o...
            ..o{shoe}{shoe}{shoe_s}o...o{shoe_s}{shoe_s}o..
            ...ooo.....oo...
        """
        left2 = f"""
            ...o{leg_s}{leg_s}oo{leg}{leg}{leg_s}o....
            ..o{shoe_s}{shoe_s}o...o{shoe}{shoe}{shoe_s}o..
            ...oo.....ooo...
        """
    else:  # 'pants'
        down0 = f"""
            ...o{leg}{leg_s}o..o{leg}{leg_s}o...
            ...o{shoe}{shoe}o..o{shoe}{shoe}o...
            ....oo....oo....
        """
        down1 = f"""
            ...o{leg}{leg_s}o..o{shoe_s}{shoe_s}o...
            ...o{shoe}{shoe}o...oo....
            ....oo..........
        """
        left0 = f"""
            .....o{leg}{leg}{leg}{leg_s}o.....
            ....o{shoe}{shoe}{shoe}{shoe}{shoe_s}o.....
            .....ooooo......
        """
        left1 = f"""
            ....o{leg}{leg}{leg_s}o{leg}{leg_s}{leg_s}o...
            ...o{shoe}{shoe}o...o{shoe_s}{shoe_s}o..
            ....oo.....oo...
        """
        left2 = f"""
            ....o{leg_s}{leg_s}o{leg}{leg}{leg}{leg_s}o...
            ...o{shoe_s}{shoe_s}o..o{shoe}{shoe}o...
            ....oo....oo....
        """
    return {
        'down': (down0, down1),
        'up': (down0, down1),
        'left': (left0, left1, left2),
    }


def _compose(head, body, legs, bob, mirror_lower=False, coat=0, body_stand_rows=None):
    canvas = [['.'] * OW_W for _ in range(OW_H)]
    leg_rows = _parse16(legs)
    body_rows = _parse16(body)
    head_rows = _parse16(head)
    if mirror_lower:
        leg_rows = [r[::-1] for r in leg_rows]
        body_rows = [r[::-1] for r in body_rows]

    def stamp(rows, y0):
        for i, r in enumerate(rows):
            for x, ch in enumerate(r):
                if ch != '.' and 0 <= y0 + i < OW_H:
                    canvas[y0 + i][x] = ch

    bs = body_stand_rows if body_stand_rows is not None else len(body_rows)
    yb_stand = OW_H - 3 - (bs - coat)
    yb = yb_stand + (1 if bob else 0)
    yh = yb - len(head_rows)
    stamp(leg_rows, OW_H - len(leg_rows))
    stamp(body_rows, yb)
    stamp(head_rows, yh)
    return [[SLOT_MAP[ch] for ch in row] for row in canvas]


# =====================================================================
# All 20 Keeper Archetypes (16x16 pixel-exact designs)
# =====================================================================

KEEPERS_OW = {}

# 1. SPROUT -- bug-net kid: cap (b/B + w badge), spiky hair, tee (a), shorts (b) + white socks
KEEPERS_OW['SPROUT'] = {
    'legs': _make_legs('w', 'k', 'B', 'o', 'kid'),
    'head_down': '''
        .....oooooo.....
        ...oobwbbBboo...
        ..oBBBBBBBBBBoo.
        ..ohLhhkkhhHho..
        ..ohwekkkkewHo..
        ..oKuekkkkueKo..
        ...oKkkkkkKKo...
        ....ooKKKKoo....
    ''',
    'body_down': '''
        ...ooaaaaaaaoo..
        ..okaoaaaaAoKo..
        ..okaoaaaAAoKo..
        ...oobbbbbBoo...
    ''',
    'body_down_walk': '''
        ...ooaaaaaaaoo..
        ..oaaaaaaaAoKo..
        ..okoaaabBBoo...
    ''',
    'head_up': '''
        .....oooooo.....
        ...oobbbbbBoo...
        ..oBBBBwBBBBBoo.
        ..ohLLhhhhhHho..
        ..ohhhhhhhhHho..
        ..oHhhhhhhhHho..
        ...oKhhhhhhKo...
        ....ooKKKKoo....
    ''',
    'body_up': '''
        ...ooaaaaaaaoo..
        ..okaoaaaaAoKo..
        ..okaoaaaAAoKo..
        ...oobbbbbBoo...
    ''',
    'body_up_walk': '''
        ...ooaaaaaaaoo..
        ..oaaaaaaaAoKo..
        ..okoaaabBBoo...
    ''',
    'head_left': '''
        ......ooooo.....
        ....owbbbBBo....
        ..ooBBBBBBBBBo..
        ...oookkhhhHho..
        ...okewhhhhHho..
        ...okeuhhHhHho..
        ...oKkkkkKHoo...
        ....ooKKKKoo....
    ''',
    'body_left': '''
        .....ooaaaoo....
        ....oaakKaAo....
        ....oaaaaaAo....
        .....obbbBo.....
    ''',
    'body_left_walk': '''
        .....ooaaaoo....
        ....oaaaaaAo....
        .....oAakKBoo...
    ''',
    'body_left_walk2': '''
        .....ooaaaoo....
        ....okKaaaAo....
        .....ooAbbBo....
    ''',
}

# 2. BLOSSOM -- flower picker: wide straw sun hat (c/C + a band + b/w flower), bob hair, dress (a + b collar)
KEEPERS_OW['BLOSSOM'] = {
    'legs': _make_legs('k', 'K', 'A', 'o', 'socks'),
    'coat': 1,
    'head_down': '''
        ....oooooooo....
        ...occcccccCo...
        ..oaaaaaaabwao..
        occcccccccccCCCo
        .oohLkkkkkkhHoo.
        .ohkwekkkkewhHo.
        .ohkuekkkkuehHo.
        ..oHkkkkkkkHHo..
        ...ooKKKKKKoo...
    ''',
    'body_down': '''
        ..ooaabbbaaoo...
        .okaabaaabaAko..
        .okAaaaaaaAAKo..
        ..oaaaaaaaaAAo..
        ..ooAAAAAAAAoo..
    ''',
    'body_down_walk': '''
        ..ooaabbbaaoo...
        .okaabaaabAAKo..
        .okAAAAAAAAooo..
    ''',
    'head_up': '''
        ....oooooooo....
        ...occcccccCo...
        ..oaaaaaabwaao..
        occcccccccccCCCo
        .oohLLhhhhhHHoo.
        .ohhhhhhhhhhhHo.
        .ohhhhhhhhhhhHo.
        ..oHhhhhhhhHHo..
        ...ooKKKKKKoo...
    ''',
    'body_up': '''
        ..ooaabbbbaaoo..
        .okaaaaaaaaAko..
        .okAaaaaaaAAKo..
        ..oaaaaaaaaAAo..
        ..ooAAAAAAAAoo..
    ''',
    'body_up_walk': '''
        ..ooaabbbbaaoo..
        .okaaaaaaaAAKo..
        .okAAAAAAAAooo..
    ''',
    'head_left': '''
        .....ooooooo....
        ....occccccCo...
        ...oaaabwaaaCo..
        occccccccccccCCo
        .ooookkkhhHHooo.
        ...oewkkhHhhHo..
        ...oeukkhhhhHo..
        ...oKkkkkhHHHo..
        ....ooKKKKooo...
    ''',
    'body_left': '''
        ....oobaaaoo....
        ...oaaakKaAo....
        ...oaaaaaaAAo...
        ...oaaaaaaAAo...
        ....ooAAAAoo....
    ''',
    'body_left_walk': '''
        ....oobaaaoo....
        ...oaaaaaaAo....
        ....oAAakKAAoo..
    ''',
    'body_left_walk2': '''
        ....oobaaaoo....
        ...okKaaaaAo....
        ....ooAAAAAo....
    ''',
}

# 3. ANGLER -- angler: bucket hat (b/B + a band), sleepy eyes, fishing vest (b) over shirt (a)
KEEPERS_OW['ANGLER'] = {
    'legs': _make_legs('B', 'o', 'B', 'o', 'pants'),
    'head_down': '''
        ....oooooooo....
        ...obbbbbbbBo...
        ...oaaaaaaaAo...
        .oobbbbbbbbbbBo.
        .oohhhkkkkhhHoo.
        ..ohkkkkkkkkHo..
        ..okwekkkkewKo..
        ..oKkkkkkkkKKo..
        ...ooKKKKKKoo...
    ''',
    'body_down': '''
        ..oobbaaaabboo..
        .oabboaaaoBbao..
        .okBbcbaacbBko..
        ..ooBBBBBbbBoo..
    ''',
    'body_down_walk': '''
        ..oobbaaaabboo..
        .oabboaaaoBbko..
        .okBoBBBBBBooo..
    ''',
    'head_up': '''
        ....oooooooo....
        ...obbbbbbbBo...
        ...oaaaaaaaAo...
        .oobbbbbbbbbbBo.
        .oohLhhhhhhHHoo.
        ..ohhhhhhhhhHo..
        ..oHhhhhhhhHHo..
        ...oKhhhhhhKo...
        ....ooKKKKoo....
    ''',
    'body_up': '''
        ..oobbbbbbbboo..
        .oabbbbbbbbbBao.
        .okBbbbbbbbBko..
        ..ooBBBBBBBBoo..
    ''',
    'body_up_walk': '''
        ..oobbbbbbbboo..
        .oabbbbbbbbBko..
        .okBoBBBBBBooo..
    ''',
    'head_left': '''
        .....ooooooo....
        ....obbbbbbBo...
        ....oaaaaaaAo...
        .oobbbbbbbbbBBo.
        .ooookkkhhhHooo.
        ...okkkkkhhHho..
        ...oewkkkhhHho..
        ...oKkkkkkHHo...
        ....ooKKKKooo...
    ''',
    'body_left': '''
        ....oobbbboo....
        ...oabbbcbBBo...
        ...oabkKbbBBo...
        ....ooBBBBoo....
    ''',
    'body_left_walk': '''
        ....oobbbboo....
        ...oabbbcbBBo...
        ....oBBbkKBBoo..
    ''',
    'body_left_walk2': '''
        ....oobbbboo....
        ...okKbbcbBBo...
        ....ooBBBBBoo...
    ''',
}

# 4. HIKER -- big sturdy hiker: beanie (a/A + w pom), full beard (h/H), flannel (a), chunky pack (c/C + b flap)
KEEPERS_OW['HIKER'] = {
    'legs': _make_legs('b', 'B', 'C', 'o', 'wide'),
    'head_down': '''
        ......oooo......
        ....ooawwaoo....
        ..oaaaaaaaaAAo..
        ..oAAAaAAaAAAo..
        ..ohkkkkkkkkHo..
        ..ohwekkkkewHo..
        ..ohhkkkkkkhHo..
        ..ohhhHhhHhhHo..
        ...oohhhhhHoo...
    ''',
    'body_down': '''
        oocaaaaaaaaaacoo
        oCaaAaaaaaAaaACo
        okKaAaaaaaAaAKko
        ..ooAAbbbbAAoo..
    ''',
    'body_down_walk': '''
        oocaaaaaaaaaacoo
        oCaaAaaaaaAaAKko
        okKoAAbbbbAAoo..
    ''',
    'head_up': '''
        ......oooo......
        ....ooawwaoo....
        ..oaaaaaaaaAAo..
        ..oAAAaAAaAAAo..
        ..ohLhhhhhhhHo..
        ..ohhhhhhhhhHo..
        ..oHhhhhhhhhHo..
        ...oHhhhhhhHo...
        ....ooHHHHoo....
    ''',
    'body_up': '''
        .oocbbbbbbbbcoo.
        oaooccccccccooAo
        okocccCccCcccoKo
        ..ooCCCCCCCCoo..
    ''',
    'body_up_walk': '''
        .oocbbbbbbbbcoo.
        oaooccccccccooKo
        okoCCCCCCCCCoo..
    ''',
    'head_left': '''
        .......ooo......
        .....oowwao.....
        ...oaaaaaaaAo...
        ...oAAaAAaAAo...
        ...okkkhhhhHho..
        ...okewhhhhHho..
        ..ohhhhHhhhHho..
        ...ohhhhhhHHo...
        ....oohhhhHoo...
    ''',
    'body_left': '''
        ...ooaaaaobbo...
        ..oaaaaaAocCCo..
        ..oaaakKAocCCo..
        ...ooAAbboCCo...
    ''',
    'body_left_walk': '''
        ...ooaaaaobbo...
        ..oaaaaaAocCCo..
        ...ooAAkKoCCo...
    ''',
    'body_left_walk2': '''
        ...ooaaaaobbo...
        ..okKaaaAocCCo..
        ...ooAAAAoCCo...
    ''',
}

# 5. FARMER -- farmhand: wide straw hat (c/C + a band), parted hair, denim overalls (b/B + c buttons) over shirt (a)
KEEPERS_OW['FARMER'] = {
    'legs': _make_legs('b', 'B', 'B', 'o', 'pants'),
    'head_down': '''
        ....oooooooo....
        ...occcccccCo...
        ..oaaaaaaaaaAo..
        occcccccccccCCCo
        .oohLhhkkhhHHoo.
        ..ohwekkkkewHo..
        ..oKuekkkkueKo..
        ..oKkkkkkkkKKo..
        ...ooKKKKKKoo...
    ''',
    'body_down': '''
        ..ooaababbaaoo..
        .oaaAobcbcoAaAo.
        .okKobbbbbboKko.
        ..ooBBBBBBBBoo..
    ''',
    'body_down_walk': '''
        ..ooaababbaaoo..
        .oaaAobcbcoAKko.
        .okKobBBBBBBoo..
    ''',
    'head_up': '''
        ....oooooooo....
        ...occcccccCo...
        ..oaaaaaaaaaAo..
        occcccccccccCCCo
        .oohLhhhhhhHHoo.
        ..ohhhhhhhhhHo..
        ..oHhhhhhhhHHo..
        ...oKhhhhhhKo...
        ....ooKKKKoo....
    ''',
    'body_up': '''
        ..ooaababbaaoo..
        .oaaAobbbboAaAo.
        .okKobbbbbboKko.
        ..ooBBBBBBBBoo..
    ''',
    'body_up_walk': '''
        ..ooaababbaaoo..
        .oaaAobbbboAKko.
        .okKobBBBBBBoo..
    ''',
    'head_left': '''
        .....ooooooo....
        ....occccccCo...
        ...oaaaaaaaaAo..
        occccccccccccCCo
        .ooookkkhhhHooo.
        ...okewhhhhHho..
        ...okeuhhHhHho..
        ...oKkkkkkHHo...
        ....ooKKKKooo...
    ''',
    'body_left': '''
        ....ooaaaaoo....
        ...obcaaaAAbo...
        ...obbkKaaBBo...
        ....ooBBBBoo....
    ''',
    'body_left_walk': '''
        ....ooaaaaoo....
        ...obcaaaAAbo...
        ....oBBbkKBBoo..
    ''',
    'body_left_walk2': '''
        ....ooaaaaoo....
        ...okKaaaAAbo...
        ....ooBBBBBoo...
    ''',
}

# 6. SWIMMER -- swimmer: goggles (b + w lenses) on forehead, ponytail, bright swimsuit (a + w stripe), bare limbs
KEEPERS_OW['SWIMMER'] = {
    'legs': _make_legs('k', 'K', 'b', 'B', 'bare'),
    'head_down': '''
        ....oooooooo....
        ..oohLLhhhhHoo..
        ..obwbbhhbwbbHo.
        .ohhhkkkkkkhhHo.
        .ohkwekkkkewhHo.
        .ohkuekkkkuehHo.
        ..oKkkkkkkkKKo..
        ...ooKKKKKKoo...
    ''',
    'body_down': '''
        ..ookkakkakkoo..
        .okKoaaaaaaokKo.
        .okKowwwwwwoKko.
        ..ooaAAAAAAaoo..
    ''',
    'body_down_walk': '''
        ..ookkakkakkoo..
        .okKoaaaaaaoKko.
        .okKowwwAAAooo..
    ''',
    'head_up': '''
        ....oooooooo....
        ..oohLLhhhhHoo..
        ..oBBBBBBBBBBoo.
        .ohhhhhhhhhhhHo.
        .ohhhhhLhhhhhHo.
        ..ohhhhhhhhHHo..
        ...oohhhhhHoo...
        ....oohhhHoo....
    ''',
    'body_up': '''
        ..ookkaaaakkoo..
        .okKoaaHhaaokKo.
        .okKoaaHhaaokKo.
        ..ooaAAAAAAaoo..
    ''',
    'body_up_walk': '''
        ..ookkaaaakkoo..
        .okKoaaHhaaoKko.
        .okKoaAAAAAooo..
    ''',
    'head_left': '''
        .....ooooooo....
        ...oohLLhhhHo...
        ..obwbhhhhhhHoo.
        ..okkkhhhhhhhHho
        ..okewhhhhhhHho.
        ..okeuhhhhhHoo..
        ...oKkkkkKHoo...
        ....ooKKKKoo....
    ''',
    'body_left': '''
        ....ookaaaoo....
        ...oaaakKaaAo...
        ...owwwkKwwAo...
        ....ooAAAAoo....
    ''',
    'body_left_walk': '''
        ....ookaaaoo....
        ...oaaaaaaaAo...
        ....owwakKAAoo..
    ''',
    'body_left_walk2': '''
        ....ookaaaoo....
        ...okKaaaaaAo...
        ....oowwAAAoo...
    ''',
}

# 7. SCHOLAR -- scholar: parted hair, dark glasses, long academic robe (a) with collar & cuffs (b)
KEEPERS_OW['SCHOLAR'] = {
    'legs': _make_legs('A', 'o', 'A', 'o', 'pants'),
    'coat': 1,
    'head_down': '''
        ....oooooooo....
        ..oohLLhhhhHoo..
        ..ohhhLkkkkhhHo.
        .ohkkkkkkkkkkHo.
        .ohowekoowekhHo.
        .ohokekkkkekhHo.
        ..oKkkkkkkkKKo..
        ..oKkkkkkkkKKo..
        ...ooKKKKKKoo...
    ''',
    'body_down': '''
        ..ooaabbbbaaoo..
        .oaaAabbbbaAaAo.
        .okBaaaaaaaaBko.
        ..oaaaaAaaaaAo..
        ..ooAAAAAAAAoo..
    ''',
    'body_down_walk': '''
        ..ooaabbbbaaoo..
        .oaaAabbbbaABko.
        .okBAAAAAAAAoo..
    ''',
    'head_up': '''
        ....oooooooo....
        ..oohLLhhhhHoo..
        ..ohhhhhhhhhhHo.
        .ohhhhhhhhhhhHo.
        .ohhhhhhhhhhHHo.
        .ohhhhhhhhhhHHo.
        ..ohhhhhhhhHHo..
        ..oKhhhhhhhHKo..
        ...ooKKKKKKoo...
    ''',
    'body_up': '''
        ..ooaabbbbaaoo..
        .oaaAaaaaaaAaAo.
        .okBaaaaaaaaBko.
        ..oaaaaAaaaaAo..
        ..ooAAAAAAAAoo..
    ''',
    'body_up_walk': '''
        ..ooaabbbbaaoo..
        .oaaAaaaaaaABko.
        .okBAAAAAAAAoo..
    ''',
    'head_left': '''
        .....ooooooo....
        ...oohLLhhhHo...
        ...ohhhhhhhhHo..
        ..okkkhhhhhhHo..
        ..oewohhhhhhHo..
        ..oeekhhhhhhHo..
        ..okkkkkkhhhHo..
        ..oKkkkkkKKHHo..
        ...ooKKKKKooo...
    ''',
    'body_left': '''
        ....oobaaaoo....
        ...oaaAaaaaAo...
        ...oaaBkKaaAo...
        ...oaaaaaaAAo...
        ....ooAAAAoo....
    ''',
    'body_left_walk': '''
        ....oobaaaoo....
        ...oaaaaaaaAo...
        ....oAAakKAAoo..
    ''',
    'body_left_walk2': '''
        ....oobaaaoo....
        ...okKaaaaaAo...
        ....ooAAAAAoo...
    ''',
}

# 8. TINKER -- tinkerer: spiky hair, brass/steel goggles (c + w lenses), work apron (b) + belt (C/c) over shirt (a)
KEEPERS_OW['TINKER'] = {
    'legs': _make_legs('b', 'B', 'B', 'o', 'pants'),
    'head_down': '''
        ..ooo..oo..ooo..
        ..ohLhhLLhhhHo..
        .oocwccBBcwccoo.
        .ohhhkkkkkkhhHo.
        .ohkwekkkkewKho.
        .ohkkekkkkekKho.
        ..oKkkkkkkkKKo..
        ..oKkkkkkkkKKo..
        ...ooKKKKKKoo...
    ''',
    'body_down': '''
        ..ooaabbbbaaoo..
        .oaaAobbbboAaAo.
        .okKoCCccCCoKko.
        ..ooBBBBBBBBoo..
    ''',
    'body_down_walk': '''
        ..ooaabbbbaaoo..
        .oaaAobbbboAKko.
        .okKoCCccCCooo..
    ''',
    'head_up': '''
        ..ooo..oo..ooo..
        ..ohLhhLLhhhHo..
        .ooBBBBBBBBBBoo.
        .ohhhhhhhhhhhHo.
        .ohhhhhhhhhhHHo.
        .ohhhhhhhhhhHHo.
        ..ohhhhhhhhHHo..
        ..oKhhhhhhhHKo..
        ...ooKKKKKKoo...
    ''',
    'body_up': '''
        ..ooaaaaaaaaoo..
        .oaaAaaaaaaAaAo.
        .okKoCCccCCoKko.
        ..ooBBBBBBBBoo..
    ''',
    'body_up_walk': '''
        ..ooaaaaaaaaoo..
        .oaaAaaaaaaAKko.
        .okKoCCccCCooo..
    ''',
    'head_left': '''
        ...ooo..oooo....
        ...ohLhhhhHho...
        .oocwccBBhhhhHo.
        ..oookkkhhhhhHo.
        ...okewhhhhhhHo.
        ...okekhhhhhHHo.
        ...okkkkkkkhHHo.
        ...oKkkkkkKKHo..
        ....ooKKKKooo...
    ''',
    'body_left': '''
        ....ooaaaaoo....
        ...obbaaaaAAo...
        ...obckKaaCCo...
        ....ooBBBBoo....
    ''',
    'body_left_walk': '''
        ....ooaaaaoo....
        ...obbaaaaAAo...
        ....oCCbkKBBoo..
    ''',
    'body_left_walk2': '''
        ....ooaaaaoo....
        ...okKbaaaAAo...
        ....ooCCBBBoo...
    ''',
}

# 9. SNOWBELL -- snow kid: fur-trimmed parka hood (a/A + w fur!), bright cozy scarf (b + w stripe), mittens (b)
KEEPERS_OW['SNOWBELL'] = {
    'legs': _make_legs('a', 'A', 'b', 'B', 'kid'),
    'head_down': '''
        ....oooooooo....
        ..ooaaaaaaaAoo..
        .oaowwwwwwwwoAo.
        .oawhLkkkkhHwAo.
        .oawkwekkewkwAo.
        .oawukkkkkkuwAo.
        ..oowbbbbbbwoo..
        ...oobbbbwwbo...
    ''',
    'body_down': '''
        ..ooaabbbbaaoo..
        .oaaAaaabbAAaAo.
        .obBoaaawbAoBbo.
        ..ooAAAAAAAAoo..
    ''',
    'body_down_walk': '''
        ..ooaabbbbaaoo..
        .oaaAaaabbAoBbo.
        .obBoAAawbAAoo..
    ''',
    'head_up': '''
        ....oooooooo....
        ..ooaaaaaaaAoo..
        .oaaaaaaaaaaaAo.
        .oaaAaaaaaaaAAo.
        .oaaaaaaaaaaAAo.
        .oaaaaaaaaaaAAo.
        ..ooaaaaaaAAoo..
        ...oobbbbbboo...
    ''',
    'body_up': '''
        ..ooaabbbbaaoo..
        .oaaAaaaaaaAaAo.
        .obBoaaaaaaobBo.
        ..ooAAAAAAAAoo..
    ''',
    'body_up_walk': '''
        ..ooaabbbbaaoo..
        .oaaAaaaaaaobBo.
        .obBoAAAAAAAoo..
    ''',
    'head_left': '''
        .....ooooooo....
        ...ooaaaaaaAo...
        ..oowwaaaaaaAo..
        ..owkkhaaaaaAo..
        ..owewhaaaaaAAo.
        ..owukhaaaaaAAo.
        ...oowbbbbbaAo..
        ....oobbbwboo...
    ''',
    'body_left': '''
        ....oobaaaoo....
        ...oabbbaaaAo...
        ...oaaBbbaaAo...
        ....ooAAAAoo....
    ''',
    'body_left_walk': '''
        ....oobaaaoo....
        ...oabbbaaaAo...
        ....oAAabBAAoo..
    ''',
    'body_left_walk2': '''
        ....oobaaaoo....
        ...obBbaaaaAo...
        ....ooAAAAAoo...
    ''',
}

# 10. MINER -- big sturdy miner: hard helmet (c/C) + bright glowing headlamp (w), overalls (b + c buttons) over shirt (a)
KEEPERS_OW['MINER'] = {
    'legs': _make_legs('b', 'B', 'C', 'o', 'wide'),
    'head_down': '''
        ....oooooooo....
        ..oocccwwccCoo..
        ..occccwwcccCo..
        .oCCCCCCCCCCCCo.
        ..ohkkkkkkkkHo..
        ..ohwekkkkewHo..
        ..oKkekkkkeKKo..
        ..oKkkkkkkkKKo..
        ...ooKKKKKKoo...
    ''',
    'body_down': '''
        .ooaaabbbbaaaoo.
        oaaaAobcbcoAaaAo
        okKaAobbbboAaKko
        ..ooBBBBBBBBoo..
    ''',
    'body_down_walk': '''
        .ooaaabbbbaaaoo.
        oaaaAobcbcoAaKko
        okKoBBBBBBBBoo..
    ''',
    'head_up': '''
        ....oooooooo....
        ..oocccccccCoo..
        ..occcccccccCo..
        .oCCCCCCCCCCCCo.
        ..ohLhhhhhhhHo..
        ..ohhhhhhhhhHo..
        ..oHhhhhhhhhHo..
        ...oKhhhhhhKo...
        ....ooKKKKoo....
    ''',
    'body_up': '''
        .ooaaabbbbaaaoo.
        oaaaAobbbboAaaAo
        okKaAobbbboAaKko
        ..ooBBBBBBBBoo..
    ''',
    'body_up_walk': '''
        .ooaaabbbbaaaoo.
        oaaaAobbbboAaKko
        okKoBBBBBBBBoo..
    ''',
    'head_left': '''
        .....ooooooo....
        ...owwcccccCo...
        ...owwccccccCo..
        .ooCCCCCCCCCCCo.
        ...okkkhhhhHho..
        ...okewhhhhHho..
        ...okekkkkkHho..
        ...oKkkkkkHHo...
        ....ooKKKKooo...
    ''',
    'body_left': '''
        ...ooaaaaaaoo...
        ..obbcaaaaAAo...
        ..obbbkKaaAAo...
        ...ooBBBBBBoo...
    ''',
    'body_left_walk': '''
        ...ooaaaaaaoo...
        ..obbcaaaaAAo...
        ...ooBBbkKBBoo..
    ''',
    'body_left_walk2': '''
        ...ooaaaaaaoo...
        ..okKcaaaaAAo...
        ...ooBBBBBBoo...
    ''',
}

# 11. HEXLING -- witch hat (a/A + b band + c buckle), long hair (h/H/L), mystical robe (a + b hem)
KEEPERS_OW['HEXLING'] = {
    'legs': _make_legs('b', 'B', 'b', 'B', 'bare'),
    'coat': 1,
    'head_down': '''
        ........oooo....
        ......ooaaAAo...
        .....oaaaaAAo...
        ...oobbbccbbbo..
        ooaaaaaaaaaaaaAo
        .oohLkkkkkkhHoo.
        .ohkwekkkkewhHo.
        .oHkkkkkkkkkHHo.
        ..oHooKKKKooHo..
    ''',
    'body_down': '''
        ..ooaaaaaaaaoo..
        .oaaAaaaaaaAaAo.
        .okKaaaaaaaaKko.
        ..oaaaaaaaaAAo..
        ..oobbbbbbbBoo..
    ''',
    'body_down_walk': '''
        ..ooaaaaaaaaoo..
        .oaaAaaaaaaAKko.
        .okKaaabbbbBoo..
    ''',
    'head_up': '''
        ........oooo....
        ......ooaaAAo...
        .....oaaaaAAo...
        ...oobbbbbbbbo..
        ooaaaaaaaaaaaaAo
        .oohLLhhhhhHHoo.
        .ohhhhhhhhhhhHo.
        .oHhhhhhhhhhHHo.
        ..oHhhhhhhhhHo..
    ''',
    'body_up': '''
        ..ooohhhhhhooo..
        .oaaohhhhhhoAAo.
        .okKoaaaaaaokKo.
        ..oaaaaaaaaAAo..
        ..oobbbbbbbBoo..
    ''',
    'body_up_walk': '''
        ..ooohhhhhhooo..
        .oaaohhhhhhoKko.
        .okKoaaabbbBoo..
    ''',
    'head_left': '''
        .........ooo....
        .......ooaaAo...
        ......oaaaAAo...
        ....obccbbbbbo..
        ooaaaaaaaaaaaaAo
        ..oookkkhhhHHoo.
        ...okewhhhhhHHo.
        ...oKkkkkhhHHHo.
        ....ooKKKhhHoo..
    ''',
    'body_left': '''
        ....ooaaaaHoo...
        ...oaaAaaaHHo...
        ...oaakKaaAAo...
        ...oaaaaaAAbo...
        ....oobbbbbo....
    ''',
    'body_left_walk': '''
        ....ooaaaaHoo...
        ...oaaaaaaHHo...
        ....oAAakKBBoo..
    ''',
    'body_left_walk2': '''
        ....ooaaaaHoo...
        ...okKaaaaHHo...
        ....ooAAAbbBo...
    ''',
}

# 12. MYSTIC -- top bun hair, serene sleepy eyes, ceremonial shawl (b) over flowing robe (a + b hem)
KEEPERS_OW['MYSTIC'] = {
    'legs': _make_legs('a', 'A', 'b', 'B', 'bare'),
    'coat': 1,
    'head_down': '''
        ......oooo......
        .....ohLHHo.....
        ..ooohhhhhhooo..
        .ohhhkkkkkkhhHo.
        .ohkkkkkkkkkkHo.
        .ohkwekkkkewkHo.
        ..oKkkkkkkkKKo..
        ..oKkkkkkkkKKo..
        ...ooKKKKKKoo...
    ''',
    'body_down': '''
        ..oobbbbbbbboo..
        .oabbbbbbbbbBao.
        .okAaaabbaaaAko.
        ..oaaaaaaaaAAo..
        ..oobbbbbbbBoo..
    ''',
    'body_down_walk': '''
        ..oobbbbbbbboo..
        .oabbbbbbbbbBko.
        .okAaabbbbbBoo..
    ''',
    'head_up': '''
        ......oooo......
        .....ohLHHo.....
        ..ooohhhhhhooo..
        .ohhhhhhhhhhhHo.
        .ohhhhhhhhhhHHo.
        .ohhhhhhhhhhHHo.
        ..ohhhhhhhhHHo..
        ..oKhhhhhhhHKo..
        ...ooKKKKKKoo...
    ''',
    'body_up': '''
        ..oobbbbbbbboo..
        .oabbbbbbbbbBao.
        .okAaaabbaaaAko.
        ..oaaaaaaaaAAo..
        ..oobbbbbbbBoo..
    ''',
    'body_up_walk': '''
        ..oobbbbbbbboo..
        .oabbbbbbbbbBko.
        .okAaabbbbbBoo..
    ''',
    'head_left': '''
        .......oooo.....
        ......ohLHHo....
        ....oohhhhhHo...
        ...okkkhhhhhHo..
        ..okkkkkhhhhHo..
        ..oewkkkhhhhHo..
        ..okkkkkkhhhHo..
        ..oKkkkkkKKHHo..
        ...ooKKKKKooo...
    ''',
    'body_left': '''
        ....oobbbboo....
        ...obbbbaaaAo...
        ...oabkKaaaAo...
        ...oaaaaaaAAo...
        ....oobbbbbo....
    ''',
    'body_left_walk': '''
        ....oobbbboo....
        ...obbbbaaaAo...
        ....oAAakKBBoo..
    ''',
    'body_left_walk2': '''
        ....oobbbboo....
        ...okKbbaaaAo...
        ....ooAAbbbBo...
    ''',
}

# 13. SMITH -- big muscular smith: headband (a + trailing tails), sleeveless bare arms (k/K), forge apron (b)
KEEPERS_OW['SMITH'] = {
    'legs': _make_legs('a', 'A', 'B', 'o', 'wide'),
    'head_down': '''
        ....oooooooo....
        ..oohLLhhhhHoo..
        .oaaaaaaaaaaaAo.
        .ohkkkkkkkkkkHo.
        .ohkwekkkkewKho.
        .ohkkekkkkekKho.
        ..oKkkkkkkkKKo..
        ..oKkkkkkkkKKo..
        ...ooKKKKKKoo...
    ''',
    'body_down': '''
        .ookkbbbbbbkkoo.
        okKkabbbbbbaKko.
        okKkabbbbbbaKko.
        ..ooBBBBBBBBoo..
    ''',
    'body_down_walk': '''
        .ookkbbbbbbkkoo.
        okKkabbbbbbaKko.
        okKoBBBBBBBBoo..
    ''',
    'head_up': '''
        ....oooooooo....
        ..oohLLhhhhHoo..
        .oaaaaaAAaaaaAo.
        .ohhhhhAhhhhhHo.
        .ohhhhhhhhhhHHo.
        .ohhhhhhhhhhHHo.
        ..ohhhhhhhhHHo..
        ..oKhhhhhhhHKo..
        ...ooKKKKKKoo...
    ''',
    'body_up': '''
        .ookkaaaaaakkoo.
        okKkabbbbbbaKko.
        okKkaaaaaaaAKko.
        ..ooAAAAAAAAoo..
    ''',
    'body_up_walk': '''
        .ookkaaaaaakkoo.
        okKkabbbbbbaKko.
        okKoAAAAAAAAoo..
    ''',
    'head_left': '''
        .....ooooooo....
        ...oohLLhhhHo...
        .oaaaaaaaaaaAAo.
        ..okkkkkhhhhhAao
        ..okewkkhhhhHo..
        ..okekkkhhhhHo..
        ..okkkkkkkhHHo..
        ..oKkkkkkKKHHo..
        ...ooKKKKKooo...
    ''',
    'body_left': '''
        ...ooaabbbaoo...
        ..obbbkKaaaAo...
        ..oBbbkKaaaAo...
        ...ooBBBBAAoo...
    ''',
    'body_left_walk': '''
        ...ooaabbbaoo...
        ..obbbaaaaaAo...
        ...ooBBbkKAAoo..
    ''',
    'body_left_walk2': '''
        ...ooaabbbaoo...
        ..okKbaaaaaAo...
        ...ooBBBBAAoo...
    ''',
}

# 14. SENTINEL -- knight: steel helm (c/C) + bright crest plume (a/A), breastplate (c + a stripe), pauldrons (c)
KEEPERS_OW['SENTINEL'] = {
    'legs': _make_legs('b', 'B', 'C', 'o', 'pants'),
    'head_down': '''
        .....oooooo.....
        ....oaaaaAAo....
        ..oocccccccCoo..
        .occCccwcccCCco.
        .occhkkkkkkhCco.
        .occwekkkkewCco.
        .oCckekkkkekCCo.
        ..oCKkkkkkkKCo..
        ...ooKKKKKKoo...
    ''',
    'body_down': '''
        .ooccccaaccccoo.
        ocCbcccaacccBcCo
        ocCBcccaacccBCco
        ..ooCCCaaCCCoo..
    ''',
    'body_down_walk': '''
        .ooccccaaccccoo.
        ocCbcccaacccBCco
        ocCoCCCaaCCCoo..
    ''',
    'head_up': '''
        .....oooooo.....
        ....oaaaaAAo....
        ..oocccccccCoo..
        .occcccccccccCo.
        .occcccccccCCCo.
        .occcccccccCCCo.
        ..oCcccccccCCo..
        ..oCcccccccCCo..
        ...ooCCCCCCoo...
    ''',
    'body_up': '''
        .ooccccccccccoo.
        ocCbccccccccBcCo
        ocCBccccccccBCco
        ..ooCCCCCCCCoo..
    ''',
    'body_up_walk': '''
        .ooccccccccccoo.
        ocCbccccccccBCco
        ocCoCCCCCCCCoo..
    ''',
    'head_left': '''
        ......ooooo.....
        .....oaaaaAAo...
        ...ooccccccCoo..
        ..ocwcccccccCCo.
        ..okkkhcccccCCo.
        ..okewhcccccCCo.
        ..okekhcccccCCo.
        ..oKkkkCccccCo..
        ...ooKKKCCooo...
    ''',
    'body_left': '''
        ....ooccccoo....
        ...oaccccCCCo...
        ...oaccCcCCCo...
        ....ooCCCCoo....
    ''',
    'body_left_walk': '''
        ....ooccccoo....
        ...oaccccCCCo...
        ....oCCccCCCoo..
    ''',
    'body_left_walk2': '''
        ....ooccccoo....
        ...ocCcccCCCo...
        ....ooCCCCCoo...
    ''',
}

# 15. IDOL -- pop idol: twin-tails (h/H/L) + side bow (b), sparkly eyes + blush, top (a + w collar) + pleated skirt (b)
KEEPERS_OW['IDOL'] = {
    'legs': _make_legs('k', 'K', 'a', 'A', 'socks'),
    'coat': 1,
    'head_down': '''
        ...oooo..oooo...
        ..ohLhhbbhhHho..
        .ohLhhhbBhhhHho.
        ohhhkkkkkkkkhhHo
        ohkkwekkkkewkhHo
        ohkkuekkkkuekhHo
        oHooKkkkkkkKooHo
        .oo.ooKKKKoo.oo.
    ''',
    'body_down': '''
        ..ooaawwaaaoo...
        .okaAaaaaaAAko..
        .okKobbbbbbBko..
        ..obbbBbbBbbBo..
        ..ooBBBBBBBBoo..
    ''',
    'body_down_walk': '''
        ..ooaawwaaaoo...
        .okaAaaaaaABko..
        .okKobbbBBBBoo..
    ''',
    'head_up': '''
        ...oooo..oooo...
        ..ohLhhhhbbHho..
        .ohLLhhhhbBhHho.
        ohhhhhhhhhhhhhHo
        ohhhhhhhhhhhhhHo
        ohhhhhhhhhhhhhHo
        oHohhhhhhhhhHoHo
        .oo.ooHHHHoo.oo.
    ''',
    'body_up': '''
        ..ooaawwaaaoo...
        .okaAaaaaaAAko..
        .okKobbbbbbBko..
        ..obbbBbbBbbBo..
        ..ooBBBBBBBBoo..
    ''',
    'body_up_walk': '''
        ..ooaawwaaaoo...
        .okaAaaaaaABko..
        .okKobbbBBBBoo..
    ''',
    'head_left': '''
        .....ooooooo....
        ...oohLbbhhHoo..
        ..ohhhhbBhhhhHo.
        ..okkkhhhhhhhHho
        ..okewhhhhhhHho.
        ..okeuhhhhhHhhHo
        ...oKkkkkKHooHho
        ....ooKKKKoo.oo.
    ''',
    'body_left': '''
        ....oowaaaoo....
        ...oaaakKaAo....
        ...obbbbbbBBo...
        ...obbbBbbBBo...
        ....ooBBBBoo....
    ''',
    'body_left_walk': '''
        ....oowaaaoo....
        ...oaaaaaaAo....
        ....oBBbkKBBoo..
    ''',
    'body_left_walk2': '''
        ....oowaaaoo....
        ...okKaaaaAo....
        ....ooBBBBBoo...
    ''',
}

# 16. COOK -- chef: tall puffy white toque (w), kerchief (b), white bib apron (w) over shirt (a), pants (b)
KEEPERS_OW['COOK'] = {
    'legs': _make_legs('b', 'B', 'B', 'o', 'pants'),
    'head_down': '''
        ...oooooooooo...
        ..owwwcwwcwwwo..
        ..owwwwwwwwwwo..
        ..oowwwwwwwwoo..
        .ohhhkkkkkkhhHo.
        .ohkwekkkkewKho.
        .ohkkekkkkekKho.
        ..oKkkkkkkkKKo..
        ...ooKbbbbKoo...
    ''',
    'body_down': '''
        ..ooawbbwwaaoo..
        .oaaAowwwwoAaAo.
        .okKowwwwwwoKko.
        ..ooAAwwwwAAoo..
    ''',
    'body_down_walk': '''
        ..ooawbbwwaaoo..
        .oaaAowwwwoAKko.
        .okKoAwwwwAAoo..
    ''',
    'head_up': '''
        ...oooooooooo...
        ..owwwcwwcwwwo..
        ..owwwwwwwwwwo..
        ..oowwwwwwwwoo..
        .ohLhhhhhhhhhHo.
        .ohhhhhhhhhhHHo.
        ..ohhhhhhhhHHo..
        ..oKhhhhhhhHKo..
        ...ooKbbbbKoo...
    ''',
    'body_up': '''
        ..ooaabbbbaaoo..
        .oaaAaaaaaaAaAo.
        .okKaawaawwaKko.
        ..ooAAAAAAAAoo..
    ''',
    'body_up_walk': '''
        ..ooaabbbbaaoo..
        .oaaAaaaaaaAKko.
        .okKaaAAAAAAoo..
    ''',
    'head_left': '''
        ....ooooooooo...
        ...owwcwwcwwwo..
        ...owwwwwwwwwo..
        ...oowwwwwwwoo..
        ..okkkhhhhhhHo..
        ..okewhhhhhhHo..
        ..okekhhhhhhHo..
        ..oKkkkkkKKHHo..
        ...ooKbbbKooo...
    ''',
    'body_left': '''
        ....oobaaaoo....
        ...owwwaaaaAo...
        ...owwkKaaaAo...
        ....oowwAAoo....
    ''',
    'body_left_walk': '''
        ....oobaaaoo....
        ...owwwaaaaAo...
        ....oAAwkKAAoo..
    ''',
    'body_left_walk2': '''
        ....oobaaaoo....
        ...okKwaaaaAo...
        ....oowwAAAoo...
    ''',
}

# 17. SAILOR -- deckhand: crisp white sailor hat (w + b band), swoop hair, sailor collar (b flap + a stripe)
KEEPERS_OW['SAILOR'] = {
    'legs': _make_legs('b', 'B', 'B', 'o', 'pants'),
    'head_down': '''
        ....oooooooo....
        ...owwwbbwwwo...
        ..obbbbbbbbbBo..
        .ohLhhkkkkhhHho.
        .ohkwekkkkewKho.
        .ohkkekkkkekKho.
        ..oKkkkkkkkKKo..
        ..oKkkkkkkkKKo..
        ...ooKKKKKKoo...
    ''',
    'body_down': '''
        ..oobbaaaabboo..
        .oaaobbcbbboAAo.
        .okKoaaabaaokKo.
        ..ooAAbbbbAAoo..
    ''',
    'body_down_walk': '''
        ..oobbaaaabboo..
        .oaaobbcbbboKko.
        .okKoAbbbbAAoo..
    ''',
    'head_up': '''
        ....oooooooo....
        ...owwwwwwwwo...
        ..obbbbbbbbbBo..
        .ohLhhhhhhhhhHo.
        .ohhhhhhhhhhHHo.
        .ohhhhhhhhhhHHo.
        ..ohhhhhhhhHHo..
        ..oKhhhhhhhHKo..
        ...ooKKKKKKoo...
    ''',
    'body_up': '''
        ..oobbbbbbbboo..
        .oaaobaaaaaoAAo.
        .okKoaaaaaaokKo.
        ..ooAAbbbbAAoo..
    ''',
    'body_up_walk': '''
        ..oobbbbbbbboo..
        .oaaobaaaaaoKko.
        .okKoAbbbbAAoo..
    ''',
    'head_left': '''
        .....ooooooo....
        ....owwbbwwwo...
        ...obbbbbbbbBo..
        ..okkkhhhhhhHo..
        ..okewhhhhhhHo..
        ..okekhhhhhhHo..
        ..okkkkkkhhhHo..
        ..oKkkkkkKKHHo..
        ...ooKKKKKooo...
    ''',
    'body_left': '''
        ....oobbbboo....
        ...obcaaaaaAo...
        ...oaakKaaaAo...
        ....ooAABboo....
    ''',
    'body_left_walk': '''
        ....oobbbboo....
        ...obcaaaaaAo...
        ....oAAakKBBoo..
    ''',
    'body_left_walk2': '''
        ....oobbbboo....
        ...okKcaaaaAo...
        ....ooAABBBoo...
    ''',
}

# 18. RANGER -- forest ranger: campaign hat (a/A + b band + bright c feather!), ponytail, belted tunic (a + B/c belt)
KEEPERS_OW['RANGER'] = {
    'legs': _make_legs('b', 'B', 'B', 'o', 'pants'),
    'head_down': '''
        ....oooooo.oo...
        ...oaaaaaAoco...
        ..obbbbbbbcco...
        .ooaaaaaaaaaaAo.
        .oohLkkkkkkhhHo.
        .ohkwekkkkewKho.
        .ohkkekkkkekKho.
        ..oKkkkkkkkKKo..
        ...ooKKKKKKoo...
    ''',
    'body_down': '''
        ..ooaaaaaaaaoo..
        .oaaAaaaaaaAaAo.
        .okKoBBccBBoKko.
        ..ooAAbbbbAAoo..
    ''',
    'body_down_walk': '''
        ..ooaaaaaaaaoo..
        .oaaAaaaaaaAKko.
        .okKoBBccBBooo..
    ''',
    'head_up': '''
        ....oooooo.oo...
        ...oaaaaaAoco...
        ..obbbbbbbcco...
        .ooaaaaaaaaaaAo.
        .oohLhhhhhhHHoo.
        ..ohhhhhhhhhHo..
        ..oHhhhhhhhHHo..
        ...oohhhhhHoo...
        ....oohhhHoo....
    ''',
    'body_up': '''
        ..ooaahhhhaaoo..
        .oaaAaaHHaaAaAo.
        .okKoBBccBBoKko.
        ..ooAAbbbbAAoo..
    ''',
    'body_up_walk': '''
        ..ooaahhhhaaoo..
        .oaaAaaHHaaAKko.
        .okKoBBccBBooo..
    ''',
    'head_left': '''
        .....oooooo.o...
        ....oaaaaaAoco..
        ...obbbbbbbco...
        .ooaaaaaaaaaaAo.
        ..oookkkhhhHHoo.
        ...okewhhhhhHho.
        ...okekhhhhhHHo.
        ...oKkkkkkHHoo..
        ....ooKKKKoo....
    ''',
    'body_left': '''
        ....ooaaaaoo....
        ...oaaAaaaAAo...
        ...oBakKccAAo...
        ....ooBBBBoo....
    ''',
    'body_left_walk': '''
        ....ooaaaaoo....
        ...oaaaaaaaAo...
        ....oBBakKBBoo..
    ''',
    'body_left_walk2': '''
        ....ooaaaaoo....
        ...okKaaaaaAo...
        ....ooBBBBBoo...
    ''',
}

# 19. ELDER -- wise elder: round silver hair + neat top bun (never pointy!), kind eyes, shawl (b) over robe (a)
KEEPERS_OW['ELDER'] = {
    'legs': _make_legs('a', 'A', 'C', 'o', 'bare'),
    'coat': 1,
    'head_down': '''
        ......oooo......
        .....ohLHHo.....
        ..ooohLhhhhooo..
        .ohhhkkkkkkhhHo.
        .ohkkkkkkkkkkHo.
        .ohkwekkkkewkHo.
        ..oKkkkkkkkKKo..
        ..oKkkkkkkkKKo..
        ...ooKKKKKKoo...
    ''',
    'body_down': '''
        ..oobbbbbbbboo..
        .oabbbbbbbbbBao.
        .okKaaabbaaaKko.
        ..oaaaaaaaaAAo..
        ..ooAAAAAAAAoo..
    ''',
    'body_down_walk': '''
        ..oobbbbbbbboo..
        .oabbbbbbbbbBko.
        .okKaaaaaaaaAoo.
    ''',
    'head_up': '''
        ......oooo......
        .....ohLHHo.....
        ..ooohLhhhhooo..
        .ohhhhhhhhhhhHo.
        .ohhhhhhhhhhHHo.
        .ohhhhhhhhhhHHo.
        ..ohhhhhhhhHHo..
        ..oKhhhhhhhHKo..
        ...ooKKKKKKoo...
    ''',
    'body_up': '''
        ..oobbbbbbbboo..
        .oabbbbbbbbbBao.
        .okKaaabbaaaKko.
        ..oaaaaaaaaAAo..
        ..ooAAAAAAAAoo..
    ''',
    'body_up_walk': '''
        ..oobbbbbbbboo..
        .oabbbbbbbbbBko.
        .okKaaaaaaaaAoo.
    ''',
    'head_left': '''
        .......oooo.....
        ......ohLHHo....
        ....oohLhhhHo...
        ...okkkhhhhhHo..
        ..okkkkkhhhhHo..
        ..oewkkkhhhhHo..
        ..okkkkkkhhhHo..
        ..oKkkkkkKKHHo..
        ...ooKKKKKooo...
    ''',
    'body_left': '''
        ....oobbbboo....
        ...obbbbaaaAo...
        ...oabkKaaaAo...
        ...oaaaaaaAAo...
        ....ooAAAAoo....
    ''',
    'body_left_walk': '''
        ....oobbbboo....
        ...obbbbaaaAo...
        ....oAAakKAAoo..
    ''',
    'body_left_walk2': '''
        ....oobbbboo....
        ...okKbbaaaAo...
        ....ooAAAAAoo...
    ''',
}

# 20. MASTER -- Hall Master: gleaming circlet/crown (c + a gem!), long flowing hair, heroic billowing cape (a/A + b lining)!
KEEPERS_OW['MASTER'] = {
    'legs': _make_legs('A', 'o', 'A', 'o', 'pants'),
    'coat': 1,
    'head_down': '''
        ......oooo......
        ...ooccacccoo...
        ..ohLccccccHHo..
        .ohhhkkkkkkhhHo.
        .ohkwekkkkewKho.
        .ohkkekkkkekKho.
        .oHkkkkkkkkkHHo.
        ..oHooKKKKooHo..
        ..oooKKKKKKooo..
    ''',
    'body_down': '''
        .ooaabbbbbbaaoo.
        oaaAobbbbboAaAAo
        oaakKCCccCCkKAAo
        oaAooBBBBBBooAAo
        .oo..oooooo..oo.
    ''',
    'body_down_walk': '''
        .ooaabbbbbbaaoo.
        oaaAobbbbboAKAAo
        oakKoCCccCCoAAAo
    ''',
    'head_up': '''
        ......oooo......
        ...ooccccccoo...
        ..ohLLhhhhhHHo..
        .ohhhhhhhhhhhHo.
        .ohhhhhhhhhhhHo.
        .ohhhhhhhhhhHHo.
        .oHhhhhhhhhhHHo.
        ..oHhhhhhhhhHo..
        ...ooHHHHHHoo...
    ''',
    'body_up': '''
        .ooaaaaaaaaaaoo.
        oaaaaaaaaaaaaAAo
        oaaaaAaaaaAaaAAo
        obaaaAaaaaAaabAo
        .ooAAAAAAAAAAoo.
    ''',
    'body_up_walk': '''
        .ooaaaaaaaaaaoo.
        oaaaaaaaaaaaaAAo
        obaaaAaaaaAaabAo
    ''',
    'head_left': '''
        .......ooo......
        ....oocaccco....
        ...ooccccccHo...
        ..okkkhhhhhhHo..
        ..okewhhhhhhHHo.
        ..okekhhhhhhHHo.
        ..okkkkkkhhHHHo.
        ..oKkkkkkKHHHoo.
        ...ooKKKKHooo...
    ''',
    'body_left': '''
        ....oobbaaaao...
        ...obbbbbaaaAo..
        ...obbkKcaaaAAo.
        ....oBBBbaaaAAo.
        .....ooooAAooo..
    ''',
    'body_left_walk': '''
        ....oobbaaaao...
        ...obbbbbaaaAAo.
        ....oCCbkKaaAAo.
    ''',
    'body_left_walk2': '''
        ....oobbaaaao...
        ...okKbbbaaaAAo.
        ....ooBBBbaaAAo.
    ''',
}


def person_ow(spec, view, phase):
    key = spec['key']
    d = KEEPERS_OW[key]
    legs = d['legs'][view]
    coat = d.get('coat', 0)
    head = d['head_' + view]
    body_s = d['body_' + view]
    bs = len(_parse16(body_s))
    if phase == 0:
        return _compose(head, body_s, legs[0], bob=False, coat=coat, body_stand_rows=bs)
    if view == 'left':
        bw = d['body_left_walk'] if phase == 1 else d['body_left_walk2']
        return _compose(head, bw, legs[phase], bob=True, coat=coat, body_stand_rows=bs)
    bw = d['body_%s_walk' % view]
    return _compose(head, bw, legs[1], bob=True, mirror_lower=(phase == 2), coat=coat, body_stand_rows=bs)


def frames_ow(spec):
    return [person_ow(spec, v, ph) for v, ph in VIEWS]
