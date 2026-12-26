"""Shared pieces for the engine art modules (engine/art_<set>.py)."""

from core import Img
import flora as F
import terrain as T

from .load import over, tile, minus


def on_ground(img, ground):
    """An object image over tiled opaque ground (building stamps)."""
    return over(tile(ground, img.w, img.h), img)


def cell_of(img, cx, cy):
    return img.crop(cx * 16, cy * 16, 16, 16)


# ---------------------------------------------------------------------------
# masses
# ---------------------------------------------------------------------------

NB = ((0, -1), (1, -1), (1, 0), (1, 1), (0, 1), (-1, 1), (-1, 0), (-1, -1))


def grid_mask(mask):
    """Neighbour bit mask -> mask(cx, cy) on a 3x3 grid (centre (1, 1))."""
    on = {(1, 1)}
    for i, (dx, dy) in enumerate(NB):
        if mask & (1 << i):
            on.add((1 + dx, 1 + dy))
    return lambda cx, cy: (cx, cy) in on


def forest_render(k, leaf, leaf_out, bark, bark_out, seed=1, r=7.2, snow=None, trunks=True):
    """fn(mask) -> 48x48 Img (colour names): the forest canopy of a cell
    (centre) with the given neighbours, drawn like tiles2 forest_wall."""
    def render(mask):
        img = F.lattice_render(grid_mask(mask), 48, 48, leaf, leaf_out, seed, r=r,
                               bottom='trunks' if trunks else None,
                               trunks=(bark, bark_out) if trunks else None, snow=snow)
        return k.paint(img)
    return render


def forest_mass(render, top='TREE_TOP', bottom='TREE_BOTTOM'):
    return {'render': render, 'layer': {top: 'top', bottom: 'mid'}}


def hedge_piece(k, leaf, leaf_out, seed, base, cells):
    """One 16x16 hedge cell: cells = set of (dx, dy) neighbours that are
    hedge too (the centre is always hedge)."""
    on = {(1, 1)} | {(1 + dx, 1 + dy) for (dx, dy) in cells}

    def mask(cx, cy):
        return (cx, cy) in on
    img = F.lattice_render(mask, 48, 48, leaf, leaf_out, seed, period=16, r=4.6, ry=4.6 * 0.85,
                           centers=((4, 4.5), (12, 4.5), (0, 11.5), (8, 11.5)), lobes=2)
    if base:
        for y in range(47):
            for x in range(48):
                if img.p[y][x] is not None and img.p[y + 1][x] is None and not mask(x // 16, (y + 1) // 16):
                    img.p[y][x] = base
    return k.paint(img).crop(16, 16, 16, 16)


# ---------------------------------------------------------------------------
# elevation
# ---------------------------------------------------------------------------

def shadow(role):
    img = Img(16, 16)
    for y in range(16):
        img.p[y][0] = role
        if y % 2 == 0:
            img.p[y][1] = role
    return img


def mouth(face_cell, dark, rim):
    img = face_cell.copy()
    for y in range(3, 16):
        for x in range(2, 14):
            dx = (x + 0.5 - 8) / 5.8
            dy = (y + 0.5 - 16) / 12.5
            d = dx * dx + dy * dy
            if d < 1.0:
                img.p[y][x] = dark
            elif d < 1.35:
                img.p[y][x] = rim
    return img


def elev(k, ground, stairs_roles, face_prefix='', deck=('bridge_h', 'bridge_v'), rock_out='r0', rock_dk='r1',
         shadow_role=None):
    """ElevArt pieces from a set's cliff entries (docs/TILES2.md 4.6).
    ground: the high/low ground tile the rim is drawn over.
    stairs_roles: (step_hi, step, riser, outline, side) for T.stairs."""
    p = face_prefix
    rim = minus(k.img(p + 'cliff_top'), ground)
    face9 = k.img(p + 'cliff_face')
    face1 = k.img(p + 'cliff_face_single')
    hi, mid, riser, out, side = stairs_roles
    st = k.paint(T.stairs(hi, mid, riser, out, side, 1, 1))
    st = over(Img(16, 16), st)
    stw = st.rot90()
    ste = stw.flip_h()
    ledge = minus(k.cells(p + 'ledge', 0, 0, 4, 1), ground)
    dh = k.img(deck[0]) if k.has(deck[0]) else None
    dv = k.img(deck[1]) if k.has(deck[1]) else None
    return {'rim': rim, 'face9': face9, 'face1': face1, 'stairs': [st, st, stw, ste],
            'deck_h': dh, 'deck_v': dv,
            'mouth': mouth(cell_of(face1, 1, 0), k.role(rock_out), k.role(rock_dk)),
            'ledge': ledge, 'shadow': shadow(k.role(shadow_role or rock_dk))}


# ---------------------------------------------------------------------------
# bridges as single cells (old BRIDGE_H / BRIDGE_V decor tile along a span)
# ---------------------------------------------------------------------------

def bridge_cell_h(bh):
    """48x32 E-W bridge -> one 16x16 cell with both railings."""
    img = Img(16, 16)
    img.paste(bh.crop(16, 0, 16, 8), 0, 0)
    img.paste(bh.crop(16, 24, 16, 8), 0, 8)
    return img


def bridge_cell_v(bv):
    img = Img(16, 16)
    img.paste(bv.crop(0, 16, 8, 16), 0, 0)
    img.paste(bv.crop(24, 16, 8, 16), 8, 0)
    return img


# ---------------------------------------------------------------------------
# decor tables
# ---------------------------------------------------------------------------

def _fit(img, w, h, align='bottom'):
    """Place a smaller image into a w x h cell footprint (bottom-left,
    centred horizontally by whole cells)."""
    if (img.w, img.h) == (w * 16, h * 16):
        return img
    if img.w > w * 16 or img.h > h * 16:
        return None
    out = Img(w * 16, h * 16)
    ox = ((w * 16 - img.w) // 2) // 8 * 8
    oy = h * 16 - img.h if align == 'bottom' else 0
    out.paste(img, ox, oy)
    return out


def decor_table(k, kinds, table):
    """kinds: [(name, w, h)] the set must provide; table: {kind: spec}.
    spec: 'entry' (same size, or smaller: padded into the footprint),
    'entry@cx,cy' (the footprint cropped from cell cx, cy of the entry),
    an Img, a list of frames or (frames, period). Unlisted kinds try their
    lower-case name. Raises one error listing every problem."""
    out, bad = {}, []
    for (name, w, h) in kinds:
        spec = table.get(name, name.lower())
        if not isinstance(spec, str):
            out[name] = spec
            continue
        ent, at = spec, None
        if '@' in spec:
            ent, at = spec.split('@')
            at = tuple(int(v) for v in at.split(','))
        if not k.has(ent):
            bad.append('%s: no entry %r' % (name, ent))
            continue
        ew, eh = k.size(ent)
        n = k.nframes(ent)
        frames = []
        for f in range(n):
            if at:
                if at[0] + w > ew or at[1] + h > eh:
                    bad.append('%s: %s@%s outside %dx%d' % (name, ent, at, ew, eh))
                    break
                frames.append(k.cells(ent, at[0], at[1], w, h, f))
            else:
                im = _fit(k.img(ent, f), w, h)
                if im is None:
                    bad.append('%s (%dx%d): %s is %dx%d' % (name, w, h, ent, ew, eh))
                    break
                frames.append(im)
        else:
            per = k.entry(ent).get('period') or 16
            out[name] = (frames, per) if n > 1 else frames[0]
    if bad:
        raise ValueError('%s decor:\n  ' % k.name + '\n  '.join(bad))
    return out


def blend_block(k, inner, outer, rim_in=None, rim_out=None, lip=None, seed=2, **kw):
    """rmxp16 block of ground `inner` laid over ground `outer` (16x16 each)."""
    return k.paint(T.material_autotile(inner, outer, rim_in=rim_in, rim_out=rim_out, lip=lip, seed=seed, **kw))


def pair(a, b):
    """Two cells side by side (2x1 from two 1x1 images)."""
    img = Img(a.w + b.w, max(a.h, b.h))
    img.paste(a, 0, 0)
    img.paste(b, a.w, 0)
    return img


def at_bottom(img, w, h, ox=0):
    out = Img(w * 16, h * 16)
    out.paste(img, ox, h * 16 - img.h)
    return out


def over_tiled(img, ground):
    return over(tile(ground, img.w, img.h), img)


# ---------------------------------------------------------------------------
# buildings in an old stamp's footprint (door cell kept)
# ---------------------------------------------------------------------------

def house(k, st, w, h, door_col, **kw):
    import buildings as B
    kw.setdefault('door_w', 14)
    return k.paint(B.house(w * 16, h * 16, st, door_at=door_col * 16 + 8, **kw))


def hearth(k, st, w, h, door_col, flame, **kw):
    """Hearth Hall with the flame plate on its door: flame = (hot, mid,
    dark) roles from the roof's bank (the door tiles use that bank)."""
    import buildings as B
    kw.setdefault('roof_h', h * 16 // 2 - 2)
    kw.setdefault('beams', True)
    img = B.house(w * 16, h * 16, st, door_at=door_col * 16 + 8, door_w=16, **kw)
    B.flame_emblem(*flame)(img, door_col * 16 + 8, h * 16 - 13)
    return k.paint(img)
