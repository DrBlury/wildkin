/*
 * Battle move animations and "feel".
 *
 * Every move names an animation kind (AK_*), particles, colours and a
 * repeat count (see MOVES in moves.h). A kind is a small timeline: wind-up,
 * travel, impact, follow-through. At the impact frame anim_impact() fires
 * the shared hit feedback, scaled by how hard the hit was (weak spot,
 * perfect strike, shrugged off, the last blow):
 *
 *   hit-stop     the animation freezes for a few frames
 *   flash        the target's palette goes white, then fades back
 *   squash       the target squashes (affine sprite) and springs back
 *   knockback    the target is pushed away and eases back
 *   shake        screen shake that decays
 *   sparks       particles fly off the point of impact
 *
 * Big moves also blend the battle background palette toward a colour for
 * their type (darker for DUSK, warmer for BLAZE, cooler for FROST...).
 *
 * The scene is pseudo-3D (anim3d.c): moves place particles in a world
 * space seen by a camera behind the ally, so projectiles grow or shrink
 * with their depth and cast shadows, orbits pass behind the battler they
 * circle (dimmer), rings and vortices lie flat on the ground (affine
 * rotate + squash), debris tumbles with gravity and bounces, and big
 * blows punch the camera in. Impacts add a 3D spark burst.
 *
 * With opt.battle_anims off only a short version plays: the hit flash and
 * shake (or a tint pulse for status moves).
 *
 * OBJ VRAM and palettes while a bout is on screen (tiles are 4bpp 8x8):
 *   256..383   the two battlers (64x64 each)            banks 10, 11
 *   384..399   the thrown lantern (4 frames of 16x16)   bank 9
 *   400..      FX_COUNT 16x16 particles (4 tiles each), then FXB_COUNT
 *              32x32 ones (16 tiles each), then the 2 lantern marks:
 *              OT_FX .. OT_FX_END - 1 (400..857 with 86 small and 7 big
 *              particles; the 10 small + 3 big pseudo-3D ones of
 *              tools/bout_fx3d.py are included in that range)
 *   OT_FX_END..1023  free for other battle art (166 tiles), e.g. the runes
 *   banks 12 / 13  particles in the move's colours (A: main ramp, B: the
 *                  secondary one), 14 hits and sparks (warm white),
 *                  8 (OBANK_FX_C) the dimmed "far side" of FX_A plus the
 *                  shadow colour (index 1), 15 lantern light (shared).
 *   banks 0..7 are not touched by the animations (free during a bout).
 * Affine matrices: the animations take at most A3_AFF_CAP (24) of the 32 per
 * frame (anim3d.c shares them between equal transforms); the battlers and
 * the HUD sparkles use the rest.
 */

#define ENEMY_X 144
#define ENEMY_Y 8
#define ALLY_X 40
#define ALLY_Y 48

/* OBJ tiles after the small particles: the big particles and the
 * wild-HUD lantern mark. Static FX MUST stay below OT_PAIR_FOE (864). */
#define OT_FX_BIG      (OT_FX + FX_COUNT * 4)
#define OBANK_LIGHT    15   /* warm lantern light (glows, send-out bursts) */
#define OT_LANTERN_MINI (OT_FX_BIG + FXB_COUNT * 16)
#define OT_FX_END      (OT_LANTERN_MINI + 2)  /* first OBJ tile the animations leave alone */
#define OBANK_FX_C     8    /* the far side of FX_A (dimmed) and the shadow colour */
/* Dynamic 32x32 spectacle setpieces live in uncontested OBJ 128..255 during move anims
 * (outside portraits 0..127, battlers 256..383, static FX 400..863, and pair mons 864..991). */
#define OT_FX_DYN      128
#define FXDB_SLOTS     8

typedef char FxObjBudgetCheck[(OT_FX_END <= 864) ? 1 : -1];

static s8 fxdb_slot_id[FXDB_SLOTS];
static int fxdb_slot_next;

static void fxdb_reset(void)
{
    for (int i = 0; i < FXDB_SLOTS; i++) fxdb_slot_id[i] = -1;
    fxdb_slot_next = 0;
}

static int fxdb_tile(int id)
{
    if (id < 0 || id >= FXDB_COUNT) return OT_FX_BIG;
    for (int i = 0; i < FXDB_SLOTS; i++)
        if (fxdb_slot_id[i] == id) return OT_FX_DYN + i * 16;
    int slot = fxdb_slot_next;
    fxdb_slot_next = (fxdb_slot_next + 1) % FXDB_SLOTS;
    copy32(VRAM_OBJ_TILES + (OT_FX_DYN + slot * 16) * 8, fx_dyn_big_gfx[id], 16 * 8);
    fxdb_slot_id[slot] = (s8)id;
    return OT_FX_DYN + slot * 16;
}

enum { ANIM_MOVE, ANIM_STAT, ANIM_STATUS, ANIM_SHORT, ANIM_MISS, ANIM_TRAIT, ANIM_REACT, ANIM_LEGEND };

static struct {
    int active, mode, kind, move, side, target, t, dur, variant, flags;
    int fx, fx2, count, type;
    int last_impact;          /* t of the last impact fired (not re-fired while frozen) */
    int impacted;
    /* per-frame outputs, reset every frame */
    int mon_dx[BATTLE_ACTORS], mon_dy[BATTLE_ACTORS];
    int hide[BATTLE_ACTORS];
    int tint_side, tint_amount;
    u16 tint_color;
    int bg_amount;            /* 0..16 background tint wanted this frame */
    u16 bg_color;
    int wobble;               /* BG0 per-line wobble amplitude (px) */
    int mosaic;               /* 0..15 */
    int afterimage;           /* draw the attacker's afterimages */
    int scale_x[BATTLE_ACTORS], scale_y[BATTLE_ACTORS]; /* extra 8.8 scale from the kind (1 = none) */
    int bright;               /* screen brightness this frame (-16..16) */
} anim;

/* Hit feedback that outlives a single animation frame. */
static struct {
    int hitstop;
    int shake;                /* amplitude, 1/16 px */
    int shake_v;              /* 1 = mostly vertical */
    int flash[BATTLE_ACTORS];             /* white flash frames */
    int sx[BATTLE_ACTORS], sy[BATTLE_ACTORS], vx[BATTLE_ACTORS], vy[BATTLE_ACTORS];   /* squash & stretch springs (8.8) */
    int kb[BATTLE_ACTORS];                /* knockback, 1/16 px, decays */
    int zoom;                 /* camera punch-in (8.8 above 256), decays */
    int bright;               /* screen flash frames (brightness +) */
    int mosaic;               /* stepped REG_MOSAIC impact burst (decays) */
    int bg_amount;            /* eased background tint 0..16 (x16 fixed) */
    u16 bg_color;
    int trail_x[BATTLE_ACTORS][8], trail_y[BATTLE_ACTORS][8], trail_n;  /* afterimage history */
} feel;

static int side_cx(int side)
{
    if (battle.pair) {
        static const u8 PAIR_CX[BATTLE_ACTORS] = { 35, 195, 89, 142 };
        return PAIR_CX[side];
    }
    return side == SIDE_ENEMY ? ENEMY_X + 32 : ALLY_X + 32;
}
static int side_cy(int side)
{
    if (battle.pair) {
        static const u8 PAIR_CY[BATTLE_ACTORS] = { 78, 51, 79, 52 };
        return PAIR_CY[side];
    }
    return side == SIDE_ENEMY ? ENEMY_Y + 34 : ALLY_Y + 30;
}
/* ground line under a battler (for dust, cracks, geysers) */
static int side_gy(int side) { return side_cy(side) + ((side & 1) ? 28 : 32); }

/* Reuse the established 3D camera, with independently placed pair actors. */
static int pair_w3_side_x(int side)
{
    static const s8 PAIR_X[BATTLE_ACTORS] = { -37, 27, 17, -48 };
    return w3_side_x(side & 1) + (battle.pair ? PAIR_X[side] : 0);
}
static int pair_w3_side_z(int side) { return w3_side_z(side & 1); }
static int pair_w3_side_h(int side)
{
    static const s8 PAIR_H[BATTLE_ACTORS] = { 0, -15, -1, -16 };
    return w3_side_h(side & 1) + (battle.pair ? PAIR_H[side] : 0);
}
static void pair_w3_path(int from, int to, int k, int arc, int *x, int *y, int *z)
{
    w3_path(from & 1, to & 1, k, arc, x, y, z);
    if (battle.pair) {
        *x += ((pair_w3_side_x(from) - w3_side_x(from & 1)) * (256 - k) +
               (pair_w3_side_x(to) - w3_side_x(to & 1)) * k) / 256;
        *y += ((pair_w3_side_h(from) - w3_side_h(from & 1)) * (256 - k) +
               (pair_w3_side_h(to) - w3_side_h(to & 1)) * k) / 256;
    }
}

/* Triangle-wave sine approximation: returns -64..64 for phase 0..255. */
static int tri_sin(int phase)
{
    phase &= 255;
    if (phase < 64) return phase;
    if (phase < 192) return 128 - phase;
    return phase - 256;
}

/* Smoother sine from a quarter table: -64..64 for phase 0..255. */
static int soft_sin(int phase)
{
    static const s8 Q[17] = { 0, 6, 12, 18, 24, 30, 35, 40, 45, 49, 53, 56, 59, 61, 62, 63, 64 };
    phase &= 255;
    int q = phase & 63, sgn = phase < 128 ? 1 : -1;
    if (phase & 64) q = 64 - q;
    int i = q >> 2, f = q & 3;
    int v = Q[i] + ((i < 16 ? Q[i + 1] - Q[i] : 0) * f >> 2);
    return v * sgn;
}

/* Ease-out (quadratic): 0..n -> 0..256 */
static int ease_out(int t, int n)
{
    if (n <= 0 || t >= n) return 256;
    if (t <= 0) return 0;
    int u = n - t;
    return 256 - u * u * 256 / (n * n);
}

/* Ease-in (quadratic): 0..n -> 0..256 */
static int ease_in(int t, int n)
{
    if (n <= 0 || t >= n) return 256;
    if (t <= 0) return 0;
    return t * t * 256 / (n * n);
}

/* cos(a) kept at least `min` away from 0 (sign kept): the x scale of
 * something tumbling over (negative = its back side, mirrored). */
static int tumble(int a, int min)
{
    int c = a3_cos(a);
    if (c >= 0 && c < min) return min;
    if (c < 0 && c > -min) return -min;
    return c;
}

static int atleast(int v, int m) { return v < m ? m : v; }

/* Presentation-only randomness, so animations never shift the rules' RNG. */
static u32 fx_rng_state = 0x2468ACEu;

static int fx_rand(int n)
{
    fx_rng_state = fx_rng_state * 1103515245u + 12345u;
    return n > 0 ? (int)(((fx_rng_state >> 16) * (u32)n) >> 16) : 0;   /* no division */
}

static u16 mix15(u16 c, u16 d, int num, int den)
{
    int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
    int r2 = d & 31, g2 = (d >> 5) & 31, b2 = (d >> 10) & 31;
    r += (r2 - r) * num / den;
    g += (g2 - g) * num / den;
    b += (b2 - b) * num / den;
    return RGB15(r, g, b);
}

/* mix15 with a power-of-two denominator (no divisions): num / (1 << sh) */
static u16 mix15_sh(u16 c, u16 d, int num, int sh)
{
    int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
    int r2 = d & 31, g2 = (d >> 5) & 31, b2 = (d >> 10) & 31;
    r += ((r2 - r) * num) >> sh;
    g += ((g2 - g) * num) >> sh;
    b += ((b2 - b) * num) >> sh;
    return RGB15(r & 31, g & 31, b & 31);
}

static u16 scale15(u16 c, int pct)
{
    int r = (c & 31) * pct / 100, g = ((c >> 5) & 31) * pct / 100, b = ((c >> 10) & 31) * pct / 100;
    return RGB15(clampi(r, 0, 31), clampi(g, 0, 31), clampi(b, 0, 31));
}

/* Particle palette: value ramp of `main` (1..6) plus `sec` (7..9). */
static void build_fx_palette(int bank, u16 main, u16 sec)
{
    u16 *p = obj_palette + bank * 16;
    const u16 white = RGB15(31, 31, 31);
    p[0] = 0;
    p[1] = mix15(scale15(main, 25), RGB15(2, 2, 8), 1, 3);
    p[2] = scale15(main, 58);
    p[3] = main;
    p[4] = mix15(main, white, 35, 100);
    p[5] = mix15(main, white, 65, 100);
    p[6] = mix15(main, white, 92, 100);
    p[7] = scale15(sec, 55);
    p[8] = sec;
    p[9] = mix15(sec, white, 55, 100);
}

/* Rainbow hue for palette cycling (0..191). */
static u16 hue15(int h)
{
    h %= 192;
    if (h < 0) h += 192;
    int s = h / 32, f = (h % 32) * 31 / 32, up = f, dn = 31 - f;
    switch (s) {
    case 0: return RGB15(31, up, 6);
    case 1: return RGB15(dn, 31, 6);
    case 2: return RGB15(6, 31, up);
    case 3: return RGB15(6, dn, 31);
    case 4: return RGB15(up, 6, 31);
    default: return RGB15(31, 6, dn);
    }
}

/* Background tint per move type: colour and strength (0..16). */
static const u16 TYPE_TINT[TYPE_COUNT] = {
    RGB15(31, 28, 20), RGB15(31, 18, 4), RGB15(6, 14, 31), RGB15(22, 31, 8), RGB15(31, 31, 10),
    RGB15(18, 28, 31), RGB15(31, 22, 14), RGB15(16, 4, 22), RGB15(20, 13, 6), RGB15(26, 31, 31),
    RGB15(31, 12, 26), RGB15(24, 28, 12), RGB15(3, 1, 8), RGB15(6, 6, 22),
    /* HOLLOW grave-moss dusk, RELIC old gilt, METAL cold steel, ASTRAL night sky */
    RGB15(8, 13, 10), RGB15(30, 22, 8), RGB15(14, 18, 25), RGB15(6, 4, 18),
};
static const u8 TYPE_TINT_AMT[TYPE_COUNT] = { 3, 7, 5, 5, 6, 7, 3, 6, 5, 4, 6, 4, 10, 8, 8, 5, 6, 10 };

/* Type flavour sound played when a move starts. */
static const u8 TYPE_SFX[TYPE_COUNT] = {
    SFX_SWING, SFX_FIRE, SFX_SPLASH, SFX_LEAF, SFX_ZAP, SFX_ICE, SFX_SWING, SFX_VENOM,
    SFX_ROCK, SFX_WIND, SFX_DREAM, SFX_BUZZ, SFX_DUSK, SFX_WYRM,
    SFX_HOLLOW, SFX_RELIC, SFX_METAL, SFX_ASTRAL,   /* HOLLOW RELIC METAL ASTRAL */
};

/* ---------------- particles that outlive an animation ---------------- */

enum { PK_FX, PK_BIG_GROW, PK_RING_GROW, PK_SPARK };

typedef struct {
    s16 x, y, vx, vy;         /* 1/16 px */
    u8 kind, fx, bank, life, max;
    s8 grav;
} Particle;

#define PART_MAX 24
static Particle parts[PART_MAX];

static void part_add(int kind, int x, int y, int vx, int vy, int fx, int bank, int life, int grav)
{
    for (int i = 0; i < PART_MAX; i++) {
        if (parts[i].life) continue;
        Particle *p = &parts[i];
        p->kind = (u8)kind;
        p->x = (s16)(x * 16);
        p->y = (s16)(y * 16);
        p->vx = (s16)vx;
        p->vy = (s16)vy;
        p->fx = (u8)fx;
        p->bank = (u8)bank;
        p->life = p->max = (u8)life;
        p->grav = (s8)grav;
        return;
    }
}

/*
 * World-space particles (anim3d.c): debris, sparks, spray and dust that fly
 * in 3D with gravity, bounce on the ground, tumble and are sorted against
 * the battlers (behind the one they are further away than).
 */
enum {
    P3_BOUNCE = 1,    /* bounces off the ground (y = 0) */
    P3_SHADOW = 2,    /* casts a shadow on the ground */
    P3_TUMBLE = 4,    /* flips over while it spins (x scale = cos) */
    P3_SHRINK = 8,    /* shrinks away over its last frames */
    P3_FLAT = 16,     /* lies flat on the ground (dust rings, ripples) */
    P3_BIG = 32,      /* fx is an FXB_* 32x32 particle */
};

typedef struct {
    s16 x, y, z, vx, vy, vz;  /* 1/16 world units */
    u8 fx, bank, life, max, rot, flags;
    s8 vrot, grav;
} P3;

#define P3_MAX 24
EWRAM_BSS static P3 p3s[P3_MAX];   /* (IWRAM is kept for the stack) */

static int anim_frozen;         /* 1 while a hit-stop holds the animation frame */

static void p3_add(int x, int y, int z, int vx, int vy, int vz, int fx, int bank, int life, int grav, int vrot,
                   int flags)
{
    if (anim_frozen) return;   /* a held frame is drawn again: do not emit twice */
    for (int i = 0; i < P3_MAX; i++) {
        if (p3s[i].life) continue;
        P3 *p = &p3s[i];
        p->x = (s16)(x * 16);
        p->y = (s16)(y * 16);
        p->z = (s16)(z * 16);
        p->vx = (s16)vx;
        p->vy = (s16)vy;
        p->vz = (s16)vz;
        p->fx = (u8)fx;
        p->bank = (u8)bank;
        p->life = p->max = (u8)life;
        p->grav = (s8)grav;
        p->vrot = (s8)vrot;
        p->rot = (u8)fx_rand(256);
        p->flags = (u8)flags;
        return;
    }
}

static void parts_clear(void)
{
    for (int i = 0; i < PART_MAX; i++) parts[i].life = 0;
    for (int i = 0; i < P3_MAX; i++) p3s[i].life = 0;
}

/* ---------------- sprite helpers ---------------- */

static int shake_x, shake_y;  /* this frame's screen shake (px) */
static unsigned anim_frame;   /* frames drawn (drives shake and breathing) */
/* 1 while anim_update() runs a step that is not shown (opt.battle_speed
 * steps twice per frame): the state advances but no sprite is pushed. */
static int anim_nodraw;

/*
 * The one place particles reach OAM: a 16x16 particle centred on screen
 * point (x, y), scaled sx, sy (8.8; negative mirrors) and turned `rot`.
 * Near-plain transforms use a plain sprite (flips for mirroring); the rest
 * take a shared matrix from anim3d.c. Goes to the back layer when open.
 */
static int fx_coarse;            /* 1: round transforms harder (more sprites share a matrix) */
static int fx_flags;             /* OR-ed into every particle: ATTR0_BLEND for see-through wind, mist */

static void fx_draw(int x, int y, int fx, int bank, int sx, int sy, int rot, int flags)
{
    if (anim_nodraw) return;
    flags |= fx_flags;
    x += shake_x - 8;
    y += shake_y - 8;
    int tile = OT_FX + fx * 4;
    int ax = sx < 0 ? -sx : sx, ay = sy < 0 ? -sy : sy;
    rot = (rot + (fx_coarse ? 8 : 4)) & (fx_coarse ? 0xF0 : 0xF8);    /* the steps a3_matrix keeps */
    if (!rot && ax > 236 && ax < 276 && ay > 236 && ay < 276) {
        if (sx < 0) flags ^= ATTR1_HFLIP;
        if (sy < 0) flags ^= ATTR1_VFLIP;
        a3_push(x, y, tile, SQ16, bank, flags, -1, 0);
        return;
    }
    if (fx_coarse) {
        sx = (sx + 16) & ~31;
        sy = (sy + 16) & ~31;
    }
    int big = ax > 264 || ay > 264 || (rot && (ax > 232 || ay > 232));
    a3_push(x, y, tile, SQ16, bank, flags, a3_affine(sx, sy, rot), big);
}

/* Screen-space particles (the camera is applied by the depth of the line). */
static void fx_cam(int *x, int *y) { a3_cam_apply(x, y, a3_line_scale(*y)); }

static void fx_spr(int x, int y, int fx, int bank)
{
    fx_cam(&x, &y);
    fx_draw(x, y, fx, bank, 256, 256, 0, 0);
}

static void fx_spr_flip(int x, int y, int fx, int bank, int flags)
{
    fx_cam(&x, &y);
    fx_draw(x, y, fx, bank, 256, 256, 0, flags);
}

/* Particle with scale (8.8) and rotation (0..255). */
static void fx_spr_aff(int x, int y, int fx, int bank, int scale, int rot)
{
    fx_cam(&x, &y);
    fx_draw(x, y, fx, bank, scale, scale, rot, 0);
}

static void fx_spr_aff2(int x, int y, int fx, int bank, int sx, int sy, int rot)
{
    fx_cam(&x, &y);
    fx_draw(x, y, fx, bank, sx, sy, rot, 0);
}

/* 32x32 particle (FXB_*) scaled; only enables double-size box when needed so
 * scanline OBJ cycle cost stays minimal. flat: turned in its own plane, then squashed. */
static void big_draw(int x, int y, int fxb, int bank, int sx, int sy, int rot, int flat, int flags)
{
    if (anim_nodraw) return;
    int ax = sx < 0 ? -sx : sx, ay = sy < 0 ? -sy : sy;
    rot = (rot + 4) & 0xF8;
    if (!rot && !flat && ax > 240 && ax < 272 && ay > 240 && ay < 272) {
        if (sx < 0) flags ^= ATTR1_HFLIP;
        if (sy < 0) flags ^= ATTR1_VFLIP;
        a3_push(x - 16 + shake_x, y - 16 + shake_y, OT_FX_BIG + fxb * 16, SQ32, bank, flags, -1, 0);
        return;
    }
    int dbl = ax > 256 || ay > 256 || (rot && !flat && (ax > 208 || ay > 208));
    int aff = flat ? a3_affine_flat(sx, sy, rot) : a3_affine(sx, sy, rot);
    a3_push(x - 16 + shake_x, y - 16 + shake_y, OT_FX_BIG + fxb * 16, SQ32, bank, flags, aff, dbl);
}

static void big_spr(int x, int y, int fxb, int bank, int sx, int sy)
{
    fx_cam(&x, &y);
    big_draw(x, y, fxb, bank, sx, sy, 0, 0, 0);
}

/* Dynamic 32x32 setpiece (FXDB_*), uploaded on demand to OBJ 128..255. */
static void dyn_big_draw(int x, int y, int fxdb, int bank, int sx, int sy, int rot, int flat, int flags)
{
    if (anim_nodraw) return;
    int tile = fxdb_tile(fxdb);
    int ax = sx < 0 ? -sx : sx, ay = sy < 0 ? -sy : sy;
    rot = (rot + 4) & 0xF8;
    flags |= fx_flags;
    if (!rot && !flat && ax > 240 && ax < 272 && ay > 240 && ay < 272) {
        if (sx < 0) flags ^= ATTR1_HFLIP;
        if (sy < 0) flags ^= ATTR1_VFLIP;
        a3_push(x - 16 + shake_x, y - 16 + shake_y, tile, SQ32, bank, flags, -1, 0);
        return;
    }
    int dbl = ax > 256 || ay > 256 || (rot && !flat && (ax > 208 || ay > 208));
    int aff = flat ? a3_affine_flat(sx, sy, rot) : a3_affine(sx, sy, rot);
    a3_push(x - 16 + shake_x, y - 16 + shake_y, tile, SQ32, bank, flags, aff, dbl);
}

static void dyn_big_spr(int x, int y, int fxdb, int bank, int sx, int sy, int rot, int flags)
{
    fx_cam(&x, &y);
    dyn_big_draw(x, y, fxdb, bank, sx, sy, rot, 0, flags);
}

/* Hitstop-safe multi-beat SFX helpers (never re-trigger while hitstop freezes anim.t). */
static void anim_sfx_at(int t0, int sfx)
{
    if (!anim_frozen && anim.t == t0) a3_sfx_cue(sfx);
}

static void anim_sfx_every(int t0, int t1, int step, int sfx)
{
    if (!anim_frozen && anim.t >= t0 && anim.t < t1 && ((anim.t - t0) % step) == 0) a3_sfx_cue(sfx);
}

/* A flat particle: turned in its own plane, then squashed (a wheel or
 * disc seen at an angle). */
static void fx_flat(int x, int y, int fx, int bank, int sx, int sy, int rot)
{
    if (anim_nodraw) return;
    int big = absi(sx) > 256 || absi(sy) > 256;
    a3_push(x + shake_x - 8, y + shake_y - 8, OT_FX + fx * 4, SQ16, bank, 0, a3_affine_flat(sx, sy, rot), big);
}

/* Two-frame particles flicker between fx and fx2 when they are a pair. */
static int fx_frame(int fx, int fx2, int t)
{
    int paired = (fx == FX_FLAME_A && fx2 == FX_FLAME_B) || (fx == FX_FLAME_B && fx2 == FX_FLAME_A) ||
                 (fx == FX_LEAF_A && fx2 == FX_LEAF_B) || (fx == FX_SPARK_A && fx2 == FX_SPARK_B) ||
                 (fx == FX_SPARK_B && fx2 == FX_SPARK_A);
    return paired && ((t >> 2) & 1) ? fx2 : fx;
}

static int fx_is_hit(int fx)
{
    return fx == FX_IMPACT || fx == FX_IMPACT_SMALL || fx == FX_STAR || fx == FX_BURST;
}

/* ---------------- 3D drawing (world space, see anim3d.c) ---------------- */

/* The far bank of a bank: particles behind a battler are drawn dimmer. */
static int bank_far(int bank) { return bank == OBANK_FX_A || bank == OBANK_FX_B ? OBANK_FX_C : bank; }

/* Draw FX `fx` at world point (x, y, z). mul scales the perspective size,
 * msx / msy (8.8) squash or mirror it (tumbling), rot turns it. ref: the
 * battler it is sorted against (-1: always in front). */
static void fx3t(int x, int y, int z, int fx, int bank, int msx, int msy, int rot, int ref)
{
    if (anim_nodraw) return;
    int px, py, s = w3_proj(x, y, z, &px, &py);
    int sc = w3_spr_scale(s);
    int back = ref >= 0 && z > pair_w3_side_z(ref) + 3;
    if (sc > 500) sc = 500;                          /* the double-size box holds 2x */
    if (back) a3_back_begin();
    int was = fx_coarse;
    fx_coarse = 1;                                   /* world particles share matrices more */
    fx_draw(px, py, fx, back ? bank_far(bank) : bank, (sc * msx) >> 8, (sc * msy) >> 8, rot, 0);
    fx_coarse = was;
    if (back) a3_back_end();
}

static void fx3(int x, int y, int z, int fx, int bank, int mul, int rot, int ref)
{
    fx3t(x, y, z, fx, bank, mul, mul, rot, ref);
}

/* Around a battler: (lx, ly, lz) from the spot it stands on. */
static void fx3_at(int side, int lx, int ly, int lz, int fx, int bank, int mul, int rot)
{
    fx3(pair_w3_side_x(side) + lx, ly, pair_w3_side_z(side) + lz, fx, bank, mul, rot, side);
}

/* A 32x32 particle at a world point, facing the camera. */
static void big3(int x, int y, int z, int fxb, int bank, int mul, int rot, int ref)
{
    if (anim_nodraw) return;
    int px, py, s = w3_proj(x, y, z, &px, &py);
    int sc = (w3_spr_scale(s) * mul) >> 8;
    int back = ref >= 0 && z > pair_w3_side_z(ref) + 3;
    if (back) a3_back_begin();
    big_draw(px, py, fxb, back ? bank_far(bank) : bank, sc, sc, rot, 0, 0);
    if (back) a3_back_end();
}

/* A dynamic 32x32 setpiece at a world point, with independent scale & depth sort. */
static void dyn_big3t(int x, int y, int z, int fxdb, int bank, int msx, int msy, int rot, int ref, int flags)
{
    if (anim_nodraw) return;
    int px, py, s = w3_proj(x, y, z, &px, &py);
    int sc = w3_spr_scale(s);
    int back = ref >= 0 && z > pair_w3_side_z(ref) + 3;
    if (back) a3_back_begin();
    dyn_big_draw(px, py, fxdb, back ? bank_far(bank) : bank, (sc * msx) >> 8, (sc * msy) >> 8, rot, 0, flags);
    if (back) a3_back_end();
}

static void dyn_big3(int x, int y, int z, int fxdb, int bank, int mul, int rot, int ref)
{
    dyn_big3t(x, y, z, fxdb, bank, mul, mul, rot, ref, 0);
}

/* A dynamic 32x32 setpiece lying flat on the ground (e.g. FXDB_SIGIL, FXDB_CROWN). */
static void dyn_ring3(int x, int y, int z, int r, int fxdb, int bank, int spin, int back)
{
    if (anim_nodraw || r <= 0) return;
    if (y < 16) y += w3_floor(z);
    int px, py, s = w3_proj(x, y, z, &px, &py);
    int rs = (r * s) >> 8;
    int sq = w3_ground_squash(z);
    if (back) a3_back_begin();
    int k = atleast((rs > 28 ? 28 : rs) * 256 / 13, 16);
    dyn_big_draw(px, py, fxdb, bank, k, atleast((k * sq) >> 8, 8), spin, 1, back ? ATTR0_BLEND : 0);
    if (back) a3_back_end();
}

/*
 * A ring lying on the ground (or at height y) centred on world (x, z),
 * radius r world units, turned `spin` in its own plane: an FXB_* image
 * (its ring drawn 13 px from the centre) up to 26 px on screen (the
 * double-size box); use bead_ring3 for wider ones. back: it lies on the
 * ground: drawn behind the battlers (a ring under a battler's feet shows
 * round them) and semi-transparent, like light on the grass.
 */
static void ring3(int x, int y, int z, int r, int fxb, int bank, int spin, int back)
{
    if (anim_nodraw || r <= 0) return;
    if (y < 16) y += w3_floor(z);
    int px, py, s = w3_proj(x, y, z, &px, &py);
    int rs = (r * s) >> 8;                           /* screen radius */
    int sq = w3_ground_squash(z);
    if (back) a3_back_begin();
    int k = atleast((rs > 26 ? 26 : rs) * 256 / 13, 16);
    big_draw(px, py, fxb, bank, k, atleast((k * sq) >> 8, 8), spin, 1, back ? ATTR0_BLEND : 0);   /* on the ground: a glow */
    if (back) a3_back_end();
}

/* A ring of `n` beads on the ground (for rings too big for one sprite):
 * the far half behind the battler `ref`, the near half in front. */
static void bead_ring3(int x, int y, int z, int r, int n, int phase, int fx, int bank, int mul, int ref)
{
    for (int i = 0; i < n; i++) {
        int a = phase + i * 256 / n;
        int zz = z + ((a3_sin(a) * r) >> 8);
        fx3(x + ((a3_cos(a) * r) >> 8), y < 16 ? y + w3_floor(zz) : y, zz, fx, bank, mul, a, ref);
    }
}

/* A soft shadow on the ground under something at height h (world units). */
static void shadow3(int x, int z, int size, int h)
{
    if (anim_nodraw) return;
    int px, py, s = w3_proj(x, w3_floor(z), z, &px, &py);
    int k = (size * s) >> 8;
    k = (k * (256 - (h > 160 ? 160 : h))) >> 8;      /* smaller the higher it is */
    if (k < 24) return;
    k = (k + 16) & ~31;                              /* few sizes: they share matrices */
    a3_back_begin();
    fx_draw(px, py, FX_SHADOW, OBANK_FX_C, k, (k * w3_ground_squash(z)) >> 8, 0, ATTR0_BLEND);
    a3_back_end();
}

/* An orbit round a battler: n particles on a circle of radius r at height
 * ly, turned by `phase`; `tilt` (x/256) lifts the far side of the circle
 * (0 = level). Sorted against the battler and dimmer behind it; spin != 0
 * also turns each particle along the orbit. */
static void orbit3(int side, int ly, int r, int tilt, int phase, int n, int fx, int fx_b, int mul, int spin)
{
    int cx = pair_w3_side_x(side), cz = pair_w3_side_z(side);
    for (int i = 0; i < n; i++) {
        int a = phase + i * 256 / n;
        int c = a3_cos(a), sn = a3_sin(a);
        int x = cx + ((c * r) >> 8), z = cz + ((sn * r) >> 8);
        int y = ly + ((sn * r >> 8) * tilt >> 8);
        fx3(x, y, z, (i & 1) ? fx_b : fx, (i & 1) ? OBANK_FX_B : OBANK_FX_A, mul, spin ? a + spin : 0, side);
    }
}

/* A helix: n particles rising round a vertical axis at (x, z) from height
 * y0 to y1, radius r (shrinking by `taper` per 256 of height), `turns` x256. */
static void helix3(int side, int x, int z, int y0, int y1, int r, int taper, int turns, int phase, int n,
                   int fx, int fx_b, int mul)
{
    for (int i = 0; i < n; i++) {
        int k = i * 256 / (n > 1 ? n - 1 : 1);
        int a = phase + ((turns * k) >> 8);
        int rr = r - ((taper * k) >> 8);
        if (rr < 0) rr = 0;
        int y = y0 + (((y1 - y0) * k) >> 8);
        fx3(x + ((a3_cos(a) * rr) >> 8), y, z + ((a3_sin(a) * rr) >> 8), (i & 1) ? fx_b : fx,
            (i & 1) ? OBANK_FX_B : OBANK_FX_A, mul, a, side);
    }
}

/* Sparks / debris bursting from a battler-relative point in 3D. */
static void burst3(int side, int lx, int ly, int lz, int n, int speed, int up, int fx, int bank, int life,
                   int grav, int flags)
{
    int x = pair_w3_side_x(side) + lx, z = pair_w3_side_z(side) + lz;
    for (int i = 0; i < n; i++) {
        int a = i * 256 / n + fx_rand(24);
        int e = fx_rand(128) - 64;                   /* elevation */
        int ce = a3_cos(e);
        int v = speed * (192 + fx_rand(128)) >> 8;
        p3_add(x, ly, z, (a3_cos(a) * ce >> 8) * v >> 8, ((a3_sin(e) * v) >> 8) + up,
               (a3_sin(a) * ce >> 8) * v >> 8, fx, bank, life + fx_rand(life / 3 + 1), grav,
               (fx_rand(2) ? 1 : -1) * (6 + fx_rand(10)), flags);
    }
}

/* Sparks flying out of a point of impact (screen point on a battler). */
static void spark_burst(int x, int y, int n, int speed, int fx, int bank)
{
    int side = battle.pair && anim.active ? anim.target : x > 120 ? SIDE_ENEMY : SIDE_ALLY;
    int s = (side & 1) ? 179 : 256;
    int lx = (x - side_cx(side)) * 256 / s;
    int ly = pair_w3_side_h(side) - (y - side_cy(side)) * 256 / s;
    burst3(side, lx, ly, -6, (n + 1) >> 1, speed, 12, fx, bank, 12, 3, P3_SHRINK);
}

/* ---------------- impacts ---------------- */

/* Kick a side's squash/stretch spring: sx, sy relative to 256. */
static void squash(int side, int sx, int sy)
{
    feel.sx[side] = sx;
    feel.sy[side] = sy;
    feel.vx[side] = feel.vy[side] = 0;
}

static void shake(int amp16, int vertical)
{
    if (amp16 > feel.shake) feel.shake = amp16;
    feel.shake_v = vertical;
}

/*
 * The moment a blow lands. strength: 0 light .. 2 heavy; the flags of the
 * hit (weak spot, perfect strike, shrugged off, KO) push it up or down.
 */
static void anim_impact_at(int side_hit, int strength, int x, int y)
{
    int f = anim.flags;
    anim.impacted = 1;
    battle.impacted = side_hit + 1;
    if (f & HITF_NODMG) {
        feel.flash[side_hit] = 3;
        squash(side_hit, 240, 272);
        return;
    }
    int s = strength;
    if (f & HITF_WEAK) s++;
    if (f & HITF_CRIT) s += 2;
    if (f & HITF_RESIST) s--;
    if ((f & HITF_KO) && (f & HITF_LAST)) s++;
    s = clampi(s, 0, 4);
    static const u8 STOP[5] = { 2, 3, 4, 6, 9 };
    static const u8 SHK[5] = { 16, 32, 48, 72, 104 };
    static const u8 SQ[5] = { 18, 28, 40, 54, 66 };
    static const u8 KB[5] = { 32, 56, 80, 104, 128 };
    feel.hitstop = STOP[s];
    feel.flash[side_hit] = 5 + s;
    shake(SHK[s], strength >= 2 && !(f & HITF_RESIST));
    squash(side_hit, 256 + SQ[s], 256 - SQ[s]);
    feel.kb[side_hit] = ((side_hit & 1) ? 1 : -1) * KB[s];
    if (f & (HITF_CRIT | HITF_WEAK)) {
        feel.bright = f & HITF_CRIT ? 5 : 3;
        part_add(PK_BIG_GROW, x, y, 0, 0, FXB_RING, OBANK_FX_HIT, 12, 0);
        part_add(PK_BIG_GROW, x, y, 0, 0, FXB_FLARE, OBANK_FX_HIT, 10, 0);
        p3_add(pair_w3_side_x(side_hit), 0, pair_w3_side_z(side_hit), 0, 0, 0, FXB_WAVE, OBANK_FX_HIT, 14, 0, 0,
               P3_FLAT | P3_BIG);
    } else if (s >= 2) {
        part_add(PK_BIG_GROW, x, y, 0, 0, FXB_FLARE, OBANK_FX_HIT, 8, 0);
    }
    if (s >= 3 && feel.zoom < s * 5) feel.zoom = s * 5;   /* the camera flinches in */
    if (s >= 3) feel.mosaic = s >= 4 ? 3 : 2;
    if (s >= 2 || (f & (HITF_CRIT | HITF_WEAK))) {
        int gx = pair_w3_side_x(side_hit), gz = pair_w3_side_z(side_hit);
        for (int k = -1; k <= 1; k += 2)
            p3_add(gx + k * 14, 2, gz - 4, k * 18, 12, -4, FX_DUST, OBANK_FX_C, 14, 1, 0, P3_SHRINK);
    }
    spark_burst(x, y, 4 + s * 2, 22 + s * 6, s >= 2 ? FX_STAR : FX_SPARKLE, OBANK_FX_HIT);
    if (f & HITF_CRIT) sfx_play(SFX_PERFECT);
    else if (f & HITF_WEAK) sfx_play(SFX_WEAK_SPOT);
    else if (f & HITF_RESIST) sfx_play(SFX_SHRUGGED);
    else sfx_play(s <= 0 ? SFX_HIT_LIGHT : s >= 3 ? SFX_HIT_STRONG : SFX_HIT);
}

/* Fire an impact exactly once at frame t0 of the current animation. */
static int impact_when(int t0, int strength, int x, int y)
{
    if (anim.t != t0 || anim.last_impact == t0) return 0;
    anim.last_impact = t0;
    anim_impact_at(anim.target, strength, x, y);
    return 1;
}

/* A self-targeted move "lands" on its user: a little squash and glow. */
static int self_pulse_when(int t0)
{
    if (anim.t != t0 || anim.last_impact == t0) return 0;
    anim.last_impact = t0;
    anim.impacted = 1;
    squash(anim.side, 276, 236);
    return 1;
}

/* Base strength of this move's hit: bigger moves hit harder. */
static int move_strength(void)
{
    int p = MOVES[anim.move].power;
    return p >= 100 ? 2 : p >= 60 ? 1 : 0;
}

/* ---------------- starting animations ---------------- */

static void anim_reset_offsets(void)
{
    for (int s = 0; s < BATTLE_ACTORS; s++) {
        anim.mon_dx[s] = anim.mon_dy[s] = 0;
        anim.hide[s] = 0;
        anim.scale_x[s] = anim.scale_y[s] = 256;
    }
    anim.tint_amount = 0;
    anim.bg_amount = 0;
    anim.wobble = 0;
    anim.mosaic = 0;
    anim.afterimage = 0;
    anim.bright = 0;
    a3_cam_x = a3_cam_y = 0;
    a3_cam_zoom = 256;
}

/* The RUNE set lives in anim_rune.c (included right after this file). */
static int anim_rune_duration(int kind);
static void anim_rune_frame(void);

static int anim_duration(int kind, int count, int variant)
{
    if (kind >= AK_RUNE_BOLT) return anim_rune_duration(kind);
    switch (kind) {
    case AK_CONTACT: return 34 + count * 8;
    case AK_SLASH: return 30 + count * 10;
    case AK_PROJECTILE: return 36 + count * 5;
    case AK_STREAM: return 60;
    case AK_BEAM: return 58;
    case AK_RAIN: return variant ? 26 : 32 + count * 7;
    case AK_BOLT: return 50;
    case AK_BURST: return 48;
    case AK_ORBIT: return 62;
    case AK_WAVE: return 60;
    case AK_QUAKE: return 60;
    case AK_BUFF: return 52;
    case AK_DEBUFF: return 54;
    case AK_FANGS: return 32 + count * 14;
    case AK_DRAIN: return 64;
    case AK_DASH: return 34;
    case AK_SLAM: return 52;
    case AK_WHIP: return 26 + count * 12;
    case AK_PSYCHIC: return 44 + count * 8;
    case AK_POWDER: return 64;
    case AK_STRIKE: return variant ? 20 : 24 + count * 14;
    case AK_ROAR: return 64;
    case AK_GEYSER: return 60;
    case AK_SUNSHAFT: return 64;
    case AK_FAULT: return 66;
    case AK_WOBBLE: return 64;
    case AK_HEAL: return 60;
    case AK_CHARGE: return 76;
    case AK_LURE: return 72;
    case AK_STOOP: return 58;
    case AK_HAYMAKER: return 56;
    case AK_SPIRAL: return 56;
    case AK_RIPPLE: return 56;
    case AK_WRAP: return 58;
    case AK_GUARD: return 46;
    case AK_RUSH: return 50;
    case AK_RATTLE: return 46;
    case AK_MIST: return 60;
    case AK_SHROUD: return 58;
    case AK_TOLL: return 30 + count * 16;
    case AK_CHOIR: return 76;
    case AK_CHOMP: return 24 + count * 14;
    case AK_WHIRL: return 64;
    case AK_MAGNET: return 60;
    case AK_GEARS: return 56;
    case AK_ANVIL: return 66;
    case AK_MOONLIT: return 70;
    case AK_MUON: return 58;
    case AK_METEOR: return 64;
    case AK_NOVA: return 80;
    case AK_ARC: return 50;
    case AK_DANCE: return 62;
    case AK_VOLLEY: return 36 + count * 4;
    case AK_LOB: return 66;
    case AK_LANCE: return 30 + count * 6;
    case AK_BUBBLES: return 42 + count * 3 + 12;
    case AK_FIRESTORM: return 72;
    case AK_WHIRLPOOL: return 70;
    case AK_CRESCENT: return 36 + count * 4;
    case AK_SHIELD: return 58;
    case AK_GYRE: return 62;
    case AK_IMPLODE: return 66;
    case AK_SPRAY: return 54;
    case AK_BLIZZARD: return 64;
    case AK_SPIN: return 50;
    case AK_CYCLONE: return 60;
    case AK_PRISM: return 60;
    /* 260-move expansion kinds */
    case AK_CLAW_REND: return 54;
    case AK_SWORD_CLEAVE: return 56;
    case AK_CRYSTAL_SPIRE: return 64;
    case AK_MAGMA_ERUPT: return 70;
    case AK_TSUNAMI: return 68;
    case AK_THUNDERSTORM: return 68;
    case AK_SOLAR_FLARE: return 70;
    case AK_ECLIPSE: return 72;
    case AK_PHANTOM_REAP: return 64;
    case AK_VENOM_DELUGE: return 64;
    case AK_PETAL_STORM: return 66;
    case AK_DRAGON_SURGE: return 68;
    case AK_GRAVITY_CRUSH: return 64;
    case AK_CHAIN_BIND: return 62;
    case AK_SHOCKWAVE_SLAM: return 64;
    case AK_SONIC_NOVA: return 64;
    case AK_AEGIS_DOME: return 54;
    case AK_COUNTER_FLASH: return 54;
    case AK_CLEANSE_BLOOM: return 60;
    case AK_PIVOT_STRIKE: return 50;
    case AK_SWARM_VORTEX: return 64;
    case AK_TENDRIL_LASH: return 62;
    case AK_STAR_BARRAGE: return 66;
    case AK_CATACLYSM: return 84;
    default: return 34;
    }
}

static void anim_begin(int mode, int side)
{
    anim_reset_offsets();
    fxdb_reset();
    anim.active = 1;
    anim.mode = mode;
    anim.side = side;
    anim.target = side ^ 1;
    anim.t = 0;
    anim.last_impact = -1;
    anim.impacted = 0;
    anim.flags = 0;
    anim.variant = 0;
    anim.tint_side = side;
}

/* flags: the HITF_* bits of the hit (low byte = hit index). */
static void anim_start_target(int move, int side, int target, int flags)
{
    const Move *mv = &MOVES[move];
    anim_begin(ANIM_MOVE, side);
    anim.target = target;
    battle.impacted = 0;
    anim.move = move;
    anim.kind = mv->anim;
    anim.fx = mv->fx;
    anim.fx2 = mv->fx2;
    anim.type = mv->type;
    anim.count = mv->count ? mv->count : 1;
    anim.variant = flags & 0xFF;
    anim.flags = flags & ~0xFF;
    anim.tint_side = target;
    anim.tint_color = mv->col1;
    build_fx_palette(OBANK_FX_A, mv->col1, mv->col2);
    build_fx_palette(OBANK_FX_B, mv->col2, mv->col1);
    build_fx_palette(OBANK_FX_HIT, RGB15(31, 30, 18), RGB15(31, 22, 6));
    build_fx_palette(OBANK_FX_C, scale15(mv->col1, 62), scale15(mv->col2, 62));
    obj_palette[OBANK_FX_C * 16 + 1] = RGB15(2, 2, 5);   /* shadows */
    if (flags & HITF_MISS) {
        anim.mode = ANIM_MISS;
        anim.dur = 30;
        sfx_play(SFX_MISS);
        return;
    }
    if (!opt.battle_anims) {
        anim.mode = ANIM_SHORT;
        anim.dur = 18;
        return;
    }
    anim.dur = anim_duration(anim.kind, anim.count, anim.variant);
    /* the flavour sound once per move (not on every hit of a multi-hit) */
    if (anim.variant == 0) sfx_play(TYPE_SFX[mv->type]);
}

/* Preserve the direct 1v1 animation test API. */
MAYBE_UNUSED static void anim_start(int move, int side, int flags)
{
    anim_start_target(move, side, side ^ 1, flags);
}

static void anim_start_stat(int side, int up)
{
    anim_begin(ANIM_STAT, side);
    anim.variant = up;
    anim.dur = opt.battle_anims ? 36 : 14;
    anim.tint_color = up ? RGB15(31, 18, 8) : RGB15(8, 14, 31);
    build_fx_palette(OBANK_FX_A, up ? RGB15(31, 20, 6) : RGB15(10, 16, 31), RGB15(31, 31, 31));
    sfx_play(up ? SFX_STAT_UP : SFX_STAT_DOWN);
}

static const u16 STATUS_COL[STATUS_COUNT] = {
    0, RGB15(31, 10, 2), RGB15(22, 6, 26), RGB15(31, 28, 4), RGB15(20, 22, 31), RGB15(16, 28, 31),
};

/* reminder: 1 = "is fast asleep" etc. (shorter) */
static void anim_start_status(int side, int status, int reminder)
{
    static const u8 FX[STATUS_COUNT] = { 0, FX_FLAME_A, FX_GLOB, FX_SPARK_A, FX_ZZZ, FX_CRYSTAL };
    static const u8 SSFX[STATUS_COUNT] = { SFX_NONE, SFX_SIZZLE, SFX_VENOM, SFX_CRACKLE, SFX_DREAM, SFX_ICE };
    anim_begin(ANIM_STATUS, side);
    anim.active = status != STATUS_NONE;
    anim.fx = FX[status];
    anim.variant = status;
    anim.dur = opt.battle_anims ? (reminder ? 26 : 38) : 14;
    anim.tint_color = STATUS_COL[status];
    build_fx_palette(OBANK_FX_A, STATUS_COL[status], RGB15(31, 31, 31));
    build_fx_palette(OBANK_FX_B, RGB15(31, 31, 31), STATUS_COL[status]);
    build_fx_palette(OBANK_FX_C, scale15(STATUS_COL[status], 62), RGB15(16, 16, 20));
    if (anim.active) sfx_play(reminder ? SSFX[status] : SFX_STATUS);
}

static void anim_start_trait(int side)
{
    anim_begin(ANIM_TRAIT, side);
    anim.dur = opt.battle_anims ? 30 : 12;
    anim.tint_color = RGB15(31, 30, 22);
    build_fx_palette(OBANK_FX_A, RGB15(31, 26, 10), RGB15(31, 31, 31));
    sfx_play(SFX_TRAIT);
}

/* A hit that no animation showed (status damage, recoil, anims off). */
static void anim_start_react(int side, int flags)
{
    anim_begin(ANIM_REACT, side ^ 1);
    anim.target = side;
    anim.flags = flags & ~0xFF;
    anim.dur = 14;
    build_fx_palette(OBANK_FX_HIT, RGB15(31, 30, 18), RGB15(31, 22, 6));
}

/* A legend arrives: it rears up, shockwave rings roll out, the screen
 * shakes hard and the background flashes its type's tint. */
static void anim_start_legend(int side)
{
    int type = SPECIES[side_mon(side)->species].type1;
    anim_begin(ANIM_LEGEND, side);
    anim.type = type;
    anim.dur = opt.battle_anims ? 72 : 24;
    anim.tint_color = TYPE_TINT[type];
    build_fx_palette(OBANK_FX_A, TYPE_TINT[type], RGB15(31, 31, 31));
    build_fx_palette(OBANK_FX_B, RGB15(31, 31, 31), TYPE_TINT[type]);
    sfx_play(SFX_ROAR);
}

/* ---------------- per-kind motion ---------------- */

/* Attacker lunge toward the foe with a wind-up: returns the offset (px)
 * along the attack direction. wind = frames pulling back, go = frames
 * rushing in, hold = frames at the target, back = frames returning. */
static int lunge(int t, int wind, int go, int hold, int back, int reach)
{
    if (t < wind) return -ease_out(t, wind) * 6 / 256;
    t -= wind;
    if (t < go) return -6 + (reach + 6) * ease_in(t, go) / 256;
    t -= go;
    if (t < hold) return reach;
    t -= hold;
    if (t < back) return reach - reach * ease_out(t, back) / 256;
    return 0;
}

/* Screen angle (0..255, 0 = right, 64 = down) of the vector (x, y). */
static int a3_atan2(int y, int x)
{
    if (!x && !y) return 0;
    int ax = absi(x), ay = absi(y);
    int r = ax >= ay ? (ay << 8) / ax : (ax << 8) / ay;        /* 0..256 */
    int a = (r * 32 + ((r * (256 - r) * 11) >> 8)) >> 8;     /* atan in 1/256 turns, one octant */
    if (ay > ax) a = 64 - a;
    if (x < 0) a = 128 - a;
    if (y < 0) a = -a;
    return a & 255;
}

/* A slash / blade streak: a sprite swept from P0 to P1 (battler-relative,
 * world units) over `len` frames, turned along the way, with two fading
 * ghosts behind it. mir mirrors it. */
static void sweep3(int side, int st, int len, const s8 *p, int fx, int mul, int rot0, int turn, int mir)
{
    for (int g = 2; g >= 0; g--) {
        int k = (st - g * 2) * 256 / len;
        if (k < 0 || k > 256) continue;
        k = 256 - (((256 - k) * (256 - k)) >> 8);                /* ease out */
        int lx = p[0] + (((p[3] - p[0]) * k) >> 8), ly = p[1] + (((p[4] - p[1]) * k) >> 8);
        int lz = p[2] + (((p[5] - p[2]) * k) >> 8);
        if (mir) lx = -lx;
        int m = g ? mul - g * 40 : mul;
        fx3t(pair_w3_side_x(side) + lx, pair_w3_side_h(side) + ly, pair_w3_side_z(side) + lz, fx, g ? OBANK_FX_B : OBANK_FX_A,
             mir ? -(m * 5 / 4) : m * 5 / 4, m, mir ? -(rot0 + ((turn * k) >> 8)) : rot0 + ((turn * k) >> 8), -1);
    }
}

static int move_is_self_status(const Move *mv)
{
    return mv->cat == CAT_STATUS &&
           (mv->effect == EF_SELF_STAT || mv->effect == EF_HEAL || mv->effect == EF_GUARD ||
            mv->effect == EF_CLEANSE || mv->effect == EF_TEAM_BUFF || mv->effect == EF_RISK_BOOST);
}

static void anim_move_frame(void)
{
    int t = anim.t, side = anim.side, foe = anim.target;
    int sx = side_cx(side), sy = side_cy(side);
    int dx = side_cx(foe), dy = side_cy(foe);
    int dir = (side & 1) ? -1 : 1;
    int n = anim.count;
    int fx = anim.fx, fx2 = anim.fx2;
    int st = move_strength();
    int big = MOVES[anim.move].power >= 90;
    int tint_amt = TYPE_TINT_AMT[anim.type];
    /* the same two battlers in world space (anim3d.c) */
    int ax = pair_w3_side_x(side), az = pair_w3_side_z(side), ah = pair_w3_side_h(side);
    int bx = pair_w3_side_x(foe), bz = pair_w3_side_z(foe), bh = pair_w3_side_h(foe);
    int ux = bx - ax, uz = bz - az;                   /* attacker -> foe on the ground */
    anim.bg_color = TYPE_TINT[anim.type];

    switch (anim.kind) {
    case AK_CONTACT: {
        /* 3-act brawl: crouched dust windup -> afterimage burst lunge -> flare + shockwave impact */
        int reach = 42;
        int l = lunge(t, 8, 7, 4 + n * 6, 12, reach);
        anim_sfx_at(2, SFX_WINDUP);
        anim_sfx_at(8, SFX_LAUNCH);
        anim.mon_dx[side] = dir * l;
        anim.mon_dy[side] = -dir * l / 3;
        anim.afterimage = t >= 8 && t < 17;
        if (t < 8) anim.scale_x[side] = 256 - t * 4, anim.scale_y[side] = 256 + t * 4;
        else if (t < 15) anim.scale_x[side] = 296, anim.scale_y[side] = 222;
        if (t >= 5 && t < 12 && (t & 1))
            p3_add(ax - dir * 10, 2, az - dir * 6, -ux / 6 + fx_rand(16) - 8, 7 + fx_rand(6), -uz / 6, FX_DUST,
                   OBANK_FX_B, 13, 1, 0, P3_SHRINK);
        if (t >= 9 && t < 15)
            fx_spr_aff(sx + dir * (l - 12), sy - dir * l / 3, FX_SPEEDLINE, OBANK_FX_B, 256, a3_atan2(dy - sy, dx - sx));
        if (anim.move == M_LIVE_WIRE && t >= 8 && t < 15 && (t & 1))
            fx_spr(sx + dir * (l - 8), sy - dir * l / 3, FX_SPARK_B, OBANK_FX_B);
        if (anim.move == M_LAST_EMBER) {
            Monster *m = side_mon(side);
            int hot = m->max_hp ? 256 + 256 * (m->max_hp - m->hp) / m->max_hp : 256;
            if (t < 16) fx_spr_aff(sx + dir * l, sy - 18 - dir * l / 3, fx_frame(fx, fx2, t), OBANK_FX_A, hot, 0);
        }
        for (int i = 0; i < n; i++) {
            int ht = 15 + i * 6;
            int jx = (i & 1) ? 8 : -6, jy = (i & 1) ? -6 : 4;
            if (impact_when(ht, i == n - 1 ? st : 0, dx + jx, dy + jy)) {
                if (i == n - 1 && st >= 1) feel.zoom = 10;
                burst3(foe, jx, bh, -8, 4, 24, 14, fx2, OBANK_FX_B, 14, 3, P3_SHRINK);
            }
            if (t >= ht && t < ht + 9) {
                int it = t - ht;
                fx_spr_aff(dx + jx, dy + jy, fx_is_hit(fx) ? fx : fx_frame(fx, fx2, t),
                           fx_is_hit(fx) ? OBANK_FX_HIT : OBANK_FX_A, 336 - it * 14, it * 12);
                if (it < 7) big_draw(dx + jx, dy + jy, FXB_FLARE, OBANK_FX_HIT, 140 + it * 24, 140 + it * 24, it * 8, 0, ATTR0_BLEND);
                ring3(bx, 0, bz, 6 + it * 3, FXB_WAVE, OBANK_FX_B, it * 8, 1);
            }
        }
        if (fx2 == FX_STAR && t >= 20) {
            orbit3(foe, bh + 24, 18, 0, t * 9, 3, FX_STAR, FX_STAR, 200, 0);
        } else if (fx2 != fx && t >= 17 && t < 26) {
            fx_spr(dx - 8, dy - 8, fx_frame(fx2, fx, t), fx_is_hit(fx2) ? OBANK_FX_HIT : OBANK_FX_B);
        }
        break;
    }
    case AK_SLASH: {
        /* 3-act blade work: lean-in glint -> huge 32x32 claw/sword sweep -> hanging after-cut & sparks */
        static const s8 PATH[6] = { 24, 28, -18, -22, -12, -6 };
        anim_sfx_at(2, SFX_WINDUP);
        anim.mon_dx[side] = dir * lunge(t, 6, 4, 6, 8, 12);
        if (t < 6) anim.scale_x[side] = 256 - t * 3, anim.scale_y[side] = 256 + t * 3;
        if (fx2 == FX_WISP || anim.type == T_DUSK) {
            anim.bg_color = RGB15(2, 1, 6);
            anim.bg_amount = t < 26 + n * 4 ? 10 : 0;
            if (t >= 12 && t < 26 && (t & 2)) fx_spr(dx - 12 + (t - 12) * 2, dy + 10 - (t - 12), FX_WISP, OBANK_FX_B);
        }
        int big_art = (fx == FX_CLAW) ? FXDB_CLAW : FXDB_SWORD;
        int mul = anim.move == M_SCALE_REND ? 336 : 272;
        for (int i = 0; i < n; i++) {
            int s0 = 8 + i * 10, stt = t - s0;
            anim_sfx_at(s0, SFX_SLASH);
            if (stt < 0 || stt >= 18) continue;
            int mir = i & 1;
            if (stt < 10) {
                sweep3(foe, stt, 7, PATH, fx, mul, -16, 24, mir);
                int k = ease_out(stt, 8);
                int sc = 180 + (k * 160 >> 8);
                dyn_big_draw(dx + (mir ? -6 + (k * 12 >> 8) : 6 - (k * 12 >> 8)),
                             dy - 8 + (k * 16 >> 8), big_art, OBANK_FX_A,
                             mir ? -sc : sc, sc, mir ? -16 + stt * 4 : 16 - stt * 4, 0, stt > 6 ? ATTR0_BLEND : 0);
            } else if (stt < 16 && (stt & 1)) {
                fx3t(bx + (mir ? 4 : -4), bh, bz - 12, FX_SLASH, OBANK_FX_HIT, mir ? -330 : 330, 330, 0, -1);
            }
            if (impact_when(s0 + 3, i == n - 1 ? st : 0, dx + (mir ? 6 : -6), dy)) {
                if (i == n - 1) feel.zoom = 12;
                for (int k = 0; k < 3; k++)
                    p3_add(bx, bh, bz - 10, (mir ? -1 : 1) * (24 + k * 14), 18 + k * 10, -8, FX_CRESCENT, OBANK_FX_B,
                           15, 3, 22, P3_SHRINK);
            }
            if (stt >= 3 && stt < 11)
                ring3(bx, 0, bz, 6 + (stt - 3) * 3, FXB_WAVE, OBANK_FX_B, stt * 8, 1);
            if ((fx2 == FX_FEATHER || fx2 == FX_LEAF_A || fx2 == FX_PETAL) && stt == 6)
                for (int k = 0; k < 4; k++)
                    p3_add(bx + (k - 1) * 8, bh + 6, bz - 8, (k - 1) * 14, 10 + k * 4, fx_rand(16) - 8, fx2,
                           OBANK_FX_B, 30, 1, 8, P3_TUMBLE);
        }
        break;
    }
    case AK_PROJECTILE: {
        /* cast flare + ground ring -> 3D perspective arc with wake -> multi-layer burst */
        int travel = fx == FX_SHARD || fx == FX_NEEDLE ? 12 : fx == FX_GLOB ? 22 : 18;
        int gap = fx == FX_PEBBLE ? 3 : 5;
        int windup = 6;
        int arc = fx == FX_GLOB ? 50 : fx == FX_BUBBLE || fx == FX_WIND ? 0 : fx == FX_FIREBALL ? 40 :
                  fx == FX_PEBBLE ? 30 : 14;
        anim_sfx_at(1, SFX_WINDUP);
        if (t < windup) {
            anim.mon_dx[side] = -dir * t / 2;
            anim.scale_y[side] = 256 + t * 5;
            fx_spr_aff(sx + dir * 12, sy - 6, FX_GLOW, OBANK_FX_B, 96 + t * 28, t * 12);
            ring3(ax, 0, az, 8 + t * 2, FXB_RING, OBANK_FX_A, t * 10, 1);
        } else if (t < windup + 6) {
            anim.mon_dx[side] = dir * 5;
        }
        for (int i = 0; i < n; i++) {
            int s0 = windup + i * gap;
            int pt = t - s0;
            anim_sfx_at(s0, i == 0 ? SFX_LAUNCH : SFX_MULTI_TICK);
            if (pt < 0) continue;
            int jx = (i * 7) % 13 - 6, jy = (i * 5) % 11 - 5, jz = (i * 3) % 9 - 4;
            if (fx == FX_PEBBLE) jx *= 2, jy *= 2;
            if (pt < travel) {
                int k = pt * 256 / travel, x, y, z;
                pair_w3_path(side, foe, k, arc, &x, &y, &z);
                x += (jx * k) >> 8;
                y -= (jy * k) >> 8;
                z += ((jz - 8) * k) >> 8;
                if (fx == FX_BUBBLE || fx == FX_WIND) y += a3_sin(pt * 24 + i * 60) >> 5;
                if (fx == FX_SPARKLE || fx == FX_MOTE) x += a3_sin(pt * 14) >> 5, y += a3_cos(pt * 14) >> 5;
                int f = fx_frame(fx, fx2, pt + i);
                if (fx == FX_LEAF_A) f = ((pt >> 2) & 1) ? FX_LEAF_B : FX_LEAF_A;
                int px0, py0, px1, py1, x2, y2, z2;
                w3_proj(x, y, z, &px0, &py0);
                pair_w3_path(side, foe, k + 16, arc, &x2, &y2, &z2);
                w3_proj(x2, y2, z2, &px1, &py1);
                int head = a3_atan2(py1 - py0, px1 - px0);
                if (fx == FX_ORB) {
                    fx3(x, y, z, FX_ORB, OBANK_FX_A, 192 + pt * 10, pt * 8, -1);
                } else if (fx == FX_BURR || fx == FX_PEBBLE || fx == FX_TRINKET || fx == FX_COIN || fx == FX_STAR) {
                    fx3(x, y, z, f, OBANK_FX_A, 272, pt * 24, -1);
                } else if (fx == FX_SHARD || fx == FX_NEEDLE || fx == FX_FIREBALL || fx == FX_CRYSTAL) {
                    fx3t(x, y, z, f, OBANK_FX_A, 272, fx == FX_FIREBALL ? 272 : tumble(pt * 40, 96), head, -1);
                } else {
                    fx3(x, y, z, f, OBANK_FX_A, 272, pt * 10, -1);
                }
                if (arc >= 14) shadow3(x, z, 200, y);
                if (fx == FX_NEEDLE && fx2 == FX_TEAR && (pt & 2)) fx_spr(px0 - dir * 6, py0 + 6, FX_TEAR, OBANK_FX_B);
                if ((pt & 1))
                    p3_add(x, y, z, 0, 4, 0, fx == FX_FIREBALL ? FX_EMBER : fx == FX_MOTE ? FX_SPARKLE : fx2,
                           OBANK_FX_B, 8, 0, 8, P3_SHRINK);
            } else {
                int it = pt - travel;
                int last = i == n - 1;
                if (impact_when(s0 + travel, last ? st : 0, dx + jx, dy + jy)) {
                    if (fx == FX_GLOB)
                        burst3(foe, jx, bh - 6, -10, 6, 26, 18, fx2 == FX_SPLAT ? FX_SPLAT : FX_GLOB, OBANK_FX_B, 22, 3,
                               P3_BOUNCE);
                    else if (fx == FX_FIREBALL)
                        burst3(foe, jx, bh, -8, 6, 20, 12, FX_FLAME_A, OBANK_FX_A, 15, -1, P3_SHRINK);
                    else
                        burst3(foe, jx, bh, -8, 4, 22, 12, fx2, OBANK_FX_B, 14, 2, P3_SHRINK);
                }
                if (fx == FX_GLOB && it < 14) {
                    fx_spr_aff(dx + jx, dy + jy + 4, fx2 == FX_SPLAT ? FX_SPLAT : FX_GLOB, OBANK_FX_A, 256 + it * 20, 0);
                    if (it < 12) fx3_at(foe, jx, 0, -6, FX_SPLASH, OBANK_FX_A, 256 + it * 16, 0);
                } else if (fx == FX_ORB && it < 16) {
                    big_spr(dx, dy, FXB_GLOW, OBANK_FX_A, 256 + it * 16, 256 + it * 16);
                } else if (fx2 == FX_STEAM && it < 16) {
                    fx_spr_aff(dx + jx + ((it & 4) ? 2 : -2), dy + jy - it, FX_STEAM, OBANK_FX_B, 192 + it * 12, 0);
                    if (it < 6) fx_spr(dx + jx, dy + jy, FX_SPLAT, OBANK_FX_A);
                } else if (fx == FX_BUBBLE && it < 8) {
                    fx_spr_aff(dx + jx, dy + jy, FX_RING, OBANK_FX_A, 256 + it * 32, 0);
                } else if (it < 14) {
                    if (it < 8) big_draw(dx + jx, dy + jy, FXB_FLARE, OBANK_FX_HIT, 160 + it * 18, 160 + it * 18, it * 10, 0, ATTR0_BLEND);
                    ring3(bx, 0, bz, 8 + it * 2, FXB_WAVE, OBANK_FX_A, it * 8, 1);
                }
            }
        }
        if (fx == FX_ORB || big) anim.bg_amount = t > 8 ? tint_amt : 0;
        break;
    }
    case AK_STREAM: {
        /* inhale windup -> dense twin-helix billowing plume -> engulfing vortex & rising embers */
        anim_sfx_at(2, SFX_WINDUP);
        anim_sfx_at(10, anim.type == T_BLAZE ? SFX_FIRE : anim.type == T_TIDE ? SFX_SURF_WAVE :
                        anim.type == T_WYRM ? SFX_WYRM : SFX_BEAM);
        if (t < 8) {
            anim.scale_y[side] = 256 + t * 5;
            anim.mon_dx[side] = -dir * t / 2;
            for (int k = 0; k < 3; k++) {
                int a = k * 85 + t * 18, r = 28 - t * 3;
                fx3(ax + (a3_cos(a) * r >> 8), ah + (a3_sin(a) * r >> 8), az, FX_SPARKLE, OBANK_FX_B, 192, 0, side);
            }
        } else {
            anim.mon_dx[side] = dir * 4;
        }
        int ul = 169;
        int px = -uz * 256 / ul, pz = ux * 256 / ul;
        for (int e = 0; e < 36; e += 2) {
            int pt = t - 8 - e;
            if (pt < 0 || pt >= 16) continue;
            int k = pt * 16, x, y, z;
            pair_w3_path(side, foe, k, 0, &x, &y, &z);
            int a = e * 40 + pt * 22, r = 3 + (k * 15 >> 8);
            int c = a3_cos(a), s = a3_sin(a);
            x += (c * r >> 8) * px >> 8;
            z += (c * r >> 8) * pz >> 8;
            y += s * r >> 8;
            int f = fx_frame(fx, fx2, pt + e);
            if (fx2 == FX_PEBBLE && (e & 4)) f = FX_PEBBLE;
            fx3(x, y, z, f, (e & 2) ? OBANK_FX_B : OBANK_FX_A, 192 + pt * 9, fx == FX_DUST ? a : 0, foe);
        }
        if (t >= 24 && t < 54) {
            orbit3(foe, bh - 10 + ((t - 24) >> 1), 24, 44, t * 12, 5, fx_frame(fx, fx2, t), fx2 == FX_PEBBLE ? fx : fx2,
                   240, 0);
            ring3(bx, 0, bz, 14 + ((t - 24) & 7) * 2, FXB_VORTEX, OBANK_FX_B, t * 10, 1);
            if ((t & 3) == 0)
                p3_add(bx + fx_rand(30) - 15, bh, bz + fx_rand(20) - 10, fx_rand(16) - 8, 18, fx_rand(16) - 8,
                       anim.type == T_BLAZE ? FX_EMBER : fx2, OBANK_FX_B, 14, 1, 10, P3_SHRINK);
        }
        impact_when(24, 0, dx, dy);
        if (impact_when(40, st, dx, dy)) a3_sfx_cue(SFX_EXPLODE);
        if (t >= 24 && t < 52) anim.tint_amount = 7;
        anim.bg_amount = t > 10 && t < 54 ? tint_amt : 0;
        if ((anim.type == T_BLAZE || anim.type == T_WYRM) && t > 10 && t < 54) anim.wobble = 2;
        break;
    }
    case AK_BEAM: {
        /* arcane charge circle + camera zoom -> thick pulsing twin-core beam + helix -> blinding flare */
        int len = t < 12 ? 0 : t < 22 ? (t - 12) * 256 / 10 : t < 44 ? 256 : 256 - (t - 44) * 256 / 14;
        int head = a3_atan2(dy - sy, dx - sx);
        anim_sfx_at(1, SFX_CHARGE);
        anim_sfx_at(12, SFX_BEAM);
        anim_sfx_at(22, SFX_LASER);
        if (t < 12) {
            if (anim.move == M_GILDED_GLEAM)
                fx_spr_aff2(sx + dir * 14, sy - 10 - t, FX_COIN, OBANK_FX_B, a3_sin(t * 24 + 64), 256, 0);
            else
                big_draw(sx + dir * 14, sy - 6, FXB_GLOW, OBANK_FX_B, 80 + t * 20, 80 + t * 20, t * 8, 0, ATTR0_BLEND);
            dyn_ring3(ax, 0, az, 12 + t, FXDB_SIGIL, OBANK_FX_A, t * 10, 1);
            anim.scale_y[side] = 256 + t * 3;
            a3_cam_zoom = 256 + t;
        }
        if (anim.move == M_GILDED_GLEAM && t >= 12 && t < 15) anim.bright = 7;
        if (anim.move == M_LODE_BEAM)
            build_fx_palette(OBANK_FX_A, (t & 4) ? MOVES[M_LODE_BEAM].col1 : MOVES[M_LODE_BEAM].col2,
                             (t & 4) ? MOVES[M_LODE_BEAM].col2 : MOVES[M_LODE_BEAM].col1);
        if (len > 0) {
            int segs = 12, pulse = (t & 2) ? 36 : 0;
            for (int i = 0; i <= segs; i++) {
                int k = i * 256 / segs;
                if (k > len) break;
                int x, y, z, px, py;
                pair_w3_path(side, foe, k, 0, &x, &y, &z);
                int s = w3_proj(x, y, z, &px, &py);
                fx_draw(px, py, fx, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 304, ((s - 52) * 5 >> 2) + pulse, head, 0);
            }
            for (int i = 0; i < 5; i++) {
                int k = ((t * 14 + i * 51) & 255);
                if (k > len) continue;
                int x, y, z, a = t * 22 + i * 51;
                pair_w3_path(side, foe, k, 0, &x, &y, &z);
                fx3(x + (a3_cos(a) >> 5), y + (a3_sin(a) >> 5), z - (a3_cos(a) >> 5), FX_SPARKLE, OBANK_FX_HIT, 220,
                    0, -1);
            }
        }
        if (impact_when(22, st, dx, dy)) feel.zoom = 16;
        if (t >= 22 && t < 46) {
            big_draw(dx, dy, FXB_FLARE, OBANK_FX_B, 256 + ((t & 2) ? 48 : 0), 256 + ((t & 2) ? 48 : 0), t * 6, 0, 0);
            ring3(bx, 0, bz, 8 + ((t - 22) % 10) * 3, FXB_WAVE, OBANK_FX_A, t * 6, 1);
            if (fx2 != fx) fx_spr(dx + tri_sin(t * 20) / 6, dy + tri_sin(t * 33) / 6, fx2, OBANK_FX_B);
            if (anim.move == M_WINTER_RAY && (t & 3) == 0)
                p3_add(bx + fx_rand(40) - 20, bh + 20, bz + fx_rand(30) - 15, 0, -6, 0, FX_SNOWFLAKE, OBANK_FX_B, 20,
                       0, 6, P3_TUMBLE);
            anim.tint_amount = 9;
            anim.wobble = 1;
        }
        anim.bg_amount = t >= 12 && t < 48 ? tint_amt + 2 : 0;
        break;
    }
    case AK_RAIN: {
        /* dark sky roll-in -> whistling high-altitude barrage -> craters, shockwaves & bouncing shards */
        int fall = 16;
        int step = anim.variant ? 0 : 7;
        anim_sfx_at(2, SFX_WINDUP);
        for (int i = 0; i < n; i++) {
            int s0 = 4 + i * step;
            int pt = t - s0;
            anim_sfx_at(s0, fx == FX_METEOR ? SFX_FLY_WHOOSH : SFX_LAUNCH);
            if (pt < 0) continue;
            int seed = anim.variant ? anim.variant : i;
            int ox = ((seed * 23) % 41) - 20, oz = ((seed * 13) % 29) - 16;
            int oy = ((i * 11) % 13) - 6;
            int x = bx + ox, z = bz + oz;
            if (pt < fall) {
                int h = 150 - 150 * ease_in(pt, fall) / 256 + bh + oy;
                int xx = x + (fx == FX_METEOR ? (fall - pt) * 5 : 0);
                if (fx == FX_SNOWFLAKE) xx += a3_sin(pt * 16 + i * 50) >> 5;
                int rot = (fx == FX_ROCK || fx == FX_SHARD || fx == FX_METEOR || fx == FX_CRYSTAL)
                              ? pt * 12 * ((i & 1) ? 1 : -1) : 0;
                if (fx == FX_SNOWFLAKE) fx3t(xx, h, z, fx, OBANK_FX_A, tumble(pt * 12 + i * 40, 64), 256, pt * 4, foe);
                else fx3(xx, h, z, fx, OBANK_FX_A, fx == FX_METEOR ? 320 : 272, rot, foe);
                shadow3(xx, z, fx == FX_METEOR ? 320 : 230, h);
                if ((fx == FX_METEOR || fx == FX_SHARD) && (pt & 1))
                    p3_add(xx + 6, h + 6, z, 10, 6, 0, fx == FX_METEOR ? FX_EMBER : FX_SPARKLE, OBANK_FX_B, 9, 0, 0,
                           P3_SHRINK);
            } else if (pt < fall + 12) {
                int it = pt - fall;
                int sxp, syp;
                w3_proj(x, bh + oy, z, &sxp, &syp);
                if (fx == FX_SNOWFLAKE) {
                    if (it & 2) fx_draw(sxp, syp, FX_SPARKLE, OBANK_FX_B, 256, 256, it * 16, 0);
                    impact_when(s0 + fall, 0, sxp, syp);
                } else {
                    if (impact_when(s0 + fall, i == n - 1 ? st : 0, sxp, syp)) {
                        a3_sfx_cue(fx == FX_SHARD || fx == FX_CRYSTAL ? SFX_SHATTER :
                                   fx == FX_METEOR ? SFX_EXPLODE : SFX_BOULDER);
                        if (fx2 == FX_PEBBLE || fx == FX_ROCK)
                            burst3(foe, ox, 4, oz, 5, 24, 24, fx2 == FX_PEBBLE ? FX_PEBBLE : FX_CHUNK, OBANK_FX_A, 22, 4,
                                   P3_BOUNCE);
                        else if (fx == FX_SHARD || fx == FX_CRYSTAL)
                            burst3(foe, ox, 6, oz, 5, 22, 20, FX_CHUNK, OBANK_FX_B, 16, 4, P3_BOUNCE);
                        else if (fx == FX_METEOR)
                            burst3(foe, ox, 4, oz, 6, 28, 28, FX_EMBER, OBANK_FX_B, 18, 3, P3_BOUNCE);
                    }
                    if (it < 8) {
                        fx_draw(sxp, syp, fx2 == FX_PEBBLE ? FX_IMPACT_SMALL : FX_IMPACT, OBANK_FX_HIT,
                                304 - it * 14, 304 - it * 14, it * 8, 0);
                        if (fx == FX_METEOR && it < 5) big_draw(sxp, syp, FXB_FLARE, OBANK_FX_A, 180 + it * 24, 180 + it * 24, it * 8, 0, ATTR0_BLEND);
                    }
                    ring3(x, 0, z, 6 + it * 2, FXB_WAVE, OBANK_FX_B, 0, 1);
                }
            }
        }
        if (fx == FX_SNOWFLAKE) anim.tint_amount = t > 20 ? 7 : 0;
        if (fx == FX_METEOR || fx == FX_SNOWFLAKE || big) anim.bg_amount = t < anim.dur - 6 ? tint_amt : 0;
        break;
    }
    case AK_BOLT: {
        /* storm darken + static halo -> blazing FXDB_PILLAR flash + forked lightning -> electric cage */
        anim.bg_amount = t < 44 ? 10 : 0;
        anim.bg_color = RGB15(3, 3, 12);
        anim_sfx_at(2, SFX_CRACKLE);
        if (t < 12) {
            ring3(bx, 0, bz, 8 + t * 2, FXB_RING, OBANK_FX_B, t * 14, 1);
            fx_spr_aff(dx, dy - 26, FX_HALO, OBANK_FX_A, 128 + t * 16, t * 12);
        }
        int strikes = n > 1 ? 2 : 1;
        for (int k = 0; k < strikes; k++) {
            int t0 = 12 + k * 10;
            anim_sfx_at(t0, k == strikes - 1 ? SFX_THUNDER : SFX_ZAP);
            if (t >= t0 && t < t0 + 10 && ((t >> 1) & 1) == 0) {
                int fork = k ? 10 : -4;
                for (int y = -8; y < dy; y += 16) {
                    int zig = ((y >> 4) & 1) ? 4 : -4;
                    fx_spr(dx + zig + fork * (dy - y) / 64, y, FX_BOLT, OBANK_FX_A);
                }
                if (t < t0 + 4) {
                    for (int y = 0; y < dy; y += 28)
                        dyn_big_draw(dx, y, FXDB_PILLAR, OBANK_FX_B, 176, 256, 0, 0, ATTR0_BLEND);
                }
            }
            if (t >= t0 && t < t0 + 3) anim.bright = 10;
            if (t >= t0 && t < t0 + 12) {
                ring3(bx, 0, bz, 6 + (t - t0) * 3, FXB_WAVE, OBANK_FX_A, (t - t0) * 20, 1);
                if (t - t0 < 6) big_draw(dx, dy, FXB_FLARE, OBANK_FX_HIT, 160 + (t - t0) * 28, 160 + (t - t0) * 28, t * 8, 0, ATTR0_BLEND);
            }
            if (impact_when(t0 + 1, k == strikes - 1 ? st : 0, dx, dy)) {
                feel.zoom = 14;
                burst3(foe, 0, 2, 0, 7, 32, 22, fx2, OBANK_FX_B, 15, 4, P3_BOUNCE | P3_SHRINK);
            }
        }
        if (t >= 14 && t < 44) orbit3(foe, bh - 8 + ((t & 8) ? 4 : 0), 24, 90, t * 20, 4, fx2, FX_SPARK_A, 224, 0);
        if (t >= 14) anim.tint_amount = 9;
        break;
    }
    case AK_BURST: {
        /* implosive tick -> spherical 3D erupting detonation + crown flare + double shockwave */
        anim_sfx_at(1, SFX_WINDUP);
        for (int i = 0; i < n + 4; i++) {
            int s0 = 6 + i * 4;
            int pt = t - s0;
            if (i < n) anim_sfx_at(s0, i == n - 1 ? SFX_EXPLODE : SFX_MULTI_TICK);
            if (pt < 0 || pt >= 14) continue;
            int a = i * 97, e = (i * 53) % 128 - 64, r = 28;
            int ce = a3_cos(e) * r >> 8;
            int x = bx + (a3_cos(a) * ce >> 8), z = bz + (a3_sin(a) * ce >> 8);
            int y = bh + (a3_sin(e) * r >> 8) + (fx == FX_GLOB ? pt : 0);
            int f = fx_frame(fx, fx2, pt + i);
            if (fx == FX_GLOB) f = (pt & 4) ? FX_BUBBLE : FX_GLOB;
            fx3(x, y, z, f, (i & 1) ? OBANK_FX_B : OBANK_FX_A, pt < 4 ? 144 + pt * 48 : 336 - pt * 10, pt * 8, foe);
            if (pt == 1 && i < n) {
                int px, py;
                w3_proj(x, y, z, &px, &py);
                if (impact_when(s0 + 1, i == n - 1 ? st : 0, px, py) && i == n - 1)
                    burst3(foe, 0, bh, -6, 6, 26, 16, fx2, OBANK_FX_B, 14, 2, P3_SHRINK);
            }
        }
        if (t >= 8 && t < 28) {
            ring3(bx, 0, bz, (t - 8) * 3, FXB_WAVE, OBANK_FX_A, t * 6, 1);
            if (t >= 10 && t < 22)
                big_draw(dx, dy, FXB_FLARE, OBANK_FX_B, 128 + (t - 10) * 24, 128 + (t - 10) * 24, t * 7, 0, ATTR0_BLEND);
        }
        anim.bg_amount = (big || fx2 == FX_RIVET) && t > 6 && t < 40 ? tint_amt : 0;
        if (t >= 8 && t < 40) anim.tint_amount = 7;
        if (fx2 == FX_RIVET && t >= 6 && t < 10) anim.bright = 8;
        break;
    }
    case AK_ORBIT: {
        /* launch -> twin counter-rotating inclined 3D orbits accelerating -> constricting flash */
        int r = t < 40 ? 28 : 28 - (t - 40) * 28 / 14;
        if (r < 0) r = 0;
        anim_sfx_at(1, SFX_LAUNCH);
        anim_sfx_at(16, SFX_VORTEX);
        if (t < 14) {
            for (int i = 0; i < n; i++) {
                int k = ease_out(t, 14), x, y, z;
                pair_w3_path(side, foe, k, 40 + i * 12, &x, &y, &z);
                fx3(x + (i - n / 2) * 6, y, z, fx_frame(fx, fx2, t + i * 3), (i & 1) ? OBANK_FX_B : OBANK_FX_A, 256, 0,
                    -1);
            }
        } else if (t < 54) {
            int spd = t * (8 + (t - 14) / 8);
            orbit3(foe, bh + (a3_sin(t * 6) >> 5), r, 72, spd, n, fx_frame(fx, fx2, t), fx_frame(fx, fx2, t + 3),
                   256, 1);
            orbit3(foe, bh, r * 3 / 4, -72, -spd + 32, n > 2 ? n - 1 : 2, fx2, fx, 200, 1);
            ring3(bx, 0, bz, 8 + r / 2, FXB_RING, OBANK_FX_B, spd / 2, 1);
        }
        if (fx2 == FX_EYES && t > 20 && t < 50) fx_spr(dx, dy - 6, FX_EYES, OBANK_FX_B);
        if (fx2 == FX_ZZZ && t > 44) fx_spr(dx + 14 + (t - 44) / 2, dy - 18 - (t - 44) / 2, FX_ZZZ, OBANK_FX_B);
        if (impact_when(52, st, dx, dy)) {
            a3_sfx_cue(SFX_EXPLODE);
            feel.zoom = 12;
            burst3(foe, 0, bh, -6, 6, 26, 14, fx, OBANK_FX_A, 14, 1, P3_SHRINK);
        }
        if (t >= 52 && t < 62) {
            big_draw(dx, dy, FXB_FLARE, OBANK_FX_A, 144 + (t - 52) * 28, 144 + (t - 52) * 28, t * 6, 0, 0);
            ring3(bx, 0, bz, (t - 52) * 3, FXB_WAVE, OBANK_FX_B, 0, 1);
        }
        if (t >= 44) anim.tint_amount = (t & 4) ? 10 : 4;
        if (anim.type == T_DUSK || big) anim.bg_amount = t < 58 ? tint_amt : 0;
        if (fx == FX_SPARK_B) anim.mon_dx[foe] = t > 20 ? ((t & 2) ? 1 : -1) : 0;
        break;
    }
    case AK_WAVE: {
        /* H-blank swell -> towering 32x32 FXDB_CREST tidal wall + churning spray -> drenching crash */
        anim_sfx_at(4, anim.type == T_TIDE ? SFX_SURF_WAVE : SFX_WIND);
        int ul = 169;
        int px = -uz * 256 / ul, pz = ux * 256 / ul;
        for (int row = 0; row < 2; row++) {
            int k = t * 7 - 60 - row * 22;
            if (k < -80 || k > 330) continue;
            int crest = 18 + (k > 0 && k < 256 ? a3_sin(k / 2) >> 4 : 0);
            if (row == 0 && (fx == FX_WAVE || anim.type == T_TIDE)) {
                int wx = ax + ((ux * k) >> 8), wz = az + ((uz * k) >> 8);
                dyn_big3t(wx, crest + 10, wz, FXDB_CREST, OBANK_FX_A, dir * 320, 320, 0, foe, 0);
                dyn_big3t(wx + ((px * 24) >> 8), crest + 6, wz + ((pz * 24) >> 8), FXDB_CREST, OBANK_FX_B, dir * 260,
                          260, 0, foe, ATTR0_BLEND);
            }
            for (int i = 0; i < n; i++) {
                int lat = (i - (n - 1) / 2) * 16;
                int x = ax + ((ux * k) >> 8) + ((px * lat) >> 8);
                int z = az + ((uz * k) >> 8) + ((pz * lat) >> 8);
                int y = crest + (a3_sin(t * 12 + i * 40) >> 6) - row * 8;
                int f = (fx == FX_WAVE || !(i & 1)) ? fx : fx2;
                fx3t(x, y, z, f, row ? OBANK_FX_B : OBANK_FX_A, dir * 300, 300, (k > 200 && k < 280) ? dir * 12 : 0, foe);
                if (row == 0 && (i & 1) == 0) fx3(x, 2, z - 4, FX_SPLASH, OBANK_FX_B, 240, 0, foe);
            }
        }
        if (impact_when(26, st, dx, dy)) {
            a3_sfx_cue(anim.type == T_TIDE ? SFX_SPLASH : SFX_EXPLODE);
            feel.zoom = 14;
            burst3(foe, 0, bh, -8, 8, 32, 28, fx2, OBANK_FX_B, 24, 3, P3_BOUNCE);
        }
        if (t > 12 && t < 48) anim.wobble = 2;
        if (t > 20 && t < 52) {
            anim.tint_amount = 6;
            if (t < 38) ring3(bx, 0, bz, 8 + (t - 20) * 2, FXB_WAVE, OBANK_FX_B, 0, 1);
            if (anim.move == M_UNDERTOW) anim.mon_dy[foe] = ease_out(t - 20, 12) * 8 / 256 - (t > 40 ? (t - 40) * 8 / 12 : 0);
        }
        anim.bg_amount = t > 10 && t < 54 ? tint_amt : 0;
        break;
    }
    case AK_QUAKE: {
        /* seismic rumble -> erupting 32x32 spires & boulders + cracks + twin shockwaves + camera heave */
        anim_sfx_at(2, SFX_QUAKE_RUMBLE);
        anim_sfx_at(20, SFX_ERUPT);
        anim_sfx_at(34, SFX_BOULDER);
        shake(t < 46 ? 56 : 0, 1);
        if (t < 44) a3_cam_sway(0, (t & 2) ? 3 : -3);
        if (t >= 6 && t < 52) {
            for (int k = -1; k <= 1; k++) {
                int et = t - 10 - absi(k) * 4;
                if (et < 0 || et >= 34) continue;
                int h = et < 8 ? ease_out(et, 8) : et < 22 ? 256 : 256 - (et - 22) * 20;
                if (h > 16)
                    dyn_big3t(bx + k * 24, (h * 18) >> 8, bz + (k == 0 ? 12 : -10), FXDB_SPIKE,
                              k == 0 ? OBANK_FX_A : OBANK_FX_B, 240, (h * 280) >> 8, 0, foe, 0);
            }
            fx_spr_aff2(dx, side_gy(foe) - 4, FX_CRACK, OBANK_FX_A, 420, 200, 0);
        }
        for (int i = 0; i < n; i++) {
            int pt = (t + i * 9) % 30;
            fx3_at(foe, -30 + i * 60 / (n > 1 ? n - 1 : 1), pt, (i & 1) ? 12 : -12, (i & 1) ? fx2 : fx, OBANK_FX_A, 256,
                   pt * 8);
        }
        ring3(bx, 0, bz, (t * 3) % 40, FXB_WAVE, OBANK_FX_A, 0, 1);
        if (impact_when(20, st, dx, dy)) {
            feel.zoom = 16;
            burst3(foe, 0, 6, 0, 7, 28, 30, FX_CHUNK, OBANK_FX_B, 26, 4, P3_BOUNCE | P3_SHADOW);
        }
        anim.mon_dy[foe] = (t >= 18 && t < 36) ? -soft_sin((t - 18) * 128 / 18) / 4 : 0;
        anim.bg_amount = t < 50 ? tint_amt : 0;
        break;
    }
    case AK_BUFF: {
        /* spinning 32x32 sigil on ground -> double rising energy helix -> radiant power flash */
        anim_sfx_at(2, SFX_BUFF_SURGE);
        anim_sfx_at(30, SFX_SPARKLE);
        int k = t < 10 ? t * 26 : t > 44 ? (52 - t) * 32 : 256;
        if (k > 0) dyn_ring3(ax, 0, az, (k * 28) >> 8, FXDB_SIGIL, OBANK_FX_A, t * 5, 1);
        for (int i = 0; i < n + 2; i++) {
            int pt = (t + i * 9) % 24;
            if (pt < 18) {
                int a = i * 256 / (n + 2) + pt * 12;
                fx3(ax + (a3_cos(a) * 26 >> 8), pt * 3 + 2, az + (a3_sin(a) * 26 >> 8), (i & 1) ? fx2 : fx,
                    (i & 1) ? OBANK_FX_B : OBANK_FX_A, 256 - pt * 4, 0, side);
            }
        }
        if (t >= 26 && t < 44) {
            big_draw(sx, sy - 6, FXB_FLARE, OBANK_FX_B, 140 + (t - 26) * 14, 140 + (t - 26) * 14, t * 5, 0, ATTR0_BLEND);
            ring3(ax, 0, az, 12 + (t - 26) * 2, FXB_WAVE, OBANK_FX_B, 0, 1);
        }
        anim.tint_side = side;
        anim.tint_amount = 6 + tri_sin(t * 8) / 12;
        if (fx2 != fx && t > 28 && (t & 2)) fx_spr(sx, sy - 22, fx2, OBANK_FX_B);
        self_pulse_when(30);
        break;
    }
    case AK_DEBUFF: {
        /* ominous hex darken -> pressure rings / eyes / swirling particles -> squash & shudder */
        anim_sfx_at(4, SFX_DEBUFF_HEX);
        if (fx == FX_EYES) {
            anim.bg_amount = t < 48 ? 11 : 0;
            anim.bg_color = RGB15(2, 1, 6);
            anim_sfx_at(20, SFX_GRAVITY);
            if (t < 20) {
                fx_spr_aff(sx + dir * 6, sy - 8, FX_EYES, OBANK_FX_A, 256 + (t > 10 ? (t - 10) * 14 : 0), 0);
            } else {
                fx_spr_aff(dx, dy - 4, FX_EYES, (t & 4) ? OBANK_FX_A : OBANK_FX_B, 340, 0);
                dyn_ring3(bx, 0, bz, 22, FXDB_SIGIL, OBANK_FX_B, -t * 6, 1);
                anim.mon_dx[foe] = (t & 2) ? 1 : -1;
                anim.scale_y[foe] = 236;
                if (t < 34) ring3(bx, 0, bz, (t - 20) * 2, FXB_WAVE, OBANK_FX_B, 0, 1);
            }
            impact_when(24, 0, dx, dy);
            break;
        }
        if (anim.move == M_POUT) anim.mon_dx[side] = t < 16 ? ((t & 2) ? 2 : -2) : 0;
        for (int i = 0; i < n; i++) {
            int pt = t - 6 - i * 6;
            if (pt < 0) continue;
            if (pt < 24) {
                int x, y, z;
                pair_w3_path(side, foe, pt * 256 / 24, 30 + i * 10, &x, &y, &z);
                x += a3_sin(pt * 20 + i * 70) >> 5;
                fx3(x, y, z, fx, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 256, 0, -1);
            } else if (pt < 38) {
                int a = pt * 14 + i * 256 / n;
                fx3(bx + (a3_cos(a) * 20 >> 8), bh + 18 - (pt - 24), bz + (a3_sin(a) * 20 >> 8),
                    (fx2 != fx && (pt & 4)) ? fx2 : fx, OBANK_FX_A, 240, 0, foe);
            }
        }
        if (t >= 28 && t < 48) {
            ring3(bx, 48 - (t - 28) * 2, bz, 22, FXB_RING, OBANK_FX_B, -t * 8, 0);
            anim.scale_y[foe] = 240;
            anim.tint_amount = 7;
        }
        if (fx2 == FX_TEAR && t < 20)
            for (int k = 0; k < 2; k++) fx_spr(sx + (k ? 8 : -8), sy - 10 + (t + k * 7) % 14, FX_TEAR, OBANK_FX_B);
        impact_when(34, 0, dx, dy);
        break;
    }
    case AK_FANGS: {
        /* colossal 32x32 FXDB_JAW looming in from camera side -> fierce crunch snap + shockwave */
        int rot = anim.move == M_PINCER ? 64 : 0;
        if (anim.move == M_SNAP) {
            anim.bg_amount = t < 20 ? 10 : 0;
            anim.bg_color = RGB15(2, 1, 6);
        }
        for (int i = 0; i < n; i++) {
            int s0 = 4 + i * 14;
            int ft = t - s0;
            anim_sfx_at(s0, SFX_WINDUP);
            anim_sfx_at(s0 + 9, SFX_BITE);
            if (ft < 0 || ft >= 26) continue;
            int gap = ft < 10 ? 24 - ft * 2 : ft < 16 ? 0 : (ft - 16);
            if (ft < 6) gap = 24 + ft;
            int sc = ft < 10 ? 340 - ft * 8 : 264;
            int tilt = ft < 10 ? (10 - ft) * 2 : 0;
            if (rot) {
                dyn_big_draw(dx - 6 - gap, dy, FXDB_JAW, OBANK_FX_A, sc, sc, 192 + tilt, 0, 0);
                dyn_big_draw(dx + 8 + gap, dy, FXDB_JAW, OBANK_FX_A, sc, sc, 64 - tilt, 0, 0);
            } else {
                dyn_big_draw(dx, dy - 8 - gap, FXDB_JAW, OBANK_FX_A, sc, sc, -tilt, 0, 0);
                dyn_big_draw(dx, dy + 10 + gap, FXDB_JAW, OBANK_FX_A, sc, -sc, tilt, 0, 0);
            }
            if (impact_when(s0 + 10, i == n - 1 ? st : 0, dx, dy)) {
                feel.zoom = 12;
                burst3(foe, 0, bh, -10, 6, 26, 16, fx2 == FX_FLAME_A ? FX_EMBER : FX_IMPACT_SMALL, OBANK_FX_HIT, 12, 2,
                       P3_SHRINK);
            }
            if (ft >= 10 && ft < 22) {
                int it = ft - 10;
                ring3(bx, 0, bz, 8 + it * 2, FXB_WAVE, OBANK_FX_B, 0, 1);
                if (it < 6) big_draw(dx, dy, FXB_FLARE, OBANK_FX_HIT, 180 + it * 20, 180 + it * 20, it * 8, 0, ATTR0_BLEND);
                if (fx2 == FX_FLAME_A) {
                    fx_spr(dx - 10, dy - it, (it >> 2) & 1 ? FX_FLAME_B : FX_FLAME_A, OBANK_FX_B);
                    fx_spr(dx + 10, dy - it, (it >> 2) & 1 ? FX_FLAME_A : FX_FLAME_B, OBANK_FX_B);
                } else if (anim.move == M_GNASH) {
                    anim.mon_dx[foe] = (it & 1) ? 2 : -2;
                }
            }
        }
        break;
    }
    case AK_DRAIN: {
        /* siphon sigil under foe -> luminous double-helix ribbon -> healing bloom on user */
        anim_sfx_at(12, SFX_DRAIN);
        anim_sfx_at(44, SFX_HEAL_CHIME);
        if (t < 38) dyn_ring3(bx, 0, bz, 10 + (t < 12 ? t : 12), FXDB_SIGIL, OBANK_FX_A, -t * 6, 1);
        for (int i = 0; i < n + 2; i++) {
            int pt = t - 12 - i * 4;
            if (pt < 0 || pt >= 26) continue;
            int k = ease_in(pt, 26), x, y, z;
            pair_w3_path(foe, side, k, 32, &x, &y, &z);
            int a = pt * 18 + (i & 1) * 128, r = a3_sin(k / 2) >> 4;
            x += a3_cos(a) * r >> 8;
            z += a3_cos(a) * r >> 9;
            y += a3_sin(a) * r >> 8;
            fx3(x, y, z, fx, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 320 - pt * 5, 0, side);
            if ((pt & 3) == 0) p3_add(x, y, z, 0, 4, 0, FX_SPARKLE, OBANK_FX_B, 8, 0, 0, P3_SHRINK);
        }
        impact_when(10, 0, dx, dy);
        if (t < 20) anim.tint_amount = 9;
        if (t >= 40) {
            anim.tint_side = side;
            anim.tint_amount = 8;
            ring3(ax, 0, az, 12 + (t - 40) / 2, FXB_RING, OBANK_FX_B, t * 6, 1);
            orbit3(side, ah + ((t - 40) >> 1), 24, 40, t * 12, 5, fx2, FX_SPARKLE, 224, 0);
        }
        if (fx2 == FX_SKULL && t < 20 && (t & 2)) fx_spr(dx, dy - 20, FX_SKULL, OBANK_FX_B);
        break;
    }
    case AK_DASH: {
        /* coiled crouch -> lightning-fast blitz with afterimages & speedlines -> shockwave flare */
        anim_sfx_at(1, SFX_WINDUP);
        anim_sfx_at(4, SFX_TELEPORT_ZIP);
        int l = t < 4 ? -t * 2 : t < 10 ? -8 + (52 + 8) * ease_in(t - 4, 6) / 256 : t < 16 ? 52 :
                t < 26 ? 52 - 52 * ease_out(t - 16, 10) / 256 : 0;
        anim.mon_dx[side] = dir * l;
        anim.mon_dy[side] = -dir * l / 3;
        if (t < 4) anim.scale_x[side] = 256 + t * 6, anim.scale_y[side] = 256 - t * 6;
        else if (t < 11) anim.scale_x[side] = 300, anim.scale_y[side] = 216;
        anim.afterimage = t >= 4 && t < 18;
        if (t >= 4 && t < 16) {
            int head = a3_atan2(dy - sy, dx - sx);
            for (int k = 1; k <= 3; k++)
                fx_spr_aff2(sx + dir * (l - k * 12), sy - dir * (l - k * 12) / 3 + (k - 2) * 4, fx2, OBANK_FX_B, 256,
                            256, fx2 == FX_SPEEDLINE ? head : 0);
            if (t & 1)
                p3_add(ax + ((ux * l) >> 7), 2, az + ((uz * l) >> 7), -ux / 5, 8 + fx_rand(8), -uz / 5, FX_DUST,
                       OBANK_FX_B, 10, 1, 0, P3_SHRINK);
        }
        impact_when(10, st, dx - dir * 6, dy);
        if (t >= 10 && t < 20) {
            ring3(bx, 0, bz, 6 + (t - 10) * 3, FXB_WAVE, OBANK_FX_HIT, 0, 1);
            if (t < 16) big_draw(dx - dir * 6, dy, FXB_FLARE, OBANK_FX_HIT, 160 + (t - 10) * 20, 160 + (t - 10) * 20, t * 8, 0, ATTR0_BLEND);
        }
        if (!fx_is_hit(fx) && t >= 10 && t < 16) fx_spr_aff(dx - dir * 8, dy, fx, OBANK_FX_A, 320 - (t - 10) * 10, 0);
        if (fx2 == FX_FLAKE && t >= 10 && t < 20)
            fx_spr_aff(dx - dir * 6, dy, FX_RING, OBANK_FX_B, 160 + (t - 10) * 24, 0);
        break;
    }
    case AK_SLAM: {
        /* deep squat -> sky-high leap with speedlines & ground shadow -> earth-shaking crash */
        anim_sfx_at(1, SFX_WINDUP);
        anim_sfx_at(8, SFX_FLY_WHOOSH);
        int jt = t - 8;
        int wk = 0, hgt = 0;
        if (t < 8) {
            anim.scale_x[side] = 256 + t * 6;
            anim.scale_y[side] = 256 - t * 6;
        } else if (jt < 18) {
            int k = jt * 256 / 18;
            anim.mon_dx[side] = (dx - sx) * k / 256;
            anim.mon_dy[side] = (dy - sy) * k / 256 - soft_sin(jt * 128 / 18) * 56 / 64;
            anim.scale_x[side] = 228;
            anim.scale_y[side] = 290;
            anim.afterimage = jt > 10;
            wk = k;
            hgt = a3_sin(jt * 128 / 18) * 76 >> 8;
            if (jt > 11) fx_spr_aff(dx, dy - 36 + (jt - 11) * 5, FX_SPEEDLINE, OBANK_FX_B, 256, 64);
        } else if (jt < 26) {
            anim.mon_dx[side] = dx - sx;
            anim.mon_dy[side] = dy - sy;
            anim.scale_x[side] = 308 - (jt - 18) * 6;
            anim.scale_y[side] = 204 + (jt - 18) * 6;
            wk = 256;
        } else {
            int k = 256 - ease_out(jt - 26, 18);
            anim.mon_dx[side] = (dx - sx) * k / 256;
            anim.mon_dy[side] = (dy - sy) * k / 256 - soft_sin((jt - 26) * 128 / 18) * 14 / 64;
            wk = k;
        }
        if (t >= 8 && jt < 18) shadow3(ax + ((ux * wk) >> 8), az + ((uz * wk) >> 8), 580, hgt);
        if (impact_when(26, st, dx, dy)) {
            a3_sfx_cue(SFX_EXPLODE);
            for (int k = 0; k < 12; k++)
                p3_add(bx, 3, bz, a3_cos(k * 21) * 3 >> 4, 6 + (k & 1) * 10, a3_sin(k * 21) * 3 >> 4,
                       fx2 == FX_CRACK ? fx : fx2, OBANK_FX_B, 20, 2, 6, P3_BOUNCE | P3_SHRINK);
            feel.zoom = 18;
        }
        if (jt >= 18 && jt < 34) {
            ring3(bx, 0, bz, 6 + (jt - 18) * 3, FXB_WAVE, OBANK_FX_A, 0, 1);
            if (jt < 26) ring3(bx, 0, bz, 4 + (jt - 18) * 2, FXB_RING, OBANK_FX_HIT, 0, 1);
            fx_spr_aff2(dx, side_gy(foe) - 4, FX_CRACK, OBANK_FX_A, 380, 180, 0);
        }
        if (fx2 == FX_CRACK && jt >= 18 && jt < 40)
            for (int k = 0; k < 2; k++) fx_spr_flip(dx + (k ? 8 : -8), dy - 4 + k * 8, FX_CRACK, OBANK_FX_A, k ? ATTR1_HFLIP : 0);
        break;
    }
    case AK_WHIP:
        /* coiling lash -> blazing whip-crack tip + shockwave + scattering thorns/leaves */
        for (int i = 0; i < n; i++) {
            int s0 = 4 + i * 12;
            int wt = t - s0;
            anim_sfx_at(s0, SFX_WINDUP);
            anim_sfx_at(s0 + 8, SFX_SLASH);
            if (wt < 0 || wt >= 22) continue;
            int reach = wt < 10 ? wt : wt < 14 ? 10 : 22 - wt;
            int ppx = sx, ppy = sy;
            for (int s = 1; s <= reach; s++) {
                int x, y, z, px, py;
                pair_w3_path(side, foe, s * 256 / 10, 20, &x, &y, &z);
                y += (a3_sin(s * 30 + i * 128 + wt * 16) * (10 - s)) >> 8;
                x += (a3_cos(s * 30 + wt * 16) * 6) >> 8;
                int sc = w3_proj(x, y, z, &px, &py);
                fx_draw(px, py, fx, OBANK_FX_A, w3_spr_scale(sc), w3_spr_scale(sc), a3_atan2(py - ppy, px - ppx),
                        0);
                ppx = px, ppy = py;
            }
            if (impact_when(s0 + 9, i == n - 1 ? st : 0, dx, dy))
                burst3(foe, 0, bh, -8, 5, 22, 16, fx2, OBANK_FX_B, 20, 2, P3_TUMBLE);
            if (wt >= 9 && wt < 15) {
                big_draw(dx, dy, FXB_FLARE, OBANK_FX_HIT, 200 - (wt - 9) * 24, 200 - (wt - 9) * 24, wt * 10, 0, 0);
                ring3(bx, 0, bz, 6 + (wt - 9) * 3, FXB_WAVE, OBANK_FX_B, 0, 1);
            }
        }
        break;
    case AK_PSYCHIC: {
        /* reality warp: spinning sigil halo + tilted gyroscope rings + H-blank shimmer + camera sway */
        anim_sfx_at(2, SFX_DREAM);
        anim_sfx_at(18, SFX_GRAVITY);
        if (anim.move == M_DAYDREAM) build_fx_palette(OBANK_FX_A, hue15(t * 6), hue15(t * 6 + 64));
        if (t >= 4 && t < anim.dur - 6)
            dyn_big3(bx, bh, bz + 12, FXDB_SIGIL, OBANK_FX_B, 280, t * 4, foe);
        for (int i = 0; i < n + 2; i++) {
            int pt = t - 6 - i * 8;
            if (pt < 0 || pt >= 28) continue;
            int k = 64 + pt * 8;
            int sq = a3_cos(t * 6 + i * 85);
            big_draw(dx, dy, FXB_RING, (i & 1) ? OBANK_FX_B : OBANK_FX_A, k, (k * atleast(absi(sq), 24)) >> 8,
                     i * 40 + t * 3, 1, 0);
        }
        anim.wobble = t > 8 && t < anim.dur - 8 ? 3 : 0;
        anim.mon_dx[foe] = soft_sin(t * 14) / 14;
        anim.mon_dy[foe] = t > 10 && t < 32 ? -soft_sin((t - 10) * 128 / 22) / 6 : 0;
        a3_cam_x = soft_sin(t * 6) / 20;
        anim.tint_amount = 8 + tri_sin(t * 10) / 16;
        if (impact_when(22, st, dx, dy)) {
            a3_sfx_cue(SFX_EXPLODE);
            burst3(foe, 0, bh, -8, 6, 24, 14, fx2, OBANK_FX_B, 14, 0, P3_SHRINK);
        }
        anim.bg_amount = t < anim.dur - 6 ? tint_amt : 0;
        break;
    }
    case AK_POWDER: {
        /* billowing 3D spore/snow/stardust cloud drifting front & back -> climax shimmer */
        anim_sfx_at(2, SFX_WIND);
        anim_sfx_at(24, SFX_SPARKLE);
        for (int i = 0; i < n + 2; i++) {
            int pt = t - i * 4;
            if (pt < 0 || pt >= 46) continue;
            int lx = ((i * 17) % 48) - 24 + (a3_sin(pt * 8 + i * 30) >> 5);
            int lz = ((i * 29) % 40) - 20;
            int y = 84 - pt * 2;
            int f = (i % 3) ? fx : fx2 == FX_STEAM ? FX_POWDER : fx;
            fx3t(bx + lx, y, bz + lz, f, (i & 1) ? OBANK_FX_B : OBANK_FX_A, tumble(pt * 10 + i * 40, 80), 256, pt * 3,
                 foe);
        }
        if (fx2 == FX_STEAM && t < 44) {
            fx_flags = ATTR0_BLEND;
            fx_spr_aff(dx, dy - 20 + t / 4, FX_STEAM, OBANK_FX_A, 272 + t * 5, 0);
            fx_flags = 0;
        }
        if (fx == FX_SNOWFLAKE && fx2 == FX_DUST && t > 28) {
            ring3(bx, 0, bz, 12 + (t - 28) / 3, FXB_GLOW, OBANK_FX_B, 0, 1);
            fx_spr_aff2(dx, side_gy(foe) - 6, FX_DUST, OBANK_FX_B, 320 + (t - 28) * 6, 256, 0);
        }
        if (fx2 == FX_ZZZ && t > 36)
            fx_spr(dx + 16 + (t - 36) / 3, dy - 20 - (t - 36) / 2, FX_ZZZ, OBANK_FX_B);
        if (t > 40 && t < 58) ring3(bx, 0, bz, 8 + (t - 40) * 2, FXB_WAVE, OBANK_FX_A, t * 4, 1);
        if (t > 44) anim.tint_amount = (t & 4) ? 10 : 5;
        if (impact_when(46, 0, dx, dy)) a3_sfx_cue(SFX_STATUS);
        break;
    }
    case AK_STRIKE: {
        /* fists zoom from beside camera with speedlines -> radial starburst & shockwave */
        int step = 14;
        for (int i = 0; i < n; i++) {
            int s0 = anim.variant ? 2 : 4 + i * step;
            int stt = t - s0;
            anim_sfx_at(s0, SFX_WINDUP);
            anim_sfx_at(s0 + 4, SFX_LAUNCH);
            if (stt < 0 || stt >= 20) continue;
            int from = ((i + anim.variant) & 1) ? 1 : -1;
            if (stt < 8) {
                int k = ease_in(stt, 8);
                int x0 = bx + from * 44 - (ux >> 2), z0 = bz - 114, y0 = bh + 36;
                int x = x0 + (((bx - x0) * k) >> 8), z = z0 + (((bz - 10 - z0) * k) >> 8);
                int y = y0 + (((bh - y0) * k) >> 8);
                fx3(x, y, z, fx, OBANK_FX_A, 272, from > 0 ? 18 - stt * 2 : -18 + stt * 2, -1);
                if (stt > 2) fx3(x + from * 8, y + 6, z - 12, FX_SPEEDLINE, OBANK_FX_B, 224, from > 0 ? 16 : -16, -1);
            } else if (stt < 15) {
                fx_spr_aff(dx + from * 4, dy, FX_IMPACT, OBANK_FX_HIT, 336 - (stt - 8) * 18, stt * 10);
                if (stt < 13) big_draw(dx + from * 4, dy, FXB_FLARE, OBANK_FX_HIT, 160 + (stt - 8) * 24,
                                       160 + (stt - 8) * 24, stt * 8, 0, ATTR0_BLEND);
                ring3(bx, 0, bz, (stt - 7) * 4, FXB_WAVE, OBANK_FX_B, 0, 1);
            }
            if (impact_when(s0 + 8, (i == n - 1 && (anim.flags & HITF_LAST)) ? st + (anim.move == M_HAMMER_FIST) : 0,
                            dx + from * 4, dy) && i == n - 1)
                feel.zoom = 12;
        }
        if (anim.move == M_HAMMER_FIST && t < 6) anim.mon_dy[side] = -t;
        break;
    }
    case AK_ROAR: {
        /* rears up -> species cry + sonic shockwaves + H-blank acoustic ripple + dust wave */
        int status = MOVES[anim.move].cat == CAT_STATUS;
        anim_sfx_at(1, SFX_WINDUP);
        if (t < 10) {
            anim.scale_x[side] = 256 - t * 3;
            anim.scale_y[side] = 256 + t * 5;
            anim.mon_dy[side] = -t / 2;
        } else if (t < 46) {
            anim.scale_x[side] = 288 + ((t & 2) ? 8 : 0);
            anim.scale_y[side] = 234;
            if (t == 10 && !anim_frozen) {
                sfx_play_cry(side_mon(side)->species, CRY_FIERCE);
                a3_sfx_cue(SFX_SONIC);
                feel.zoom = status ? 12 : 20;
            }
            shake(status ? 28 : 68, 0);
            anim.wobble = status ? 1 : 3;
        }
        for (int i = 0; i < n + 3; i++) {
            int pt = t - 10 - i * 7;
            if (pt < 0 || pt >= 24) continue;
            int x = status ? sx : sx + (dx - sx) * pt / 26;
            int y = status ? sy - 8 : sy - 8 + (dy - sy) * pt / 26;
            int sc = 96 + ease_out(pt, 24) * 420 / 256;
            if (sc > 512) sc = 512;
            if (pt < 20 || (pt & 1)) big_spr(x, y, FXB_RING, (i & 1) ? OBANK_FX_B : OBANK_FX_A, sc, sc * 3 / 4);
        }
        if (t >= 10 && t < 42) {
            int r = (t - 10) * 4;
            if (r <= 30) ring3(ax, 0, az, r, FXB_WAVE, OBANK_FX_A, 0, 1);
            bead_ring3(ax, 2, az, r + 8, 10, t * 2, FX_DUST, OBANK_FX_B, 200, side);
        }
        if (fx2 == FX_EYES && t > 8 && t < 44) fx_spr(sx + dir * 8, sy - 10, FX_EYES, OBANK_FX_B);
        if (fx2 == FX_NOTE && t > 12 && t < 40 && (t & 4))
            fx_spr(sx + dir * 20, sy - 20 - (t - 12) / 2, FX_NOTE, OBANK_FX_B);
        if (status) {
            anim.tint_side = side;
            anim.tint_amount = t > 10 ? 8 : 0;
            self_pulse_when(20);
        } else {
            impact_when(24, st, dx, dy);
            anim.bg_amount = t > 8 && t < 50 ? tint_amt : 0;
        }
        break;
    }
    case AK_GEYSER: {
        /* seismic rumble + boiling vortex -> towering 32x32 FXDB_PILLAR spout -> raining spray */
        int gy = side_gy(foe);
        anim_sfx_at(2, SFX_QUAKE_RUMBLE);
        anim_sfx_at(20, SFX_ERUPT);
        anim_sfx_at(26, SFX_SURF_WAVE);
        if (t < 20) {
            shake(14 + t, 1);
            ring3(bx, 0, bz, 4 + t, FXB_VORTEX, OBANK_FX_B, -t * 12, 1);
            if (t & 4) fx_spr(dx + ((t * 7) % 20) - 10, gy - 2, FX_DUST, OBANK_FX_B);
        } else if (t < 52) {
            int h = ease_out(t - 20, 10) * 116 / 256;
            if (t > 40) h = h * (52 - t) / 12;
            int w = t < 40 ? 280 + ((t & 2) ? 32 : 0) : 280 - (t - 40) * 18;
            if (w > 24)
                for (int y = gy - 12; y > gy - 12 - h; y -= 26)
                    dyn_big_draw(dx, y, FXDB_PILLAR, OBANK_FX_A, w, 256, 0, 0, t > 38 ? ATTR0_BLEND : 0);
            for (int k = 0; k < h; k += 10) {
                int a = t * 24 + k * 6;
                int r = 10 + (k >> 3);
                fx3(bx + (a3_cos(a) * r >> 8), k, bz + (a3_sin(a) * r >> 8), (k / 10 + t / 2) & 1 ? FX_DROP : FX_BUBBLE,
                    (k / 10) & 1 ? OBANK_FX_B : OBANK_FX_A, 256, 0, foe);
            }
            ring3(bx, 0, bz, 22 + ((t & 3) << 1), FXB_WAVE, OBANK_FX_A, t * 8, 1);
            if (t > 26) fx3(bx, h + 8, bz, fx2, OBANK_FX_B, 272 + (t - 26) * 8, 0, -1);
            if (t > 28 && (t & 1))
                p3_add(bx, h, bz, fx_rand(44) - 22, 12 + fx_rand(10), fx_rand(44) - 22, FX_DROP, OBANK_FX_A, 26, 2, 0,
                       P3_BOUNCE | P3_SHRINK);
            anim.mon_dy[foe] = -h / 5;
            anim.tint_amount = 8;
            anim.wobble = 2;
        }
        if (impact_when(22, st, dx, dy)) feel.zoom = 16;
        anim.bg_amount = t > 16 && t < 54 ? tint_amt : 0;
        break;
    }
    case AK_SUNSHAFT: {
        /* sky blooms with FXDB_CROWN -> towering FXDB_PILLAR sunlight shaft -> glowing mandala */
        anim.bg_color = RGB15(31, 31, 20);
        anim.bg_amount = t < 56 ? (t < 10 ? t : 10) : 0;
        anim_sfx_at(2, SFX_CHARGE);
        anim_sfx_at(14, SFX_BEAM);
        anim_sfx_at(24, SFX_SPARKLE);
        if (t < 24)
            dyn_big_draw(dx, 14, FXDB_CROWN, OBANK_FX_B, 96 + t * 14, 96 + t * 14, t * 4, 0, ATTR0_BLEND);
        if (t < 14) fx_spr_aff(sx, sy - 24, FX_SPARKLE, OBANK_FX_B, 128 + t * 22, t * 6);
        if (t >= 14 && t < 52) {
            int h = ease_in(t - 14, 8) * (dy + 16) / 256;
            int wid = t < 40 ? 300 + ((t & 2) ? 36 : 0) : 300 - (t - 40) * 20;
            for (int y = 0; y < h; y += 26)
                dyn_big_draw(dx, y, FXDB_PILLAR, (y & 32) ? OBANK_FX_B : OBANK_FX_A, wid, 256, 0, 0, ATTR0_BLEND);
            for (int y = 0; y < h; y += 18)
                fx_spr_aff2(dx, y, fx, OBANK_FX_A, wid, 256, 0);
            if (h >= dy) dyn_ring3(bx, 0, bz, 22 + ((t & 4) ? 2 : 0), FXDB_SIGIL, OBANK_FX_B, t * 4, 1);
            if (t > 22) fx_spr(dx + tri_sin(t * 21) / 5, dy + tri_sin(t * 13) / 8, fx2, OBANK_FX_B);
            if ((t & 3) == 0)
                p3_add(bx + fx_rand(30) - 15, 2, bz + fx_rand(24) - 12, 0, 12, 0, FX_SPARKLE, OBANK_FX_B, 20, -1, 8, 0);
            anim.tint_amount = 10;
        }
        if (t >= 22 && t < 26) anim.bright = 8;
        if (impact_when(22, st, dx, dy)) feel.zoom = 14;
        break;
    }
    case AK_FAULT: {
        /* seismic fissure racing across the ground -> erupting FXDB_SPIKE & bouncing boulders */
        anim_sfx_at(2, SFX_QUAKE_RUMBLE);
        anim_sfx_at(27, SFX_ERUPT);
        anim_sfx_at(34, SFX_BOULDER);
        int len = t < 26 ? ease_in(t, 26) : 256;
        int segs = 11;
        for (int i = 0; i <= segs; i++) {
            int k = i * 256 / segs;
            if (k > len) break;
            int x = ax + ((ux * k) >> 8) + ((i & 1) ? 5 : -5), z = az + ((uz * k) >> 8);
            int px, py, s = w3_proj(x, 0, z, &px, &py);
            if (t < 58) fx_draw(px, py, fx, OBANK_FX_A, w3_spr_scale(s), (w3_spr_scale(s) * 3) >> 2, (i & 1) ? 8 : -8, 0);
        }
        if (t < 26) shake(22 + t, 1);
        if (t == 27 && !anim_frozen)
            for (int k = 0; k < 8; k++)
                p3_add(bx + (k - 4) * 9, 2, bz + ((k * 7) % 11) - 5, (k - 4) * 7, 42 + (k & 1) * 14, fx_rand(20) - 10,
                       k & 1 ? fx2 : FX_CHUNK, k & 1 ? OBANK_FX_B : OBANK_FX_A, 30, 4, 12 * ((k & 1) ? 1 : -1),
                       P3_BOUNCE | P3_SHADOW);
        if (t >= 26 && t < 50) {
            int et = t - 26;
            int hh = et < 6 ? ease_out(et, 6) * 300 >> 8 : et < 18 ? 300 : 300 - (et - 18) * 40;
            if (hh > 64) {
                dyn_big3t(bx - 16, (hh * 14) >> 8, bz - 6, FXDB_SPIKE, OBANK_FX_A, 220, hh, 0, foe, 0);
                dyn_big3t(bx + 16, (hh * 16) >> 8, bz + 8, FXDB_SPIKE, OBANK_FX_B, 240, hh, 0, foe, 0);
            }
            anim.mon_dy[foe] = et < 18 ? -soft_sin(et * 8) / 5 : 0;
            ring3(bx, 0, bz, et * 2, FXB_WAVE, OBANK_FX_B, 0, 1);
        }
        if (impact_when(27, st, dx, dy)) feel.zoom = 18;
        break;
    }
    case AK_WOBBLE: {
        /* DREAMQUAKE: scanline distortion + mosaic + giant sigil + nested gyro rings + camera sway */
        anim_sfx_at(2, SFX_DREAM);
        anim_sfx_at(16, SFX_GRAVITY);
        anim_sfx_at(30, SFX_EXPLODE);
        int k = t < 12 ? t : t > 48 ? 64 - t : 12;
        anim.wobble = k * 7 / 12;
        anim.mosaic = k * 5 / 12;
        a3_cam_x = (a3_sin(t * 5) * k) >> 9;
        a3_cam_y = (a3_sin(t * 7) * k) >> 10;
        if (t > 6 && t < 56)
            dyn_big3(bx, bh, bz + 12, FXDB_SIGIL, OBANK_FX_A, 280 + (a3_sin(t * 10) >> 4), -t * 4, foe);
        for (int i = 0; i < n; i++) {
            int pt = (t + i * 10) % 30;
            int kk = 96 + pt * 12;
            big_draw(dx, dy, FXB_RING, (i & 1) ? OBANK_FX_B : OBANK_FX_A, kk,
                     (kk * atleast(absi(a3_sin(t * 4 + i * 60)), 40)) >> 8, i * 85 + t * 2, 1, 0);
        }
        anim.mon_dx[foe] = soft_sin(t * 12) / 10;
        anim.mon_dx[side] = soft_sin(t * 12 + 128) / 20;
        anim.tint_amount = 8;
        anim.bg_amount = t < 56 ? tint_amt : 0;
        impact_when(30, st, dx, dy);
        break;
    }
    case AK_HEAL: {
        /* glowing sigil circle under user -> sunlight / candle circle / nap -> rising sparkle helix */
        anim.tint_side = side;
        anim_sfx_at(4, SFX_HEAL_CHIME);
        anim_sfx_at(22, SFX_SPARKLE);
        int k = t < 10 ? t * 26 : t > 48 ? (58 - t) * 26 : 256;
        if (k > 0) dyn_ring3(ax, 0, az, (k * 26) >> 8, FXDB_SIGIL, OBANK_FX_B, -t * 3, 1);
        if (fx == FX_SUNRAY) {
            anim.bg_color = RGB15(31, 30, 18);
            anim.bg_amount = t < 52 ? 5 : 0;
            if (t >= 6 && t < 48)
                for (int y = 0; y < sy + 10; y += 16)
                    fx_spr_aff2(sx, y, FX_SUNRAY, OBANK_FX_A, 384, 256, 0);
        } else if (fx == FX_CANDLE) {
            anim.bg_color = RGB15(3, 2, 6);
            anim.bg_amount = t < 52 ? (t < 8 ? t : 8) : 0;
            for (int i = 0; i < 6; i++) {
                if (t <= 4 + i * 3 || t >= 54) continue;
                int a = i * 43 + 16;
                fx3(ax + (a3_cos(a) * 34 >> 8), 8, az + (a3_sin(a) * 30 >> 8), FX_CANDLE,
                    ((t + i * 3) & 4) ? OBANK_FX_A : OBANK_FX_B, 256, 0, side);
            }
            anim.mon_dy[side] = t > 10 && t < 46 ? -2 : 0;
        } else {
            int curl = t < 12 ? t : t > 44 ? 56 - t : 12;
            anim.scale_x[side] = 256 + curl * 3;
            anim.scale_y[side] = 256 - curl * 4;
            if (t > 10 && t < 46) fx_spr(sx + 18 + (t - 10) / 3, sy - 22 - (t - 10) / 2, FX_ZZZ, OBANK_FX_A);
        }
        if (t < 48 && (fx != FX_CANDLE || t > 16))
            for (int i = 0; i < 6; i++) {
                int pt = (t + i * 8) % 30;
                int a = i * 43 + pt * 9;
                fx3(ax + (a3_cos(a) * 24 >> 8), pt * 2, az + (a3_sin(a) * 24 >> 8), fx2, OBANK_FX_B, 224, 0, side);
            }
        anim.tint_amount = 5 + tri_sin(t * 8) / 16;
        self_pulse_when(20);
        break;
    }
    case AK_CHARGE: {
        /* 3D spherical energy suction + accelerating sigil + camera zoom -> blazing crown/pillar release */
        int self = move_is_self_status(&MOVES[anim.move]);
        int rel = 38;
        anim_sfx_at(2, SFX_CHARGE);
        anim_sfx_at(24, SFX_BUFF_SURGE);
        if (t < rel) {
            for (int i = 0; i < 8; i++) {
                int pt = (t * 2 + i * 11) % 24;
                int a = i * 32 + t * 4, e = (i * 45) % 128 - 64;
                int r = 52 - pt * 52 / 24;
                int ce = a3_cos(e) * r >> 8;
                fx3(ax + (a3_cos(a) * ce >> 8), ah + (a3_sin(e) * r >> 8), az + (a3_sin(a) * ce >> 8),
                    (i & 1) ? fx2 : FX_SPARKLE, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 176 + pt * 4, 0, side);
            }
            dyn_ring3(ax, 0, az, 14 + t / 3, FXDB_SIGIL, OBANK_FX_A, (t * t) >> 3, 1);
            anim.tint_side = side;
            anim.tint_amount = t * 8 / rel;
            anim.mon_dx[side] = t > 20 ? ((t & 1) ? 1 : -1) : 0;
            anim.scale_x[side] = 256 + t;
            anim.scale_y[side] = 256 + t;
            a3_cam_zoom = 256 + t / 3;
            anim.bg_amount = t * tint_amt / rel;
        } else if (self) {
            int it = t - rel;
            anim_sfx_at(rel, SFX_ERUPT);
            anim.bg_amount = it < 26 ? tint_amt + 2 : 0;
            if (it < 24) {
                dyn_big_draw(sx, sy, FXDB_CROWN, OBANK_FX_A, 160 + it * 14, 160 + it * 14, -it * 5, 0, ATTR0_BLEND);
                big_draw(sx, sy, FXB_FLARE, OBANK_FX_B, 144 + it * 14, 144 + it * 14, it * 7, 0, 0);
                ring3(ax, 0, az, 8 + it * 2, FXB_WAVE, OBANK_FX_A, it * 8, 1);
                for (int i = 0; i < n; i++) {
                    int a = i * 256 / n + it * 8, r = 10 + it * 2;
                    fx3(ax + (a3_cos(a) * r >> 8), ah + it, az + (a3_sin(a) * r >> 8),
                        (i & 1) ? fx2 : fx, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 240, it * 8, side);
                }
            }
            if (it < 4) anim.bright = 8;
            anim.tint_side = side;
            anim.tint_amount = it < 20 ? 10 : 0;
            self_pulse_when(rel + 2);
        } else {
            int it = t - rel;
            anim.bg_amount = it < 30 ? tint_amt + 3 : 0;
            if (fx == FX_BOLT) {
                anim_sfx_at(rel, SFX_THUNDER);
                if (it < 16 && !(it & 2)) {
                    for (int y = -8; y < dy; y += 16)
                        fx_spr_aff2(dx + (((y >> 4) & 1) ? 4 : -4), y, FX_BOLT, OBANK_FX_A, 384, 256, 0);
                    for (int y = 0; y < dy; y += 26)
                        dyn_big_draw(dx, y, FXDB_PILLAR, OBANK_FX_B, 224, 256, 0, 0, ATTR0_BLEND);
                }
                if (it < 4) anim.bright = 12;
                if (it < 18) ring3(bx, 0, bz, 6 + it * 2, FXB_WAVE, OBANK_FX_A, it * 16, 1);
            } else {
                anim_sfx_at(rel, SFX_LAUNCH);
                anim_sfx_at(rel + 8, SFX_EXPLODE);
                if (it < 8) {
                    int x, y, z;
                    pair_w3_path(side, foe, it * 32, 20, &x, &y, &z);
                    fx3(x, y, z, FX_BURST, OBANK_FX_A, 288 + it * 18, it * 16, -1);
                } else if (it < 32) {
                    int g = it - 8;
                    dyn_big_draw(dx, dy, FXDB_CROWN, OBANK_FX_B, 160 + g * 15, 160 + g * 15, -g * 4, 0, ATTR0_BLEND);
                    big_draw(dx, dy, FXB_FLARE, OBANK_FX_A, 160 + g * 14, 160 + g * 14, g * 6, 0, 0);
                    ring3(bx, 0, bz, g * 2, FXB_WAVE, OBANK_FX_B, 0, 1);
                    for (int i = 0; i < n; i++) {
                        int a = i * 256 / n + it * 3, e = (i * 37) % 96 - 48;
                        int r = g * 3, ce = a3_cos(e) * r >> 8;
                        fx3(bx + (a3_cos(a) * ce >> 8), bh + (a3_sin(e) * r >> 8), bz + (a3_sin(a) * ce >> 8),
                            fx_frame(fx2, fx2 == FX_FLAME_B ? FX_FLAME_A : fx2, it + i), (i & 1) ? OBANK_FX_B : OBANK_FX_A,
                            256, 0, foe);
                    }
                }
                if (it >= 8 && it < 12) anim.bright = 10;
            }
            if (impact_when(fx == FX_BOLT ? rel + 1 : rel + 8, st + 1, dx, dy)) feel.zoom = 20;
            anim.tint_side = foe;
            if (it > 8) anim.tint_amount = 10;
        }
        break;
    }
    case AK_LURE: {
        /* eerie bobbing wisp/trinket -> tight 3D orbit -> sudden blinding hex flare */
        int lf = fx == FX_TRINKET ? FX_TRINKET : FX_WISP;
        anim_sfx_at(2, SFX_DREAM);
        anim_sfx_at(30, SFX_VORTEX);
        anim_sfx_at(62, SFX_EXPLODE);
        int x, y, z;
        if (t < 30) {
            pair_w3_path(side, foe, t * 256 / 30, 30, &x, &y, &z);
            y += 12 + (a3_sin(t * 16) >> 5);
        } else {
            int a = (t - 30) * 14 - 64;
            int r = t < 54 ? 26 : 26 - (t - 54) * 3;
            x = bx + (a3_cos(a) * r >> 8);
            z = bz + (a3_sin(a) * r >> 8);
            y = bh + 12 + (a3_sin(t * 16) >> 6);
        }
        if (t < 62) {
            fx3(x, y, z, lf, OBANK_FX_A, 256 + (a3_sin(t * 20) >> 2), lf == FX_TRINKET ? a3_sin(t * 8) >> 3 : 0, foe);
            shadow3(x, z, 180, y);
        }
        if (fx2 == FX_EYES && t > 34 && t < 62 && (t & 8)) fx_spr(dx, dy - 8, FX_EYES, OBANK_FX_B);
        if (t > 8 && (t & 3) == 0 && t < 60) p3_add(x, y - 4, z, 0, -3, 0, FX_SPARKLE, OBANK_FX_B, 10, 0, 6, 0);
        if (t >= 62 && t < 72) {
            big_draw(dx, dy, FXB_FLARE, OBANK_FX_A, 176 + (t - 62) * 18, 176 + (t - 62) * 18, t * 5, 0, 0);
            ring3(bx, 0, bz, 8 + (t - 62) * 3, FXB_WAVE, OBANK_FX_B, 0, 1);
        }
        impact_when(62, st, dx, dy);
        anim.bg_amount = t > 20 && t < 70 ? 6 : 0;
        break;
    }
    case AK_STOOP: {
        /* folds wings & rockets skyward -> swelling shadow -> supersonic dive -> shockwave crash */
        anim_sfx_at(2, SFX_FLY_WHOOSH);
        anim_sfx_at(22, SFX_TELEPORT_ZIP);
        anim_sfx_at(30, SFX_EXPLODE);
        if (t < 16) {
            anim.mon_dy[side] = -ease_in(t, 16) * 140 / 256;
            anim.scale_x[side] = 224;
            anim.scale_y[side] = 296;
        } else if (t < 22) {
            anim.hide[side] = 1;
        } else if (t < 30) {
            int k = ease_in(t - 22, 8);
            anim.mon_dx[side] = dx - sx;
            anim.mon_dy[side] = (dy - sy) - 120 + 120 * k / 256;
            anim.scale_x[side] = 216;
            anim.scale_y[side] = 304;
            anim.afterimage = 1;
            fx_spr_aff(dx - 10, dy - 42 + (t - 22) * 5, FX_SPEEDLINE, OBANK_FX_B, 272, 64);
            fx_spr_aff(dx + 12, dy - 32 + (t - 22) * 5, FX_SPEEDLINE, OBANK_FX_A, 256, 64);
        } else if (t < 36) {
            anim.mon_dx[side] = dx - sx;
            anim.mon_dy[side] = dy - sy - 10;
        } else {
            int k = 256 - ease_out(t - 36, 18);
            anim.mon_dx[side] = (dx - sx) * k / 256;
            anim.mon_dy[side] = (dy - sy - 10) * k / 256;
        }
        if (t >= 14 && t < 30) shadow3(bx, bz, 300 + (t - 14) * 22, (30 - t) * 10);
        if (impact_when(30, st, dx, dy)) {
            burst3(foe, 0, bh, 0, 8, 18, 18, fx2, OBANK_FX_B, 32, 1, P3_TUMBLE);
            feel.zoom = 20;
        }
        if (t >= 30 && t < 46) {
            ring3(bx, 0, bz, 6 + (t - 30) * 3, FXB_WAVE, OBANK_FX_A, 0, 1);
            if (t < 38) big_draw(dx, dy, FXB_FLARE, OBANK_FX_HIT, 180 + (t - 30) * 20, 180 + (t - 30) * 20, t * 8, 0, ATTR0_BLEND);
        }
        break;
    }
    case AK_HAYMAKER: {
        /* trembling charge windup -> wide sweeping 3D arc past camera -> earth-shattering haymaker */
        anim_sfx_at(2, SFX_WINDUP);
        anim_sfx_at(14, SFX_CHARGE);
        anim_sfx_at(24, SFX_LAUNCH);
        anim_sfx_at(32, SFX_EXPLODE);
        if (t < 24) {
            anim.mon_dx[side] = -dir * ease_out(t, 24) * 14 / 256 + ((t > 12 && (t & 1)) ? 1 : 0);
            anim.scale_x[side] = 256 - t * 2;
            anim.scale_y[side] = 256 + t * 2;
            if (t > 8) fx3_at(side, -dir * 26, ah + 10, -8, fx, OBANK_FX_A, 256 + (t - 8) * 8, -dir * t * 2);
            if (t > 14) ring3(ax, 0, az, 10 + (t - 14), FXB_RING, OBANK_FX_B, t * 10, 1);
        } else if (t < 32) {
            int k = ease_in(t - 24, 8);
            anim.mon_dx[side] = -dir * 14 + dir * 54 * k / 256;
            int x = ax + ((ux * k) >> 8), z = az + ((uz * k) >> 8) - (a3_sin(k / 2) * 74 >> 8);
            int y = ah + 20 - ((20 + ah - bh) * k >> 8);
            fx3(x, y, z, fx, OBANK_FX_A, 320, dir * (t - 24) * 16, -1);
            int px, py;
            w3_proj(x, y, z, &px, &py);
            fx_spr_aff(px - dir * 14, py + 4, FX_SPEEDLINE, OBANK_FX_B, 288, 0);
        } else {
            anim.mon_dx[side] = dir * 40 * (256 - ease_out(t - 32, 20)) / 256;
            if (t < 42) big_spr(dx, dy, FXB_RING, OBANK_FX_HIT, 128 + (t - 32) * 26, 128 + (t - 32) * 26);
            if (t < 40) big_draw(dx, dy, FXB_FLARE, OBANK_FX_A, 180 + (t - 32) * 24, 180 + (t - 32) * 24, t * 7, 0, ATTR0_BLEND);
            if (t < 48) ring3(bx, 0, bz, 6 + (t - 32) * 3, FXB_WAVE, OBANK_FX_A, 0, 1);
        }
        if (t >= 32 && t < 35) anim.bright = 8;
        if (impact_when(32, st + 1, dx, dy)) feel.zoom = 24;
        break;
    }
    case AK_SPIRAL: {
        /* 3D corkscrew of razor blades/leaves -> twin-beat slicing hits + burst */
        anim_sfx_at(4, SFX_LAUNCH);
        anim_sfx_at(24, SFX_SLASH);
        anim_sfx_at(34, SFX_SLASH);
        int ul = 169;
        int px = -uz * 256 / ul, pz = ux * 256 / ul;
        for (int i = 0; i < n; i++) {
            int pt = t - 4 - i * 3;
            if (pt < 0 || pt >= 28) continue;
            int k = pt * 256 / 22, x, y, z;
            pair_w3_path(side, foe, k > 256 ? 256 : k, 0, &x, &y, &z);
            int a = pt * 22 + i * 32;
            int r = 18 - (pt > 20 ? (pt - 20) * 3 : 0);
            int c = a3_cos(a) * r >> 8;
            x += (c * px) >> 8;
            z += (c * pz) >> 8;
            y += a3_sin(a) * r >> 8;
            fx3t(x, y, z, ((pt >> 2) & 1) ? fx2 : fx, (i & 1) ? OBANK_FX_B : OBANK_FX_A, tumble(a * 2, 72), 256, a,
                 k >= 230 ? foe : -1);
        }
        impact_when(26, 0, dx, dy);
        if (impact_when(34, st, dx, dy)) burst3(foe, 0, bh, -6, 6, 22, 14, fx2, OBANK_FX_B, 22, 1, P3_TUMBLE);
        if (t >= 34 && t < 46) ring3(bx, 0, bz, 6 + (t - 34) * 2, FXB_WAVE, OBANK_FX_A, t * 8, 1);
        break;
    }
    case AK_RIPPLE: {
        /* tranquil concentric rings + translucent sigil shimmer + gentle chimes */
        anim_sfx_at(4, SFX_HEAL_CHIME);
        anim_sfx_at(22, SFX_SPARKLE);
        anim.tint_side = side;
        anim.tint_amount = 6;
        anim.bg_amount = t < 50 ? 5 : 0;
        if (t > 4 && t < 48) dyn_ring3(ax, 0, az, 22, FXDB_SIGIL, OBANK_FX_B, t * 2, 1);
        for (int i = 0; i < n + 1; i++) {
            int pt = (t + i * 12) % 42;
            if (t + 10 > anim.dur && pt < 10) continue;
            ring3(ax, 0, az, 6 + pt * 3 / 4, pt < 28 ? FXB_RING : FXB_WAVE, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 0, 1);
        }
        if (t > 8 && t < 44 && ((t >> 3) & 1)) fx_spr(sx, sy - 26, fx2, OBANK_FX_B);
        self_pulse_when(20);
        break;
    }
    case AK_WRAP: {
        /* whipping silk/threads -> tightening 3D helix bind + squeezing shudder */
        anim_sfx_at(4, SFX_LAUNCH);
        anim_sfx_at(20, SFX_CHAIN);
        for (int i = 0; i < n; i++) {
            int pt = t - 4 - i * 6;
            if (pt < 0) continue;
            if (pt < 16) {
                int x, y, z;
                pair_w3_path(side, foe, pt * 16, 30, &x, &y, &z);
                fx3(x, y, z, fx, OBANK_FX_A, 256, a3_atan2(dy - sy, dx - sx), -1);
            } else if (t < 52 && i == 0) {
                int top = 8 + ((t - 20) * 3 < 60 ? (t - 20) * 3 : 60);
                helix3(foe, bx, bz, 4, top, 24 - (t > 36 ? (t - 36) / 3 : 0), 6, 256 * 3, t * 14, 14, fx, fx2, 224);
            }
        }
        if (t > 22 && t < 52) {
            anim.scale_x[foe] = 236;
            anim.mon_dx[foe] = (t & 4) ? 1 : -1;
            ring3(bx, 0, bz, 18, FXB_RING, OBANK_FX_B, -t * 8, 1);
        }
        impact_when(22, 0, dx, dy);
        break;
    }
    case AK_GUARD: {
        /* heavy defensive stance -> translucent FXDB_SHIELD ward dome + glint sweep */
        anim_sfx_at(4, SFX_SHIELD);
        anim_sfx_at(18, SFX_COUNTER_GLINT);
        int k = t < 10 ? t : t < 34 ? 10 : 46 - t;
        if (k < 0) k = 0;
        anim.scale_x[side] = 256 + k * 4;
        anim.scale_y[side] = 256 - k * 4;
        anim.tint_side = side;
        anim.tint_amount = k * 8 / 10;
        if (k) {
            ring3(ax, 0, az, 12 + k, FXB_RING, OBANK_FX_B, t * 3, 1);
            dyn_big_draw(sx, sy - 4, FXDB_SHIELD, OBANK_FX_A, 160 + k * 20, 160 + k * 20, 0, 0, ATTR0_BLEND);
        }
        if ((fx == FX_PEBBLE || fx == FX_FLAKE || fx == FX_VINE || fx == FX_THORN) && t < 20)
            orbit3(side, ah - 4, 48 - t * 2, 50, t * 4, 6, fx, fx, 256, 0);
        if ((fx == FX_VINE || fx == FX_THORN) && t >= 18 && t < 42)
            for (int i = 0; i < 4; i++) {
                int lat = (i - 2) * 16 + 8;
                int grow = t < 26 ? (t - 18) * 256 / 8 : 256;
                fx3t(ax + (ux >> 3) - lat * uz / 169, 6 + ((i & 1) ? 4 : 0), az + (uz >> 3) + lat * ux / 169,
                     (i & 1) ? fx2 : fx, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 256, grow, 0, -1);
            }
        if (t >= 18 && t < 32) {
            int gx = sx - 24 + (t - 18) * 4;
            fx_spr_aff(gx, sy - 12 + (t - 18), FX_SPARKLE, OBANK_FX_HIT, 336, t * 10);
        }
        self_pulse_when(10);
        break;
    }
    case AK_RUSH: {
        /* dust-kicking windup -> blistering afterimage charge -> booming recoil crash & bounce-back */
        anim_sfx_at(2, SFX_WINDUP);
        anim_sfx_at(12, SFX_TELEPORT_ZIP);
        anim_sfx_at(20, SFX_EXPLODE);
        int l;
        if (t < 12) l = -ease_out(t, 12) * 14 / 256;
        else if (t < 20) l = -14 + 64 * ease_in(t - 12, 8) / 256;
        else if (t < 24) l = 50;
        else if (t < 34) l = 50 - 72 * ease_out(t - 24, 10) / 256;
        else l = -22 + 22 * ease_out(t - 34, 14) / 256;
        anim.mon_dx[side] = dir * l;
        anim.mon_dy[side] = -dir * l / 3;
        if (t < 12) {
            anim.scale_x[side] = 256 - t * 3;
            anim.scale_y[side] = 256 + t * 3;
            if (t & 1)
                p3_add(ax - (ux >> 4), 2, az - (uz >> 4), -ux / 6 + fx_rand(12) - 6, 7 + fx_rand(8), -uz / 6, FX_DUST,
                       OBANK_FX_B, 14, 1, 0, P3_SHRINK);
        }
        anim.afterimage = t >= 12 && t < 23;
        if (t >= 12 && t < 22)
            for (int k = 0; k < 3; k++)
                fx_spr(sx + dir * (l - 16 - k * 12), sy - 8 + k * 8 - dir * l / 3,
                       fx == FX_IMPACT ? FX_SPEEDLINE : fx_is_hit(fx) ? fx2 : fx, OBANK_FX_B);
        if (fx == FX_BUG && t < 34) {
            int wk = l * 256 / 64;
            int cx = ax + ((ux * wk) >> 8), cz = az + ((uz * wk) >> 8);
            for (int k = 0; k < n; k++) {
                int a = t * 16 + k * 256 / n;
                fx3(cx + (a3_cos(a) * 26 >> 8), ah + (a3_sin(a * 2) >> 5), cz + (a3_sin(a) * 20 >> 8), FX_BUG,
                    (k & 1) ? OBANK_FX_B : OBANK_FX_A, 224, 0, cz > (az + bz) / 2 ? foe : side);
            }
        }
        if (fx == FX_METEOR && t >= 12 && t < 24)
            fx_spr_aff(sx + dir * l + dir * 10, sy - 8 - dir * l / 3, FX_METEOR, OBANK_FX_A, 400, 0);
        if (t >= 24 && t < 34 && (t & 1)) anim.mon_dy[side] -= 2;
        if (t >= 20 && t < 34) {
            ring3(bx, 0, bz, 6 + (t - 20) * 3, FXB_WAVE, OBANK_FX_A, 0, 1);
            if (t < 27) big_draw(dx - dir * 8, dy, FXB_FLARE, OBANK_FX_HIT, 180 + (t - 20) * 24, 180 + (t - 20) * 24, t * 8, 0, ATTR0_BLEND);
        }
        if (impact_when(20, st + 1, dx - dir * 8, dy)) feel.zoom = 20;
        break;
    }
    /* ---------------- expansion kinds ---------------- */
    case AK_RATTLE: {
        /* bones gather on a tilted orbit round the foe, jittering -> clatter in with burst */
        anim_sfx_every(4, 24, 6, SFX_MULTI_TICK);
        anim_sfx_at(30, SFX_SHATTER);
        anim.mon_dx[side] = t < 24 ? ((t & 2) ? 1 : -1) : 0;
        if (t < 30) {
            int r = t < 8 ? 40 - t : 32;
            if (t >= 22) r = 32 - 32 * ease_in(t - 22, 8) / 256;
            int cx = bx, cz = bz;
            for (int i = 0; i < n; i++) {
                if (t < 6 && ((t + i) & 1)) continue;
                int a = i * 256 / n + t * 6;
                int jx = ((t + i) & 2) ? 2 : -2, jy = ((t + i * 3) & 4) ? 1 : -1;
                fx3t(cx + (a3_cos(a) * r >> 8) + jx, bh + (a3_sin(a) * r >> 9) + jy, cz + (a3_sin(a) * r >> 8), fx,
                     (i & 1) ? OBANK_FX_B : OBANK_FX_A, tumble(t * 12 + i * 50, 80), 256, t * 20 + i * 50, foe);
            }
        }
        if (t > 12 && t < 30) anim.mon_dx[foe] = (t & 2) ? 1 : -1;
        if (impact_when(30, st, dx, dy))
            burst3(foe, 0, bh, 0, n + 2, 26, 22, fx, OBANK_FX_A, 22, 3, P3_BOUNCE | P3_TUMBLE);
        if (t >= 30 && t < 38) {
            fx_spr(dx, dy, fx2, OBANK_FX_HIT);
            ring3(bx, 0, bz, 6 + (t - 30) * 3, FXB_WAVE, OBANK_FX_B, 0, 1);
        }
        break;
    }
    case AK_MIST: {
        /* rolling grave fog bank -> eerie rise & shiver + frost crystals */
        anim_sfx_at(3, SFX_WIND);
        anim_sfx_at(28, SFX_HOLLOW);
        for (int i = 0; i < n + 2; i++) {
            int pt = t - i * 3;
            if (pt < 0 || pt >= 52) continue;
            int k = ease_out(pt < 26 ? pt : 26, 26);
            int lat = ((i * 19) % 36) - 18;
            int x = ax + ((ux * k) >> 8) - lat * uz / 169, z = az + ((uz * k) >> 8) + lat * ux / 169;
            int y = 6 + ((i * 7) % 8);
            if (pt > 26) {
                int a = pt * 8 + i * 60;
                x = bx + (a3_cos(a) * (18 + lat / 2) >> 8);
                z = bz + (a3_sin(a) * (16 + lat / 3) >> 8);
                y += (pt - 26) * (1 + (i % 3));
            }
            int sc = 336 + soft_sin(pt * 8 + i * 40) / 2;
            if (pt > 44) sc -= (pt - 44) * 24;
            fx_flags = (i & 1) ? ATTR0_BLEND : 0;
            fx3(x, y, z, fx, (i & 1) ? OBANK_FX_B : OBANK_FX_A, sc, 0, foe);
        }
        fx_flags = 0;
        if (t > 26 && t < 54) ring3(bx, 0, bz, 20, FXB_VORTEX, OBANK_FX_B, -t * 6, 1);
        if (t > 30 && t < 54 && (t & 3) == 0)
            p3_add(bx + fx_rand(40) - 20, bh + 20, bz + fx_rand(30) - 15, 0, -5, 0, fx2, OBANK_FX_B, 16, 0, 5, P3_TUMBLE);
        impact_when(30, st, dx, dy);
        if (t > 30 && t < 56) {
            anim.tint_amount = 8;
            anim.mon_dx[foe] = (t & 2) ? 1 : -1;
        }
        anim.bg_amount = t > 6 && t < 56 ? tint_amt : 0;
        break;
    }
    case AK_SHROUD: {
        /* grave mist spirals up the user with phantom seal + translucent veil */
        anim_sfx_at(2, SFX_HOLLOW);
        anim_sfx_at(32, SFX_SHIELD);
        anim.tint_side = side;
        if (t < 52) dyn_ring3(ax, 0, az, 14 + (t < 16 ? t / 2 : 8), FXDB_SIGIL, OBANK_FX_A, -t * 5, 1);
        for (int i = 0; i < n; i++) {
            int pt = t - i * 4;
            if (pt < 0 || pt >= 44) continue;
            int a = pt * 10 + i * 256 / n;
            int r = 34 - pt * 18 / 44;
            fx3(ax + (a3_cos(a) * r >> 8), 2 + pt * 3 / 2, az + (a3_sin(a) * r >> 8), (pt & 8) ? fx : fx2,
                (i & 1) ? OBANK_FX_B : OBANK_FX_A, 224 + pt * 3, 0, side);
        }
        if (t > 24 && t < 50) {
            fx_flags = ATTR0_BLEND;
            fx_spr_aff(sx, sy - 4, fx2, OBANK_FX_A, 464 + soft_sin(t * 8) / 2, 0);
            fx_flags = 0;
        }
        anim.tint_amount = t < 40 ? t / 4 : t < 52 ? (52 - t) * 10 / 12 : 0;
        anim.bg_amount = t < 54 ? tint_amt / 2 + 2 : 0;
        self_pulse_when(36);
        break;
    }
    case AK_TOLL: {
        /* swinging bronze bell -> resonant knell shockwaves + H-blank vibration + dark flash */
        int by = dy - 26 - (t < 10 ? (10 - t) * 4 : 0);
        int sw = t >= 10 ? soft_sin((t - 10) * 8) / 3 : 0;
        anim_sfx_at(2, SFX_HOLLOW);
        if (t < anim.dur - 6) fx_spr_aff(dx + sw / 3, by, fx, OBANK_FX_A, 400, sw);
        for (int i = 0; i < n; i++) {
            int t0 = 18 + i * 16, pt = t - t0;
            anim_sfx_at(t0, SFX_KNELL);
            if (pt >= 0 && pt < 18) {
                big_spr(dx, by + 8 + pt, FXB_RING, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 96 + pt * 24, 64 + pt * 14);
                ring3(bx, 0, bz, 8 + pt * 2, FXB_WAVE, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 0, 1);
                if (pt < 8) anim.wobble = 2;
            }
            if (pt >= 0 && pt < 3) anim.bright = -5;
            impact_when(t0 + 2, i == n - 1 ? st : 0, dx, dy);
        }
        anim.bg_amount = t < anim.dur - 4 ? tint_amt : 0;
        anim.tint_amount = t > 18 ? 6 + ((t & 8) ? 3 : 0) : 0;
        break;
    }
    case AK_CHOIR: {
        /* spirits rise round the foe + looming 32x32 FXDB_SKULL conductor -> choir converges */
        anim.bg_color = RGB15(4, 3, 8);
        anim.bg_amount = t < 70 ? (t < 12 ? t : 12) : 0;
        anim_sfx_at(4, SFX_HOLLOW);
        anim_sfx_at(24, SFX_KNELL);
        anim_sfx_at(50, SFX_VORTEX);
        anim_sfx_at(62, SFX_EXPLODE);
        if (t >= 12 && t < 62) {
            int sc = t < 24 ? 140 + (t - 12) * 14 : 308;
            dyn_big3t(bx, bh + 16 + (a3_sin(t * 6) >> 6), bz + 16, FXDB_SKULL, OBANK_FX_B, sc, sc, 0, foe, ATTR0_BLEND);
        }
        for (int i = 0; i < n; i++) {
            int a = i * 256 / n + t;
            int pt = t - 4 - i * 3;
            if (pt < 0 || t >= 62) continue;
            int r = 34, y;
            if (t < 50) {
                y = (ease_out(pt < 16 ? pt : 16, 16) * 34 >> 8) + (a3_sin(pt * 10 + i * 60) >> 6);
            } else {
                int k = ease_in(t - 50, 12);
                r = 34 - (34 * k >> 8);
                y = 34 + ((bh - 34) * k >> 8);
            }
            int x = bx + (a3_cos(a) * r >> 8), z = bz + (a3_sin(a) * r >> 8);
            fx3(x, y, z, fx, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 256, a3_sin(pt * 6 + i * 40) >> 5, foe);
            if (t > 20 && t < 50 && (t + i * 5) % 12 == 0)
                p3_add(x, y + 10, z, (i & 1) ? 4 : -4, 8, 0, fx2, OBANK_FX_B, 16, 0, 0, 0);
        }
        if (impact_when(62, st, dx, dy)) feel.zoom = 16;
        if (t >= 62 && t < 74) {
            big_draw(dx, dy, FXB_FLARE, OBANK_FX_A, 144 + (t - 62) * 26, 144 + (t - 62) * 26, t * 4, 0, 0);
            ring3(bx, 0, bz, (t - 62) * 3, FXB_WAVE, OBANK_FX_B, 0, 1);
        }
        if (t >= 62 && t < 66) anim.bright = 8;
        anim.tint_amount = t >= 62 ? 10 : 0;
        break;
    }
    case AK_CHOMP: {
        /* mimic's toothed chest jaws open wide and slam shut with coins spraying out */
        int sc = t < 8 ? 128 + t * 24 : 336;
        int gap = 4;
        for (int i = 0; i < n; i++) {
            int t0 = 8 + i * 14, bt = t - t0;
            anim_sfx_at(t0, SFX_WINDUP);
            anim_sfx_at(t0 + 10, SFX_BITE);
            if (bt >= 0 && bt < 14)
                gap = bt < 9 ? 4 + ease_out(bt, 9) * 20 / 256 : bt < 11 ? 24 - (bt - 9) * 12 : 0;
            if (impact_when(t0 + 11, i == n - 1 ? st : 0, dx, dy)) {
                feel.zoom = 12;
                burst3(foe, 0, bh, -10, 5, 22, 30, fx, OBANK_FX_B, 24, 4, P3_BOUNCE | P3_TUMBLE);
            }
            if (bt >= 11 && bt < 22) ring3(bx, 0, bz, 6 + (bt - 11) * 2, FXB_WAVE, OBANK_FX_B, 0, 1);
        }
        if (t >= 8 + n * 14) gap = 0;
        if (t < anim.dur - 8 || (t & 1)) {
            big_spr(dx, dy - 10 - gap, FXB_CHEST, OBANK_FX_A, sc, sc);
            big_spr(dx, dy + 10 + gap, FXB_CHEST, OBANK_FX_A, sc, -sc);
        }
        if (gap == 0 && t >= 19) anim.mon_dx[foe] = (t & 2) ? 1 : -1;
        break;
    }
    case AK_WHIRL: {
        /* swirling FXDB_TORNADO funnel + orbiting crockery/debris + ground vortex */
        int pair = fx == FX_FLAME_A;
        anim_sfx_at(2, SFX_VORTEX);
        anim_sfx_at(26, pair ? SFX_FIRE : SFX_WIND);
        anim_sfx_at(50, SFX_EXPLODE);
        if (t > 4 && t < 54 && !pair) {
            for (int lv = 0; lv < 3; lv++) {
                int sc = 180 + lv * 52;
                dyn_big3t(bx + (a3_sin(t * 16 + lv * 40) >> 6), 12 + lv * 20, bz, FXDB_TORNADO,
                          (lv & 1) ? OBANK_FX_B : OBANK_FX_A, (t & 4) ? -sc : sc, 240, 0, foe, ATTR0_BLEND);
            }
        }
        for (int i = 0; i < n; i++) {
            int pt = t - i * 2;
            if (pt < 0 || pt >= 56) continue;
            int a = pt * 12 + i * 256 / n;
            int h = (i * 37 + pt * 2) % 56;
            int r0 = 10 + h / 3 + (i % 3) * 3;
            int r = pt < 40 ? r0 + pt / 5 : (r0 + 8) * (56 - pt) / 16;
            int f = pair ? fx_frame(fx, fx2, pt + i) : (i & 1) ? fx2 : fx;
            fx3(bx + (a3_cos(a) * r >> 8), 4 + h, bz + (a3_sin(a) * r >> 8), f, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 240,
                pair ? 0 : pt * 16, foe);
        }
        if (t > 4 && t < 54) ring3(bx, 0, bz, 22, FXB_VORTEX, OBANK_FX_B, -t * 14, 1);
        if (t > 10 && t < 56) anim.mon_dx[foe] = soft_sin(t * 16) / 18;
        impact_when(24, 0, dx, dy);
        if (impact_when(52, st, dx, dy)) burst3(foe, 0, bh, -6, 6, 26, 20, fx2, OBANK_FX_B, 20, 3, P3_BOUNCE | P3_TUMBLE);
        anim.bg_amount = t < 58 ? tint_amt : 0;
        if (pair && t > 8 && t < 56) anim.wobble = 2;
        break;
    }
    case AK_MAGNET: {
        /* electromagnetic pull: pulsing field rings + flying iron shards + crackling static */
        anim_sfx_at(2, SFX_METAL);
        anim_sfx_at(14, SFX_GRAVITY);
        anim_sfx_every(16, 46, 8, SFX_CRACKLE);
        int mx = sx + dir * 22, my = sy - 18;
        int in = t < 8 ? ease_out(t, 8) : t > 52 ? 256 - (t - 52) * 32 : 256;
        if (in > 0)
            fx_spr_aff(mx, my + ((t >> 3) & 1), fx, ((t & 4) && t > 12) ? OBANK_FX_B : OBANK_FX_A, 144 + in / 2,
                       dir > 0 ? 192 : 64);
        for (int k = 0; k < n; k++) {
            if (t < 10 || t > 50) break;
            int pt = (t + k * 8) % 24;
            big_draw(dx + (mx - dx) * pt / 24, dy + (my - dy) * pt / 24, FXB_RING, OBANK_FX_B, 48 + (24 - pt) * 4,
                     96 + (24 - pt) * 5, a3_atan2(my - dy, mx - dx), 1, 0);
        }
        for (int i = 0; i < 6; i++) {
            int pt = t - 12 - i * 5;
            if (pt < 0 || pt >= 20) continue;
            int k = ease_in(pt, 20), x, y, z;
            pair_w3_path(foe, side, k, 20, &x, &y, &z);
            x += (((i * 23) % 30) - 15) * (256 - k) >> 8;
            z += (((i * 13) % 24) - 12) * (256 - k) >> 8;
            fx3t(x, y, z, fx2, OBANK_FX_B, tumble(pt * 20 + i * 40, 64), 256, pt * 20, -1);
        }
        int pull = t < 14 ? 0 : t < 46 ? 9 * ease_out(t - 14, 10) / 256 : 9 - 9 * ease_out(t - 46, 10) / 256;
        anim.mon_dx[foe] = -dir * pull;
        anim.scale_x[foe] = 256 + pull * 3;
        impact_when(30, 0, dx, dy);
        anim.tint_amount = t > 14 && t < 50 ? 6 : 0;
        break;
    }
    case AK_GEARS: {
        /* giant interlocking steel gears clamp & grind with showers of metallic sparks */
        anim_sfx_at(2, SFX_METAL);
        anim_sfx_every(14, 42, 7, SFX_CRACKLE);
        int off = t < 12 ? 56 - 40 * ease_out(t, 12) / 256 : t < 44 ? 16 : 16 + (t - 44) * 4;
        if (t < 52) {
            fx_flat(dx - off, dy, fx, OBANK_FX_A, 270, 420, t * 14);
            fx_flat(dx + off, dy, fx, OBANK_FX_B, 270, 420, -t * 14 + 16);
        }
        if (t >= 12 && t < 44) {
            anim.mon_dy[foe] = (t & 2) ? 1 : -1;
            anim.scale_x[foe] = 232;
            shake(16, 0);
            if ((t % 2) == 0)
                p3_add(bx + ((t & 4) ? 10 : -10), bh, bz - 6, ((t & 4) ? 1 : -1) * (12 + fx_rand(12)), 22 + fx_rand(10),
                       fx_rand(20) - 10, fx2, OBANK_FX_B, 14, 3, 12, P3_BOUNCE);
        }
        for (int i = 0; i < n; i++) impact_when(14 + i * 14, i == n - 1 ? st : 0, dx, dy);
        break;
    }
    case AK_ANVIL: {
        /* whistling drop -> colossal iron anvil slam (SFX_ANVIL) + squash + ground shockwave + dizzy stars */
        anim_sfx_at(4, SFX_WINDUP);
        anim_sfx_at(14, SFX_FLY_WHOOSH);
        if (t < 26) shadow3(bx, bz, 240 + t * 12, (26 - t) * 6);
        int ay = t < 14 ? -40 : t < 26 ? -40 + (dy - 12 + 40) * ease_in(t - 14, 12) / 256 :
                 dy - 12 - (t < 30 ? (30 - t) / 2 : 0);
        if (t >= 14 && (t < 44 || (t < 52 && (t & 1)))) big_spr(dx, ay, FXB_ANVIL, OBANK_FX_A, 304, 304);
        if (t >= 16 && t < 26)
            for (int k = -1; k <= 1; k += 2) fx_spr_aff(dx + k * 14, ay - 22, FX_SPEEDLINE, OBANK_FX_B, 256, 64);
        if (impact_when(26, st + 1, dx, dy)) {
            a3_sfx_cue(SFX_ANVIL);
            shake(104, 1);
            feel.zoom = 22;
            for (int k = 0; k < 12; k++)
                p3_add(bx, 3, bz, a3_cos(k * 21) * 3 >> 4, 4, a3_sin(k * 21) * 3 >> 4, fx, OBANK_FX_A, 18, 0, 0,
                       P3_SHRINK);
        }
        if (t >= 26 && t < 42) {
            ring3(bx, 0, bz, 8 + (t - 26) * 3, FXB_WAVE, OBANK_FX_B, 0, 1);
            fx_spr_aff2(dx, side_gy(foe) - 4, FX_CRACK, OBANK_FX_A, 420, 192, 0);
        }
        if (t >= 26 && t < 44) {
            anim.scale_x[foe] = 256 + 52 * (44 - t) / 18;
            anim.scale_y[foe] = 256 - 68 * (44 - t) / 18;
            anim.mon_dy[foe] = 8 * (44 - t) / 18;
        }
        if (t >= 32 && t < 62) orbit3(foe, bh + 22, 18, 0, t * 10, 3, fx2, fx2, 200, 0);
        break;
    }
    case AK_MOONLIT: {
        /* night falls -> rising crescent moon + FXDB_PILLAR pale moonshaft + lunar sigil -> drain home */
        anim.bg_color = RGB15(2, 3, 10);
        anim.bg_amount = t < 64 ? (t < 12 ? t : 13) : 0;
        anim_sfx_at(2, SFX_CHIME_RUNE);
        anim_sfx_at(20, SFX_BEAM);
        anim_sfx_at(40, SFX_DRAIN);
        anim_sfx_at(56, SFX_HEAL_CHIME);
        int mx = dx - 52, my = t < 20 ? 40 - ease_out(t, 20) * 26 / 256 : 14;
        if (t < 66) {
            fx_spr_aff(mx, my, fx, OBANK_FX_A, 400, 0);
            if (t > 14) big_draw(mx, my, FXB_GLOW, OBANK_FX_B, 280 + ((t & 8) ? 32 : 0), 280 + ((t & 8) ? 32 : 0), 0, 0, ATTR0_BLEND);
        }
        if (t >= 20 && t < 48) {
            int h = ease_in(t - 20, 8) * (dy + 16) / 256;
            for (int y = 0; y < h; y += 26)
                dyn_big_draw(dx, y, FXDB_PILLAR, OBANK_FX_B, 256 + ((t & 2) ? 28 : 0), 256, 0, 0, ATTR0_BLEND);
            for (int y = 0; y < h; y += 16)
                fx_spr_aff2(dx, y, fx2, (y & 16) ? OBANK_FX_B : OBANK_FX_A, 320 + ((t & 2) ? 32 : 0), 256, 0);
            if (h >= dy) dyn_ring3(bx, 0, bz, 22, FXDB_SIGIL, OBANK_FX_B, t * 3, 1);
            anim.tint_amount = 10;
        }
        impact_when(26, st, dx, dy);
        for (int i = 0; i < n; i++) {
            int pt = t - 40 - i * 4;
            if (pt < 0 || pt >= 20) continue;
            int x, y, z;
            pair_w3_path(foe, side, ease_in(pt, 20), 40, &x, &y, &z);
            int a = pt * 20 + i * 51;
            fx3(x + (a3_cos(a) >> 5), y + (a3_sin(a) >> 5), z, FX_SPARKLE, OBANK_FX_B, 256, 0, -1);
        }
        if (t >= 56) {
            anim.tint_side = side;
            anim.tint_amount = 7;
        }
        break;
    }
    case AK_MUON: {
        /* cosmic ray rain piercing at every depth with laser-tick chorus & ground shockwaves */
        anim.bg_amount = t < 54 ? tint_amt : 0;
        anim_sfx_every(4, 44, 6, SFX_LASER);
        for (int i = 0; i < n; i++) {
            int pt = t - 4 - (i * 11) % 36;
            if (pt < 0 || pt >= 16) continue;
            int z = 200 + (i * 61) % 260, x = -110 + (i * 53 + 17) % 280;
            int y = 190 - pt * 16;
            if (y < 0) {
                ring3(x, 0, z, 4 + (-y >> 2), FXB_WAVE, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 0, 1);
                continue;
            }
            fx3(x + pt, y, z, fx, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 256, 0, -1);
            fx3(x + pt - 1, y + 20, z, fx, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 224, 0, -1);
        }
        if (t > 16 && t < 48 && (t & 3) == 0)
            p3_add(bx + fx_rand(44) - 22, bh + fx_rand(30) - 15, bz + fx_rand(30) - 15, 0, 0, 0, fx2, OBANK_FX_B, 8, 0,
                   16, 0);
        impact_when(20, 0, dx, dy);
        impact_when(36, st, dx, dy);
        anim.tint_amount = t > 16 && t < 48 && (t & 2) ? 10 : 0;
        break;
    }
    case AK_METEOR: {
        /* colossal blazing 32x32 FXDB_BOULDER streaks out of the deep sky -> cataclysmic crater */
        anim.bg_color = t < 24 ? RGB15(4, 2, 8) : TYPE_TINT[anim.type];
        anim.bg_amount = t < 22 ? t / 2 + 2 : t < 60 ? tint_amt + 2 : 0;
        anim_sfx_at(2, SFX_FLY_WHOOSH);
        anim_sfx_at(24, SFX_EXPLODE);
        anim_sfx_at(28, SFX_BOULDER);
        if (t < 24) {
            int k = ease_in(t, 24);
            int x = bx + 150 - (150 * k >> 8), y = bh + 220 - ((220) * k >> 8), z = bz + 260 - (260 * k >> 8);
            dyn_big3(x, y, z, FXDB_BOULDER, OBANK_FX_A, 240 + t * 8, t * 10, -1);
            fx3(x + 8, y + 8, z + 6, fx, OBANK_FX_B, 340, 0, -1);
            if (t & 1) p3_add(x + 10, y + 10, z + 10, 8, 6, 8, FX_EMBER, OBANK_FX_A, 14, 0, 0, P3_SHRINK);
            shadow3(bx, bz, 220 + t * 16, 0);
            shake(t * 2, 1);
        }
        if (t >= 24 && t < 28) anim.bright = 14;
        if (impact_when(24, st + 1, dx, dy)) {
            shake(112, 1);
            feel.zoom = 26;
            burst3(foe, 0, 6, 0, 8, 32, 32, fx2, OBANK_FX_B, 28, 4, P3_BOUNCE);
            burst3(foe, 0, 6, 0, 6, 24, 22, FX_EMBER, OBANK_FX_A, 18, 3, P3_SHRINK);
        }
        if (t >= 24 && t < 44) {
            dyn_big_draw(dx, dy, FXDB_CROWN, OBANK_FX_A, 144 + (t - 24) * 20, 144 + (t - 24) * 20, t * 4, 0, ATTR0_BLEND);
            big_spr(dx, dy, FXB_GLOW, OBANK_FX_HIT, 128 + (t - 24) * 20, 128 + (t - 24) * 20);
            ring3(bx, 0, bz, 8 + (t - 24) * 3, FXB_WAVE, OBANK_FX_A, 0, 1);
        }
        if (t >= 24 && t < 60 && (t < 52 || (t & 1)))
            fx_spr_aff2(dx, side_gy(foe) - 4, FX_CRACK, OBANK_FX_B, 464, 208, 0);
        anim.tint_amount = t >= 24 && t < 50 ? 9 : 0;
        break;
    }
    case AK_NOVA: {
        /* starlight collapses into user + FXDB_SIGIL -> blinding FXDB_CROWN supernova eruption */
        int rel = 40;
        anim.bg_color = RGB15(1, 1, 4);
        anim_sfx_at(2, SFX_CHARGE);
        anim_sfx_at(22, SFX_GRAVITY);
        anim_sfx_at(rel, SFX_LAUNCH);
        anim_sfx_at(rel + 6, SFX_EXPLODE);
        anim_sfx_at(rel + 8, SFX_THUNDER);
        if (t < rel) {
            for (int i = 0; i < n; i++) {
                int pt = (t * 2 + i * 9) % 26;
                int a = i * 32 + t * 3, e = (i * 41) % 128 - 64;
                int r = 58 - pt * 58 / 26, ce = a3_cos(e) * r >> 8;
                fx3(ax + (a3_cos(a) * ce >> 8), ah + (a3_sin(e) * r >> 8), az + (a3_sin(a) * ce >> 8), (i & 1) ? fx2 : fx,
                    (i & 1) ? OBANK_FX_B : OBANK_FX_A, 256, 0, side);
            }
            dyn_ring3(ax, 0, az, 26 - t / 3, FXDB_SIGIL, OBANK_FX_A, t * 6, 1);
            anim.tint_side = side;
            anim.tint_amount = t * 10 / rel;
            anim.bg_amount = t * 15 / rel;
            anim.scale_x[side] = anim.scale_y[side] = 256 + t / 2;
            anim.mon_dx[side] = t > 24 ? ((t & 1) ? 1 : -1) : 0;
            a3_cam_zoom = 256 + t / 2;
        } else {
            int it = t - rel;
            anim.bg_amount = it < 36 ? 15 : 0;
            if (it < 6) {
                int x, y, z;
                pair_w3_path(side, foe, it * 42, 20, &x, &y, &z);
                fx3(x, y, z, fx, OBANK_FX_A, 400, it * 22, -1);
            } else if (it < 36) {
                int g = it - 6;
                int gs = 144 + g * 16 > 512 ? 512 : 144 + g * 16;
                dyn_big_draw(dx, dy, FXDB_CROWN, OBANK_FX_B, gs, gs, -g * 4, 0, ATTR0_BLEND);
                big_draw(dx, dy, FXB_FLARE, OBANK_FX_A, gs, gs, g * 5, 0, 0);
                if (g < 22) ring3(bx, 0, bz, g * 3, FXB_WAVE, OBANK_FX_B, 0, 1);
                for (int i = 0; i < n; i++) {
                    int a = i * 256 / n + g * 2, e = (i * 53) % 128 - 64;
                    int r = g * 4, ce = a3_cos(e) * r >> 8;
                    fx3(bx + (a3_cos(a) * ce >> 8), bh + (a3_sin(e) * r >> 8), bz + (a3_sin(a) * ce >> 8), fx,
                        (i & 1) ? OBANK_FX_B : OBANK_FX_A, 256, g * 12, foe);
                }
            }
            anim.bright = it >= 6 && it < 14 ? 16 - (it - 6) * 2 : 0;
            shake(it >= 6 && it < 22 ? 92 : 0, 0);
            if (impact_when(rel + 6, st + 1, dx, dy)) feel.zoom = 26;
            anim.tint_side = foe;
            anim.tint_amount = it > 6 ? 11 : 0;
        }
        break;
    }
    case AK_ARC: {
        /* crackling buildup -> jagged multi-beat electric arcs bridging user to foe + ground waves */
        anim.bg_color = RGB15(4, 4, 12);
        anim.bg_amount = t < 44 ? 7 : 0;
        anim_sfx_at(2, SFX_CRACKLE);
        if (t < 10 && (t & 1)) fx_spr(sx + tri_sin(t * 40) / 4, sy - 8 + tri_sin(t * 40 + 64) / 5, fx2, OBANK_FX_B);
        for (int k = 0; k < n; k++) {
            int t0 = 10 + k * 12, at = t - t0;
            anim_sfx_at(t0, k == n - 1 ? SFX_THUNDER : SFX_ZAP);
            if (at >= 0 && at < 2) anim.bright = 9;
            if (impact_when(t0 + 1, k == n - 1 ? st : 0, dx, dy))
                burst3(foe, 0, bh, -6, 5, 28, 14, FX_SPARK_A, OBANK_FX_A, 12, 3, P3_SHRINK);
            if (at >= 0 && at < 12) {
                ring3(ax, 0, az, 6 + at * 2, FXB_WAVE, OBANK_FX_B, at * 20, 1);
                ring3(bx, 0, bz, 6 + at * 2, FXB_WAVE, OBANK_FX_A, -at * 20, 1);
            }
            if (at < 0 || at >= 10 || (at & 2)) continue;
            int segs = 8;
            for (int s = 0; s <= segs; s++) {
                int jag = (s == 0 || s == segs) ? 0 : ((s * 7 + k * 3 + at / 4) % 5 - 2) * 6;
                int x = sx + (dx - sx) * s / segs, y = sy + (dy - sy) * s / segs + jag;
                fx_spr(x, y, (s & 1) ? FX_SPARK_A : fx2, (s & 1) ? OBANK_FX_A : OBANK_FX_B);
            }
            fx_spr(dx, dy - 10, fx, OBANK_FX_A);
        }
        if (t >= 12 && t < 44) {
            anim.mon_dx[foe] = (t & 2) ? 1 : -1;
            anim.tint_amount = 8;
            if ((t + 1) & 2) fx_spr(dx + tri_sin(t * 22) / 3, dy + tri_sin(t * 22 + 64) / 4, fx2, OBANK_FX_A);
        }
        break;
    }
    case AK_DANCE: {
        /* graceful twirling ritual dance + spinning FXDB_SIGIL floor + rising scale helix + surge */
        anim_sfx_at(4, SFX_BUFF_SURGE);
        anim_sfx_at(24, SFX_VORTEX);
        anim_sfx_at(44, SFX_SPARKLE);
        anim.tint_side = side;
        anim.mon_dx[side] = soft_sin(t * 8) / 8;
        anim.mon_dy[side] = -absi(soft_sin(t * 16)) / 14;
        if (t >= 16 && t < 40) {
            int c = a3_cos((t - 16) * 256 / 24);
            if (c > -48 && c < 48) c = c < 0 ? -48 : 48;
            anim.scale_x[side] = c;
        }
        dyn_ring3(ax, 0, az, 24, FXDB_SIGIL, OBANK_FX_B, t * 6, 1);
        for (int i = 0; i < n; i++) {
            int pt = (t + i * 8) % 40;
            if (t > 52 && pt < 12) continue;
            int a = pt * 14 + i * 256 / n;
            int r = 34 - pt / 2;
            fx3(ax + (a3_cos(a) * r >> 8), 2 + pt * 2, az + (a3_sin(a) * r >> 8), fx, (i & 1) ? OBANK_FX_B : OBANK_FX_A,
                256, a, side);
        }
        if (t > 40 && (t & 4)) fx_spr(sx, sy - 26, fx2, OBANK_FX_B);
        if (t >= 44 && t < 56) big_draw(sx, sy - 6, FXB_FLARE, OBANK_FX_B, 140 + (t - 44) * 16, 140 + (t - 44) * 16, t * 6, 0, ATTR0_BLEND);
        anim.tint_amount = 5 + tri_sin(t * 8) / 16;
        self_pulse_when(44);
        break;
    }
    /* ---------------- pseudo-3D kinds ---------------- */
    case AK_VOLLEY: {
        /* spread of spinning shots on arcs with shadows & bouncing ricochets */
        int travel = 16, gap = 4, windup = 5;
        anim_sfx_at(1, SFX_WINDUP);
        if (t < windup) anim.scale_y[side] = 256 + t * 6;
        for (int i = 0; i < n; i++) {
            int s0 = windup + i * gap;
            int pt = t - s0;
            anim_sfx_at(s0, i == 0 ? SFX_LAUNCH : SFX_MULTI_TICK);
            if (pt < 0) continue;
            int seed = anim.variant * 3 + i;
            int jx = (seed * 11) % 21 - 10, jz = (seed * 7) % 17 - 8, jy = (seed * 5) % 13 - 6;
            if (pt < travel) {
                int k = pt * 256 / travel, x, y, z;
                pair_w3_path(side, foe, k, 34 + (seed % 3) * 14, &x, &y, &z);
                x += (jx * k) >> 8;
                z += ((jz - 10) * k) >> 8;
                y += (jy * k) >> 8;
                fx3(x, y, z, fx_frame(fx, fx2, pt), OBANK_FX_A, 272, pt * 22 * ((seed & 1) ? 1 : -1), -1);
                shadow3(x, z, 190, y);
                if (fx == FX_RIVET && (pt & 1)) p3_add(x, y, z, 0, 2, 0, fx2, OBANK_FX_B, 6, 0, 0, P3_SHRINK);
            } else if (pt == travel) {
                int px, py;
                w3_proj(bx + jx, bh + jy, bz - 10, &px, &py);
                impact_when(s0 + travel, i == n - 1 ? st : 0, px, py);
                p3_add(bx + jx, bh + jy, bz - 12, -ux / 14 + (jx << 1), 26, -uz / 14 - 10, fx, OBANK_FX_A, 34, 4,
                       (seed & 1) ? 18 : -18, P3_BOUNCE | P3_SHADOW);
            } else if (pt < travel + 7) {
                fx_spr_aff(dx + jx, dy - jy, FX_IMPACT_SMALL, OBANK_FX_HIT, 320 - (pt - travel) * 30, pt * 16);
                ring3(bx, 0, bz, 4 + (pt - travel) * 3, FXB_WAVE, OBANK_FX_B, 0, 1);
            }
        }
        break;
    }
    case AK_LOB: {
        /* heavy wobbling blob lobbed high -> huge crown splash + bouncing globs + sizzle */
        int travel = 26, t0 = 6;
        anim_sfx_at(1, SFX_WINDUP);
        anim_sfx_at(t0, SFX_THROW);
        if (t < t0) {
            anim.scale_x[side] = 256 + t * 6;
            anim.scale_y[side] = 256 - t * 5;
        } else if (t < t0 + 6) {
            anim.mon_dy[side] = -(t0 + 6 - t);
        }
        int pt = t - t0;
        if (pt >= 0 && pt < travel) {
            int k = pt * 256 / travel, x, y, z;
            pair_w3_path(side, foe, k, 64, &x, &y, &z);
            int wob = a3_sin(pt * 28) >> 3;
            fx3t(x, y, z, fx, OBANK_FX_A, 320 + wob, 320 - wob, pt * 6, -1);
            if (pt & 1) p3_add(x, y, z, 0, 0, 0, fx2 == FX_SPLAT ? FX_GLOB : fx2, OBANK_FX_B, 7, 0, 0, P3_SHRINK);
            shadow3(x, z, 300, y);
        }
        if (impact_when(t0 + travel, st, dx, dy)) {
            a3_sfx_cue(anim.type == T_VENOM ? SFX_SIZZLE : SFX_SPLASH);
            burst3(foe, 0, bh - 10, -8, 9, 32, 28, FX_GLOB, OBANK_FX_A, 30, 4, P3_BOUNCE);
            feel.zoom = 14;
        }
        int it = pt - travel;
        if (it >= 0 && it < 20) {
            fx3_at(foe, 0, 4, -8, FX_SPLASH, OBANK_FX_A, 320 + it * 14, 0);
            ring3(bx, 0, bz, 8 + it * 2, FXB_WAVE, OBANK_FX_B, 0, 1);
            if (it < 10) fx_spr_aff(dx, dy, fx2, OBANK_FX_A, 272 + it * 24, 0);
            anim.scale_x[foe] = 256 + (20 - it) * 3;
            anim.scale_y[foe] = 256 - (20 - it) * 3;
        }
        if (it >= 8 && it < 30 && (it & 3) == 0)
            p3_add(bx + fx_rand(30) - 15, bh + 10, bz - 10, 0, 0, 0, FX_DROP, OBANK_FX_B, 16, 3, 0, 0);
        if (it >= 0 && it < 30) anim.tint_amount = 7;
        anim.bg_amount = big && t > 10 && t < anim.dur - 6 ? tint_amt : 0;
        break;
    }
    case AK_LANCE: {
        /* rifling supersonic darts piercing clean through the foe with flash flares */
        int travel = 11, gap = 6, windup = 5;
        anim_sfx_at(1, SFX_WINDUP);
        if (t < windup) anim.mon_dx[side] = -dir * t;
        int head = a3_atan2(dy - sy, dx - sx);
        for (int i = 0; i < n; i++) {
            int s0 = windup + i * gap;
            int pt = t - s0;
            anim_sfx_at(s0, i == 0 ? SFX_LAUNCH : SFX_STING);
            if (pt < 0 || pt >= travel + 10) continue;
            int jy = (i & 1) ? 6 : -4, jl = (i * 5) % 11 - 5;
            int k = pt * 256 / travel, x, y, z;
            pair_w3_path(side, foe, k, 0, &x, &y, &z);
            x -= jl * uz / 169;
            z += jl * ux / 169;
            y += jy;
            fx3t(x, y, z, fx, OBANK_FX_A, 320, tumble(pt * 48, 88), head, k > 280 ? foe : -1);
            if (pt < travel && (pt & 1)) p3_add(x, y, z, 0, 1, 0, fx2, OBANK_FX_B, 12, 0, 12, P3_SHRINK);
            if (pt == travel) {
                int px, py;
                w3_proj(x, y, z, &px, &py);
                impact_when(s0 + travel, i == n - 1 ? st : 0, px, py);
                burst3(foe, 0, bh + jy, -4, 5, 22, 10, fx2, OBANK_FX_B, 12, 2, P3_SHRINK);
            }
            if (pt >= travel && pt < travel + 6) {
                big_draw(dx, dy + jy / 2, FXB_FLARE, OBANK_FX_HIT, 224 - (pt - travel) * 30, 224 - (pt - travel) * 30,
                         head, 0, 0);
                ring3(bx, 0, bz, 6 + (pt - travel) * 3, FXB_WAVE, OBANK_FX_B, 0, 1);
            }
        }
        if ((fx == FX_SHARD || fx == FX_CRYSTAL) && t > 14) anim.tint_amount = t < 40 ? 7 : 0;
        break;
    }
    case AK_BUBBLES: {
        /* iridescent bubbles drift over front & back -> popping bubble chorus */
        anim_sfx_at(2, SFX_BUBBLE);
        anim_sfx_every(30, 48, 5, SFX_MULTI_TICK);
        for (int i = 0; i < n + 4; i++) {
            int pt = t - 2 - i * 3;
            if (pt < 0) continue;
            int pop = 30 + (i * 5) % 12;
            int x, y, z;
            if (pt < 22) {
                pair_w3_path(side, foe, ease_out(pt, 22), 20 + (i & 3) * 10, &x, &y, &z);
            } else {
                x = bx, y = bh, z = bz;
            }
            int a = i * 67 + pt * 6;
            int spread = pt < 22 ? pt : 22;
            x += (a3_cos(a) * spread) >> 8;
            z += (a3_sin(a * 2 + i) * spread) >> 8;
            y += (a3_sin(pt * 10 + i * 40) * 6 >> 8) + ((i * 7) % 13 - 6) * spread / 22;
            if (pt < pop) {
                int w = a3_sin(pt * 16 + i * 30) >> 4;
                fx3t(x, y, z, (i & 3) == 3 ? fx2 : fx, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 224 + w + (i & 3) * 16,
                     224 - w + (i & 3) * 16, 0, foe);
            } else if (pt < pop + 6) {
                fx3(x, y, z, FX_RING, OBANK_FX_B, 200 + (pt - pop) * 40, 0, foe);
                if (pt == pop) {
                    int px, py;
                    w3_proj(x, y, z, &px, &py);
                    if (i < n) impact_when(t, i == n - 1 ? st : 0, px, py);
                    p3_add(x, y, z, fx_rand(20) - 10, 12, fx_rand(20) - 10, FX_DROP, OBANK_FX_B, 12, 3, 0, P3_SHRINK);
                }
            }
        }
        if (t > 30) anim.tint_amount = (t & 4) ? 6 : 3;
        break;
    }
    case AK_FIRESTORM: {
        /* double ember helix + spinning fire vortex -> towering 32x32 FXDB_PILLAR inferno */
        int self = move_is_self_status(&MOVES[anim.move]);
        int tgt = self ? side : foe;
        int tx3 = self ? ax : bx, tz3 = self ? az : bz;
        int tdx = self ? sx : dx, tdy = self ? sy : dy;
        anim_sfx_at(2, SFX_VORTEX);
        anim_sfx_at(22, SFX_FIRE);
        anim_sfx_at(34, self ? SFX_BUFF_SURGE : SFX_ERUPT);
        int k = t < 12 ? t * 21 : t > 60 ? (72 - t) * 21 : 256;
        if (k > 0) ring3(tx3, 0, tz3, (k * 26) >> 8, FXB_VORTEX, OBANK_FX_A, t * 12, 1);
        for (int i = 0; i < n + 4; i++) {
            int pt = (t * 3 + (i >> 1) * 11) & 63;
            if (t > 58 && pt < 20) continue;
            int a = t * 8 + pt * 7 + (i & 1) * 128;
            int r = 12 + pt / 3;
            int f = (i & 2) ? FX_EMBER : fx_frame(fx, fx2, t + i);
            fx3(tx3 + (a3_cos(a) * r >> 8), pt, tz3 + (a3_sin(a) * r >> 8), f, (i & 1) ? OBANK_FX_B : OBANK_FX_A,
                224 - pt, 0, tgt);
        }
        if (t >= 34 && t < 58) {
            int h = ease_out(t - 34, 8) * 104 >> 8;
            for (int y = side_gy(tgt) - 12; y > side_gy(tgt) - 12 - h; y -= 26)
                dyn_big_draw(tdx + (a3_sin(t * 20 + y * 3) >> 6), y, FXDB_PILLAR, OBANK_FX_A,
                             280 + ((t & 2) ? 32 : 0), 256, 0, 0, t > 50 ? ATTR0_BLEND : 0);
            for (int y = 0; y < h; y += 16)
                fx3(tx3 + (a3_sin(t * 20 + y * 5) >> 6), y, tz3 - 6, fx_frame(fx, fx2, t + y / 16),
                    (y / 16) & 1 ? OBANK_FX_B : OBANK_FX_A, 320, 0, -1);
            anim.bright = t < 38 ? 6 : 0;
        }
        if (t >= 40 && t < 64 && (t & 1))
            p3_add(tx3 + fx_rand(50) - 25, 90, tz3 + fx_rand(40) - 20, fx_rand(10) - 5, -6, 0, FX_EMBER, OBANK_FX_B,
                   24, 1, 0, P3_BOUNCE | P3_SHRINK);
        if (self) {
            anim.tint_side = side;
            anim.tint_amount = t > 20 && t < 64 ? 9 : 0;
            self_pulse_when(36);
        } else {
            impact_when(24, 0, tdx, tdy);
            if (impact_when(36, st, tdx, tdy)) feel.zoom = 16;
            anim.tint_amount = t > 20 && t < 64 ? 9 : 0;
        }
        anim.bg_amount = t < 68 ? tint_amt + 2 : 0;
        if (t > 8 && t < 64) anim.wobble = 2;
        break;
    }
    case AK_WHIRLPOOL: {
        /* roaring maelstrom pulls foe down spinning faster -> bursting spout of spray */
        anim_sfx_at(4, SFX_VORTEX);
        anim_sfx_at(28, SFX_SURF_WAVE);
        anim_sfx_at(56, SFX_ERUPT);
        int wl = 16;
        int grow = t < 14 ? t * 18 : t > 58 ? (70 - t) * 20 : 256;
        if (grow > 0) {
            int spin = -(t * t) / 6;
            ring3(bx, wl, bz, (grow * 30) >> 8, FXB_VORTEX, OBANK_FX_A, spin, 0);
            ring3(bx, wl + 1, bz, (grow * 16) >> 8, FXB_VORTEX, OBANK_FX_B, spin * 2 + 40, 0);
        }
        if (t >= 10 && t < 56)
            for (int i = 0; i < n + 2; i++) {
                int a = -t * (8 + t / 8) + i * 256 / (n + 2);
                int r = 34 - ((t - 10) >> 2);
                fx3t(bx + (a3_cos(a) * r >> 8), wl + 2 + ((i * 7) & 7), bz + (a3_sin(a) * r >> 8),
                     (i & 1) ? fx2 : FX_SWIRL, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 256, 200, a + 64, foe);
            }
        if (t >= 16 && t < 56) {
            int c = a3_cos((t - 16) * (8 + (t - 16) / 3));
            anim.scale_x[foe] = absi(c) < 40 ? (c < 0 ? -40 : 40) : c;
            anim.mon_dy[foe] = (t - 16) * 10 / 40;
            if ((t & 3) == 0) p3_add(bx + fx_rand(30) - 15, wl, bz + fx_rand(20) - 10, 0, 12, 0, FX_BUBBLE, OBANK_FX_B,
                                     14, 0, 0, P3_SHRINK);
            anim.wobble = 2;
        }
        if (impact_when(56, st, dx, dy)) {
            feel.zoom = 14;
            burst3(foe, 0, 8, 0, 9, 34, 30, FX_DROP, OBANK_FX_A, 26, 4, P3_BOUNCE);
        }
        if (t >= 56 && t < 66) fx3_at(foe, 0, 2, -6, FX_SPLASH, OBANK_FX_A, 336 + (t - 56) * 20, 0);
        impact_when(30, 0, dx, dy);
        anim.tint_amount = t > 16 && t < 60 ? 6 : 0;
        anim.bg_amount = t > 6 && t < 66 ? tint_amt : 0;
        break;
    }
    case AK_CRESCENT: {
        /* twin curving crescent energy blades crossing in an X + gleaming 32x32 slash burst */
        int travel = 18;
        anim_sfx_at(4, SFX_WIND);
        for (int i = 0; i < n; i++) {
            int s0 = 6 + i * 4;
            int pt = t - s0;
            anim_sfx_at(s0, SFX_SLASH);
            if (pt < 0 || pt >= travel + 9) continue;
            int side_k = (i & 1) ? -1 : 1;
            if (pt < travel) {
                int k = pt * 256 / travel, x, y, z;
                pair_w3_path(side, foe, k, 10, &x, &y, &z);
                int bow = a3_sin(k / 2) * 46 >> 8;
                x -= side_k * bow * uz / 169;
                z += side_k * bow * ux / 169;
                y += side_k * (a3_sin(k / 2) * 14 >> 8);
                int spin = pt * 28 * side_k;
                fx3t(x, y, z, fx, OBANK_FX_A, 400, 256 + (a3_sin(pt * 12) >> 3), spin, -1);
                if (pt > 1) {
                    int x2, y2, z2;
                    pair_w3_path(side, foe, k - 24 < 0 ? 0 : k - 24, 10, &x2, &y2, &z2);
                    fx3t(x2 - side_k * bow * uz / 169, y2, z2 + side_k * bow * ux / 169, fx, OBANK_FX_B, 320, 200,
                         spin - 28 * side_k, -1);
                }
            } else {
                int it = pt - travel;
                if (it == 0) {
                    int px, py;
                    w3_proj(bx, bh, bz - 10, &px, &py);
                    impact_when(t, i == n - 1 ? st : 0, px, py);
                    if (fx2 == FX_FEATHER || fx2 == FX_LEAF_A || fx2 == FX_PETAL)
                        burst3(foe, 0, bh + 8, -6, 5, 16, 12, fx2, OBANK_FX_B, 34, 1, P3_TUMBLE);
                }
                dyn_big_draw(dx, dy, FXDB_SWORD, OBANK_FX_HIT, side_k * (260 - it * 16), 260 - it * 16, side_k * 20, 0,
                             ATTR0_BLEND);
                fx_spr_aff2(dx, dy, FX_SLASH, OBANK_FX_HIT, side_k * (320 - it * 20), 320 - it * 20, 0);
            }
        }
        if (anim.type == T_GALE && t > 6 && t < 30 && (t & 3) == 0)
            p3_add(ax + (ux >> 3), ah + 6 + (t & 12), az + (uz >> 3), ux * 16 / 14, 0, uz * 16 / 14, FX_WIND, OBANK_FX_B, 12,
                   0, 0, P3_SHRINK);
        break;
    }
    case AK_SHIELD: {
        /* armor plates fly in and lock around translucent 32x32 FXDB_SHIELD dome + glint */
        anim_sfx_at(2, SFX_SHIELD);
        anim_sfx_at(24, SFX_COUNTER_GLINT);
        static const s8 DOME[9][3] = {
            { 0, 3, 0 }, { 16, 3, 0 }, { 32, 3, 0 }, { 48, 3, 0 },
            { 8, 9, 1 }, { 24, 9, 1 }, { 40, 9, 1 }, { 56, 9, 1 }, { 0, 16, 1 },
        };
        int squat = t < 8 ? t : t < 40 ? 8 : 48 - t;
        if (squat < 0) squat = 0;
        anim.scale_x[side] = 256 + squat * 3;
        anim.scale_y[side] = 256 - squat * 3;
        anim.tint_side = side;
        ring3(ax, 0, az, 30, FXB_RING, OBANK_FX_B, t * 2, 1);
        if (t >= 10 && t < 50)
            dyn_big_draw(sx, sy - 4, FXDB_SHIELD, OBANK_FX_A, 320 + (t & 8 ? 16 : 0), 320 + (t & 8 ? 16 : 0), 0, 0,
                         ATTR0_BLEND);
        for (int i = 0; i < 9; i++) {
            int in = t - i * 2;
            if (in < 0) continue;
            int k = in < 14 ? ease_out(in, 14) : 256;
            int a = DOME[i][0] * 4 + (t >> 1), e = DOME[i][1] * 4;
            int r = 36 + ((256 - k) * 60 >> 8);
            int ce = a3_cos(e) * r >> 8;
            int x = ax + (a3_cos(a) * ce >> 8), z = az + (a3_sin(a) * ce >> 8), y = 4 + (a3_sin(e) * r * 3 >> 10);
            if (t > 50 && ((t + i) & 1)) continue;
            int glint = t >= 24 && t < 36 && ((t - 24) >> 1) == (i & 7);
            fx3t(x, y, z, DOME[i][2] ? fx : FX_HEX, glint ? OBANK_FX_HIT : (i & 1) ? OBANK_FX_B : OBANK_FX_A,
                 tumble(a + 64, 96), 256 + (k < 256 ? 0 : (t & 8 ? 16 : 0)), (256 - k) >> 1, side);
        }
        if (t >= 24 && t < 36) fx_spr_aff(sx - 24 + (t - 24) * 4, sy - 16 + (t - 24), FX_SPARKLE, OBANK_FX_HIT, 340, t * 10);
        anim.tint_amount = squat;
        self_pulse_when(14);
        break;
    }
    case AK_GYRE: {
        /* triple gyroscope orbits spinning round target -> collapse flare */
        int self = move_is_self_status(&MOVES[anim.move]);
        anim_sfx_at(2, SFX_VORTEX);
        anim_sfx_at(46, self ? SFX_BUFF_SURGE : SFX_EXPLODE);
        int tgt = self ? side : foe;
        int cx = pair_w3_side_x(tgt), cz = pair_w3_side_z(tgt), ch = pair_w3_side_h(tgt);
        int r = t < 10 ? 10 + t * 2 : t < 46 ? 30 : 30 - (t - 46) * 2;
        if (r < 0) r = 0;
        int spin = t * 3;
        if (t < 52) dyn_ring3(cx, 0, cz, 12 + r / 2, FXDB_SIGIL, OBANK_FX_B, spin * 2, 1);
        for (int ring = 0; ring < 3; ring++) {
            int tilt = ring * 85 + spin;
            int ct = a3_cos(tilt), stl = a3_sin(tilt);
            int lean = ring == 0 ? 0 : ring == 1 ? 44 : -44;
            for (int i = 0; i < n; i++) {
                int a = t * (10 + ring * 3) + i * 256 / n + ring * 40;
                int u = a3_cos(a) * r >> 8, v = a3_sin(a) * r >> 8;
                int hz = v * a3_cos(lean) >> 8, hy = v * a3_sin(lean) >> 8;
                int x = cx + ((u * ct - hz * stl) >> 8), z = cz + ((u * stl + hz * ct) >> 8);
                fx3(x, ch + hy, z, (ring == 1) ? fx2 : fx, ring == 2 ? OBANK_FX_B : OBANK_FX_A, 200, a, tgt);
            }
        }
        if (t >= 46 && t < 58) big_draw(side_cx(tgt), side_cy(tgt), FXB_FLARE, OBANK_FX_A, 144 + (t - 46) * 24,
                                        144 + (t - 46) * 24, t * 5, 0, 0);
        if (self) {
            anim.tint_side = side;
            anim.tint_amount = 5 + tri_sin(t * 8) / 16;
            self_pulse_when(46);
        } else {
            impact_when(46, st, dx, dy);
            anim.tint_amount = t > 12 ? 6 : 0;
            if (fx == FX_SPARK_B || fx2 == FX_SPARK_B) anim.mon_dx[foe] = t > 20 && t < 56 ? ((t & 2) ? 1 : -1) : 0;
        }
        anim.bg_amount = t < anim.dur - 4 ? tint_amt : 0;
        break;
    }
    case AK_IMPLODE: {
        /* dark singularity orb swallows surroundings with gravity pull -> negative flash rupture */
        anim.bg_color = RGB15(2, 1, 6);
        anim.bg_amount = t < 60 ? (t < 10 ? t : 12) : 0;
        anim_sfx_at(2, SFX_CHARGE);
        anim_sfx_at(12, SFX_LAUNCH);
        anim_sfx_at(26, SFX_GRAVITY);
        anim_sfx_at(50, SFX_EXPLODE);
        int x, y, z;
        if (t < 12) {
            pair_w3_path(side, foe, 0, 0, &x, &y, &z);
            fx3(x + (ux >> 3), y + 10, z + (uz >> 3), fx, OBANK_FX_A, 96 + t * 18, t * 8, -1);
        } else if (t < 26) {
            pair_w3_path(side, foe, (t - 12) * 256 / 14, 40, &x, &y, &z);
            fx3(x, y + 10 - (t - 12) * 10 / 14, z, fx, OBANK_FX_A, 304, t * 8, -1);
        } else if (t < 50) {
            int shrink = t < 40 ? 336 : 336 - (t - 40) * 30;
            fx3(bx, bh, bz - 14, fx, OBANK_FX_A, shrink, t * 12, -1);
            dyn_ring3(bx, 0, bz, 28 - (t - 26), FXDB_SIGIL, OBANK_FX_B, -t * 10, 1);
            for (int i = 0; i < 10; i++) {
                int pt = (t * 3 + i * 13) % 40;
                int rr = 60 - pt * 60 / 40;
                int a = i * 26 + pt * 12, e = (i * 29) % 96 - 48;
                int ce = a3_cos(e) * rr >> 8;
                fx3t(bx + (a3_cos(a) * ce >> 8), bh + (a3_sin(e) * rr >> 8), bz - 14 + (a3_sin(a) * ce >> 8),
                     (i & 1) ? fx2 : FX_EMBER, OBANK_FX_B, 200 + rr, 128 + rr, a + 64, foe);
            }
            anim.scale_x[foe] = 256 - (t - 26);
            anim.mon_dx[foe] = (t & 2) ? 1 : -1;
            a3_cam_zoom = 256 + (t < 44 ? (t - 26) : (50 - t) * 3);
        }
        impact_when(30, 0, dx, dy);
        if (impact_when(50, st, dx, dy)) {
            burst3(foe, 0, bh, -10, 9, 36, 12, FX_EMBER, OBANK_FX_B, 16, 1, P3_SHRINK);
            feel.zoom = 20;
        }
        if (t >= 50 && t < 64) {
            big_draw(dx, dy, FXB_FLARE, OBANK_FX_B, 144 + (t - 50) * 26, 144 + (t - 50) * 26, t * 6, 0, 0);
            ring3(bx, 0, bz, (t - 50) * 3, FXB_WAVE, OBANK_FX_A, 0, 1);
            anim.bright = t < 54 ? -8 : 0;
        }
        if (t > 26) anim.tint_amount = 8;
        break;
    }
    case AK_SPRAY: {
        /* ballistic cone of specks -> splatter / bounce + sizzling acid cloud */
        anim_sfx_at(2, SFX_WINDUP);
        anim_sfx_at(8, SFX_LAUNCH);
        anim_sfx_at(26, fx2 == FX_STEAM ? SFX_SIZZLE : SFX_SPLASH);
        if (t < 8) anim.mon_dx[side] = -dir * t / 2, anim.scale_y[side] = 256 + t * 4;
        else if (t < 14) anim.mon_dx[side] = dir * 5;
        if (t >= 8 && t < 22 && !(t & 1)) {
            int T = 18, g = 4;
            for (int k = 0; k < 2; k++) {
                int tx = bx + fx_rand(36) - 18, tz = bz + fx_rand(30) - 18, ty = bh + fx_rand(30) - 15;
                int vx = (tx - ax - dir * 10) * 16 / T, vz = (tz - az) * 16 / T;
                int vy = ((ty - ah) * 16 + g * T * T / 2) / T;
                p3_add(ax + dir * 10, ah, az, vx, vy, vz, (k & 1) ? fx2 : fx, (k & 1) ? OBANK_FX_B : OBANK_FX_A, T + 10, g,
                       14, P3_BOUNCE);
            }
        }
        impact_when(26, 0, dx, dy);
        impact_when(34, st, dx, dy);
        if (t >= 26 && t < 50) {
            if (fx2 == FX_STEAM) fx_spr_aff(dx + ((t & 4) ? 3 : -3), dy - (t - 26), FX_STEAM, OBANK_FX_B, 208 + (t - 26) * 8, 0);
            if (fx == FX_DUST && t < 44) orbit3(foe, bh + 10, 20, 30, t * 12, 3, FX_DUST, FX_PEBBLE, 224, 0);
            ring3(bx, 0, bz, 8 + (t - 26), FXB_WAVE, OBANK_FX_A, 0, 1);
            anim.tint_amount = 6;
            anim.mon_dx[foe] = (t & 4) ? 1 : -1;
        }
        break;
    }
    case AK_BLIZZARD: {
        /* multi-depth howling snow sheets -> whirling frost gale + icy shatter */
        anim.bg_amount = t < 60 ? (t < 10 ? t : 10) : 0;
        anim_sfx_at(2, SFX_WIND);
        anim_sfx_at(22, SFX_ICE);
        anim_sfx_at(44, SFX_SHATTER);
        a3_cam_x = t < 56 ? a3_sin(t * 4) >> 6 : 0;
        for (int i = 0; i < 16; i++) {
            int pt = (t * 2 + i * 23) & 63;
            if (t < 6 && pt > t * 6) continue;
            if (t > 56 && pt < 30) continue;
            int z = 160 + ((i * 37) & 255);
            int x = dir > 0 ? -150 + pt * 5 : 150 - pt * 5;
            int y = 10 + ((i * 17) & 63) + (a3_sin(pt * 10 + i * 30) >> 5);
            fx3t(x, y, z, (i % 3) ? fx : fx2, (i & 1) ? OBANK_FX_B : OBANK_FX_A, tumble(pt * 12 + i * 40, 64), 256,
                 pt * 4, z > (az + bz) / 2 ? foe : side);
        }
        if (t > 20 && t < 60) {
            orbit3(foe, bh - 10 + ((t - 20) >> 2), 26, 40, t * 14, 5, fx, fx2, 212, 1);
            ring3(bx, 0, bz, 10 + ((t - 20) >> 1), FXB_RING, OBANK_FX_B, -t * 5, 1);
        }
        impact_when(28, 0, dx, dy);
        if (impact_when(44, st, dx, dy)) burst3(foe, 0, bh, -6, 6, 26, 16, FX_CRYSTAL, OBANK_FX_B, 18, 3, P3_BOUNCE);
        anim.tint_amount = t > 28 ? 8 : 0;
        break;
    }
    case AK_SPIN: {
        /* high-speed whirling spin-up + vortex -> drilling lunge -> bursting splash */
        anim_sfx_at(2, SFX_VORTEX);
        anim_sfx_at(16, SFX_TELEPORT_ZIP);
        anim_sfx_at(24, SFX_SURF_WAVE);
        int l = t < 16 ? 0 : t < 24 ? 44 * ease_in(t - 16, 8) / 256 : t < 32 ? 44 : 44 - 44 * ease_out(t - 32, 14) / 256;
        anim.mon_dx[side] = dir * l;
        anim.mon_dy[side] = -dir * l / 3;
        anim.afterimage = t >= 16 && t < 28;
        int spinning = t < 34;
        if (spinning) {
            int c = a3_cos(t * (6 + t / 2));
            anim.scale_x[side] = absi(c) < 40 ? (c < 0 ? -40 : 40) : c;
        }
        int wk = l * 256 / 64;
        int cx = ax + ((ux * wk) >> 8), cz = az + ((uz * wk) >> 8);
        if (t < 40) {
            for (int i = 0; i < 6; i++) {
                int a = t * 20 + i * 43;
                fx3(cx + (a3_cos(a) * 30 >> 8), ah - 12 + ((i & 1) ? 10 : 0) + (a3_sin(a * 2) >> 6),
                    cz + (a3_sin(a) * 24 >> 8), (i & 1) ? fx2 : fx, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 232, a + 64,
                    cz > (az + bz) / 2 ? foe : side);
            }
            ring3(cx, 0, cz, 24, FXB_VORTEX, OBANK_FX_B, -t * 16, 1);
        }
        if (impact_when(24, st + 1, dx - dir * 8, dy)) {
            burst3(foe, 0, bh, -10, 9, 34, 26, FX_DROP, OBANK_FX_A, 22, 4, P3_BOUNCE);
            feel.zoom = 16;
        }
        if (t >= 24 && t < 36) ring3(bx, 0, bz, 8 + (t - 24) * 3, FXB_WAVE, OBANK_FX_A, 0, 1);
        anim.bg_amount = t > 8 && t < 44 ? tint_amt : 0;
        break;
    }
    case AK_CYCLONE: {
        /* towering 32x32 FXDB_TORNADO funnel crossing the arena + swirling gusts */
        int self = MOVES[anim.move].cat == CAT_STATUS;
        anim_sfx_at(2, SFX_WIND);
        anim_sfx_at(22, SFX_VORTEX);
        int cx, cz, tgt = self ? side : foe;
        if (self || t >= 22) {
            cx = pair_w3_side_x(tgt), cz = pair_w3_side_z(tgt);
        } else {
            int k = ease_in(t, 22);
            cx = ax + ((ux * k) >> 8), cz = az + ((uz * k) >> 8);
        }
        int grow = t < 10 ? t * 26 : t > 50 ? (60 - t) * 26 : 256;
        if (grow > 16) {
            for (int lv = 0; lv < 3; lv++) {
                int sc = ((160 + lv * 56) * grow) >> 8;
                dyn_big3t(cx + (a3_sin(t * 18 + lv * 42) >> 6), 12 + lv * 22, cz, FXDB_TORNADO,
                          (lv & 1) ? OBANK_FX_B : OBANK_FX_A, (t & 4) ? -sc : sc, (224 * grow) >> 8, 0, tgt, ATTR0_BLEND);
            }
        }
        fx_flags = ATTR0_BLEND;
        for (int lv = 0; lv < 4; lv++) {
            int y = 6 + lv * 18;
            int r = ((10 + lv * 8) * grow) >> 8;
            for (int i = 0; i < 3; i++) {
                int a = t * (22 - lv * 2) + i * 85 + lv * 30;
                int f = (lv + i) % 3 == 0 ? fx2 : fx;
                fx3t(cx + (a3_cos(a) * r >> 8), y + (a3_sin(a) >> 6), cz + (a3_sin(a) * r >> 8), f,
                     (lv & 1) ? OBANK_FX_B : OBANK_FX_A, a3_sin(a) > 0 ? -176 - lv * 12 : 176 + lv * 12, 176, a >> 3,
                     tgt);
            }
        }
        fx_flags = 0;
        if (grow > 0) ring3(cx, 0, cz, (grow * 20) >> 8, FXB_VORTEX, OBANK_FX_B, t * 20, 1);
        if (t & 1) p3_add(cx + fx_rand(30) - 15, 2, cz + fx_rand(20) - 10, 0, 6, 0, FX_DUST, OBANK_FX_B, 10, 0, 0, P3_SHRINK);
        if (self) {
            anim.mon_dy[side] = -(grow * 12 >> 8) + (a3_sin(t * 12) >> 7);
            anim.tint_side = side;
            anim.tint_amount = 5;
            self_pulse_when(30);
        } else {
            impact_when(24, 0, dx, dy);
            impact_when(44, st, dx, dy);
            if (t > 22 && t < 50) {
                anim.mon_dy[foe] = -((t - 22) < 8 ? (t - 22) : 8) + (a3_sin(t * 16) >> 7);
                anim.mon_dx[foe] = a3_sin(t * 20) >> 6;
            }
        }
        anim.bg_amount = t < 56 ? tint_amt : 0;
        break;
    }
    case AK_PRISM: {
        /* crystalline prism splits beam into rainbow converging rays -> dazzling flare */
        anim_sfx_at(2, SFX_CHIME_RUNE);
        anim_sfx_at(14, SFX_LASER);
        anim_sfx_at(34, SFX_SHATTER);
        int px0 = sx + dir * 26, py0 = sy - 22;
        if (t < 60) fx_spr_aff2(px0, py0, FX_PRISM, OBANK_FX_HIT, tumble(t * 6, 60), 304, a3_sin(t * 4) >> 5);
        for (int b = 0; b < 2; b++) build_fx_palette(b ? OBANK_FX_B : OBANK_FX_A, hue15(t * 6 + b * 64), hue15(t * 6 + b * 64 + 96));
        if (t >= 8 && t < 50) {
            int head = a3_atan2(py0 - sy, px0 - sx);
            for (int s = 0; s < 2; s++)
                fx_spr_aff2(sx + (px0 - sx) * (s * 2 + 1) / 4, sy + (py0 - sy) * (s * 2 + 1) / 4, FX_BEAM, OBANK_FX_HIT,
                            288, 160, head);
        }
        if (t >= 14 && t < 54) {
            int fan = t < 34 ? 40 - (t - 14) : 20 - (t - 34);
            if (fan < 0) fan = 0;
            int len = t < 24 ? (t - 14) * 26 : 256;
            for (int r = 0; r < 3; r++) {
                int tx = dx + (r - 1) * fan * 2, ty = dy + (r - 1) * fan;
                int head = a3_atan2(ty - py0, tx - px0);
                for (int s = 1; s <= 8; s++) {
                    int k = s * 32;
                    if (k > len) break;
                    int px = px0 + ((tx - px0) * k >> 8), py = py0 + ((ty - py0) * k >> 8);
                    fx_spr_aff2(px, py, FX_BEAM, r == 1 ? OBANK_FX_HIT : (r ? OBANK_FX_B : OBANK_FX_A), 272,
                                176 - s * 8, head);
                }
            }
        }
        if (impact_when(34, st, dx, dy)) feel.zoom = 14;
        if (t >= 34 && t < 54) {
            big_draw(dx, dy, FXB_FLARE, OBANK_FX_A, 208 + ((t & 2) ? 44 : 0), 208 + ((t & 2) ? 44 : 0), t * 6, 0, 0);
            ring3(bx, 0, bz, 8 + ((t - 34) % 10) * 2, FXB_WAVE, OBANK_FX_B, 0, 1);
            anim.tint_amount = 9;
        }
        anim.bg_amount = t > 10 && t < 58 ? tint_amt : 0;
        break;
    }
    /* ---------------- 260-move expansion spectacle kinds ---------------- */
    case AK_CLAW_REND: {
        /* fierce crouching coil -> blazing lunge -> twin giant 32x32 FXDB_CLAW cross-rend -> X detonation */
        anim_sfx_at(1, SFX_WINDUP);
        anim_sfx_at(8, SFX_TELEPORT_ZIP);
        anim_sfx_at(14, SFX_SLASH);
        anim_sfx_at(24, SFX_SLASH);
        anim_sfx_at(34, SFX_EXPLODE);
        int l = lunge(t, 8, 6, 16, 14, 38);
        anim.mon_dx[side] = dir * l;
        anim.mon_dy[side] = -dir * l / 3;
        anim.afterimage = t >= 8 && t < 20;
        if (t < 8) anim.scale_x[side] = 256 + t * 5, anim.scale_y[side] = 256 - t * 5;
        anim.bg_amount = t >= 12 && t < 46 ? tint_amt : 0;
        for (int s = 0; s < 2; s++) {
            int s0 = 14 + s * 10, stt = t - s0;
            if (stt < 0 || stt >= 18) continue;
            int mir = s & 1;
            int k = ease_out(stt < 8 ? stt : 8, 8);
            int sc = 192 + (k * 176 >> 8);
            int ox = mir ? -10 + (k * 20 >> 8) : 10 - (k * 20 >> 8);
            int oy = -10 + (k * 20 >> 8);
            dyn_big_spr(dx + ox, dy + oy, FXDB_CLAW, s ? OBANK_FX_B : OBANK_FX_A,
                        mir ? -sc : sc, sc, mir ? -12 : 12, stt > 8 ? ATTR0_BLEND : 0);
            if (impact_when(s0 + 3, s ? st : 0, dx, dy))
                burst3(foe, 0, bh, -8, 6, 28, 16, fx2, OBANK_FX_B, 16, 2, P3_SHRINK);
        }
        if (t >= 34 && t < 48) {
            int dt = t - 34;
            if (dt < 4) anim.bright = 8;
            if (dt == 0 && !anim_frozen) feel.zoom = 18;
            big_draw(dx, dy, FXB_FLARE, OBANK_FX_HIT, 160 + dt * 24, 160 + dt * 24, dt * 8, 0, 0);
            ring3(bx, 0, bz, 8 + dt * 3, FXB_WAVE, OBANK_FX_A, dt * 10, 1);
            fx_spr_aff(dx, dy, FX_CROSS, OBANK_FX_HIT, 384 - dt * 16, 0);
        }
        if (t >= 16 && t < 44) anim.tint_amount = 8;
        break;
    }
    case AK_SWORD_CLEAVE: {
        /* focused glint -> dimmed arena -> colossal spinning 32x32 FXDB_SWORD arc -> delayed cleave burst */
        anim_sfx_at(2, SFX_COUNTER_GLINT);
        anim_sfx_at(16, SFX_SLASH);
        anim_sfx_at(32, SFX_SHATTER);
        anim.bg_color = RGB15(3, 3, 10);
        anim.bg_amount = t >= 6 && t < 48 ? 10 : 0;
        if (t < 14) {
            anim.mon_dx[side] = -dir * t / 2;
            anim.scale_x[side] = 256 - t * 2;
            anim.scale_y[side] = 256 + t * 2;
            fx_spr_aff(sx + dir * 10, sy - 16, FX_STAR, OBANK_FX_HIT, 128 + t * 18, t * 14);
        } else if (t < 30) {
            int pt = t - 14;
            int k = ease_out(pt, 12);
            anim.mon_dx[side] = dir * (28 - pt);
            anim.afterimage = pt < 8;
            int rot = -48 + (k * 96 >> 8);
            dyn_big_spr(dx + dir * (-16 + (k * 32 >> 8)), dy - 12 + (k * 24 >> 8), FXDB_SWORD, OBANK_FX_A,
                        dir * 384, 384, rot, pt > 10 ? ATTR0_BLEND : 0);
            fx_spr_aff2(dx, dy, FX_SLASH, OBANK_FX_HIT, dir * (240 + k), 224, 0);
            if (pt < 4) anim.bright = 10;
        }
        if (impact_when(18, st, dx, dy)) {
            feel.zoom = 16;
            burst3(foe, 0, bh, -8, 6, 30, 14, fx, OBANK_FX_B, 16, 2, P3_SHRINK);
        }
        if (t >= 30 && t < 48) {
            int dt = t - 30;
            if (dt < 3) anim.bright = 7;
            big_draw(dx, dy, FXB_FLARE, OBANK_FX_B, 160 + dt * 22, 160 + dt * 22, dt * 6, 0, ATTR0_BLEND);
            ring3(bx, 0, bz, 8 + dt * 3, FXB_WAVE, OBANK_FX_A, dt * 12, 1);
            fx_spr_aff2(dx, dy, fx2, OBANK_FX_HIT, 320, 160, 0);
        }
        if (t >= 18 && t < 44) anim.tint_amount = 8;
        break;
    }
    case AK_CRYSTAL_SPIRE: {
        /* ground tremor -> advancing wave of 32x32 FXDB_SPIKE crystal spires -> shattering shard burst */
        anim_sfx_at(2, SFX_QUAKE_RUMBLE);
        anim_sfx_at(14, SFX_ROCK);
        anim_sfx_at(28, SFX_ERUPT);
        anim_sfx_at(44, SFX_SHATTER);
        if (t < 10) {
            anim.scale_y[side] = 256 - (t < 5 ? t * 6 : (10 - t) * 6);
            shake(28, 1);
        }
        /* advancing wave of 3 path spires (vanish cleanly before squashing to a 1px sliver) */
        for (int s = 0; s < 3; s++) {
            int stt = t - 10 - s * 5;
            if (stt < 0 || stt >= 20) continue;
            int x, y, z;
            pair_w3_path(side, foe, (s + 1) * 64, 0, &x, &y, &z);
            int h = stt < 6 ? ease_out(stt, 6) : 256 - (stt - 6) * 18;
            if (h > 56) dyn_big3t(x, (h * 14) >> 8, z, FXDB_SPIKE, OBANK_FX_B, 112 + (h >> 1), (h * 260) >> 8, 0, foe, 0);
        }
        /* erupting ring of towering spires round the foe */
        if (t >= 26 && t < 50) {
            int et = t - 26;
            int h = et < 6 ? ease_out(et, 6) * 380 >> 8 : et < 18 ? 380 : 380 - (et - 18) * 52;
            if (h > 64) {
                for (int i = -1; i <= 1; i++)
                    dyn_big3t(bx + i * 18, (h * 26) >> 8, bz + (i == 0 ? -12 : 8), FXDB_SPIKE,
                              i == 0 ? OBANK_FX_A : OBANK_FX_B, 256, h, i * 10, foe, 0);
            }
            ring3(bx, 0, bz, 8 + et * 2, FXB_WAVE, OBANK_FX_A, et * 6, 1);
            anim.mon_dy[foe] = et < 10 ? -et * 2 : et < 18 ? -20 + (et - 10) * 2 : 0;
        }
        if (impact_when(28, st, dx, dy)) {
            shake(76, 1);
            feel.zoom = 16;
            burst3(foe, 0, 8, 0, 6, 26, 28, fx, OBANK_FX_A, 22, 4, P3_BOUNCE);
        }
        if (t == 44 && !anim_frozen)
            burst3(foe, 0, bh, -6, 10, 34, 22, FX_CRYSTAL, OBANK_FX_B, 20, 4, P3_BOUNCE | P3_TUMBLE);
        if (t >= 44 && t < 56) big_draw(dx, dy, FXB_FLARE, OBANK_FX_HIT, 160 + (t - 44) * 20, 160 + (t - 44) * 20, t * 8, 0, ATTR0_BLEND);
        anim.bg_amount = t >= 12 && t < 56 ? tint_amt : 0;
        if (t >= 28 && t < 52) anim.tint_amount = 8;
        break;
    }
    case AK_MAGMA_ERUPT: {
        /* volcanic red sky + heat shimmer -> ground cracks -> colossal FXDB_PILLAR magma spout + flaming boulders */
        anim.bg_color = RGB15(28, 6, 2);
        anim.bg_amount = t < 64 ? (t < 12 ? t : 11) : 0;
        anim_sfx_at(2, SFX_QUAKE_RUMBLE);
        anim_sfx_at(22, SFX_ERUPT);
        anim_sfx_at(32, SFX_BOULDER);
        anim_sfx_at(44, SFX_FIRE);
        if (t < 22) {
            shake(16 + t, 1);
            ring3(bx, 0, bz, 6 + t, FXB_VORTEX, OBANK_FX_A, -t * 14, 1);
            fx_spr_aff2(dx, side_gy(foe) - 4, FX_CRACK, OBANK_FX_B, 256 + t * 8, 180, 0);
        } else if (t < 58) {
            int et = t - 22;
            int h = ease_out(et < 10 ? et : 10, 10) * 124 >> 8;
            int w = et < 26 ? 336 + ((et & 2) ? 40 : 0) : 336 - (et - 26) * 26;
            if (w > 24)
                for (int y = side_gy(foe) - 10; y > side_gy(foe) - 10 - h; y -= 26)
                    dyn_big_draw(dx + (a3_sin(t * 18 + y) >> 7), y, FXDB_PILLAR,
                                 (y & 32) ? OBANK_FX_B : OBANK_FX_A, w, 288, 0, 0, et > 24 ? ATTR0_BLEND : 0);
            if (et < 24)
                for (int k = -1; k <= 1; k += 2) {
                    int b_y = 14 + ease_out(et, 16) * 76 / 256 - (et > 12 ? (et - 12) * 5 : 0);
                    dyn_big3(bx + k * (14 + et), b_y > 4 ? b_y : 4, bz + k * 6, FXDB_BOULDER, OBANK_FX_A, 192,
                             et * 16 * k, foe);
                }
            ring3(bx, 0, bz, 18 + (et % 12) * 2, FXB_WAVE, OBANK_FX_B, et * 10, 1);
            if ((et & 1))
                p3_add(bx + fx_rand(36) - 18, h, bz + fx_rand(28) - 14, fx_rand(40) - 20, 16 + fx_rand(12),
                       fx_rand(40) - 20, FX_EMBER, OBANK_FX_B, 22, 3, 8, P3_BOUNCE | P3_SHRINK);
            anim.mon_dy[foe] = et < 20 ? -h / 6 : 0;
            anim.wobble = 3;
            anim.tint_amount = 10;
            if (et < 4) anim.bright = 8;
        }
        if (impact_when(24, st + 1, dx, dy)) {
            shake(96, 1);
            feel.zoom = 22;
            burst3(foe, 0, bh, -8, 8, 32, 26, fx2, OBANK_FX_B, 22, 3, P3_BOUNCE);
        }
        break;
    }
    case AK_TSUNAMI: {
        /* H-blank ocean swell -> massive multi-layer 32x32 FXDB_CREST tsunami wall crashing across the arena */
        anim_sfx_at(2, SFX_SURF_WAVE);
        anim_sfx_at(24, SFX_SPLASH);
        anim_sfx_at(38, SFX_EXPLODE);
        anim.bg_amount = t >= 4 && t < 62 ? tint_amt + 2 : 0;
        anim.wobble = t >= 6 && t < 56 ? 3 : 0;
        if (t >= 10 && t < 48) a3_cam_sway(0, a3_sin(t * 10) >> 6);
        int ul = 169;
        int px = -uz * 256 / ul, pz = ux * 256 / ul;
        /* Front wave row crashes in front of foe; rear rows wrap cleanly behind battlers */
        for (int row = 0; row < 3; row++) {
            int k = t * 8 - 44 - row * 30;
            if (k < -60 || k > 340) continue;
            int crest = 22 + (k > 0 && k < 256 ? a3_sin(k / 2) >> 3 : 0);
            int wx = ax + ((ux * k) >> 8), wz = az + ((uz * k) >> 8);
            if (row > 0) a3_back_begin();
            for (int lane = -1; lane <= 1; lane += (row == 0 ? 2 : 1)) {
                int lx = wx + ((px * lane * 20) >> 8), lz = wz + ((pz * lane * 20) >> 8);
                dyn_big3t(lx, crest - row * 5, lz, FXDB_CREST, row == 1 ? OBANK_FX_B : OBANK_FX_A,
                          dir * (352 - row * 36), 336 - row * 32, 0, -1, row == 2 ? ATTR0_BLEND : 0);
            }
            if (row > 0) a3_back_end();
            if ((t & 1) && row == 0)
                p3_add(wx, crest + 10, wz, fx_rand(20) - 10, 14, fx_rand(20) - 10, FX_SPLASH, OBANK_FX_B, 14, 3, 0,
                       P3_SHRINK);
        }
        impact_when(24, 0, dx, dy);
        if (impact_when(38, st + 1, dx, dy)) {
            feel.zoom = 18;
            burst3(foe, 0, bh, -8, 10, 36, 30, FX_DROP, OBANK_FX_B, 26, 4, P3_BOUNCE);
        }
        if (t >= 34 && t < 60) {
            ring3(bx, 0, bz, 12 + (t - 34) * 2, FXB_VORTEX, OBANK_FX_A, -t * 14, 1);
            anim.tint_amount = 8;
            anim.mon_dx[foe] = a3_sin(t * 22) >> 6;
        }
        break;
    }
    case AK_THUNDERSTORM: {
        /* black storm clouds -> 3 staggered 3D lightning bolts -> overcharged central FXDB_PILLAR mega-bolt */
        int self = move_is_self_status(&MOVES[anim.move]);
        int tgt = self ? side : foe;
        int tx3 = self ? ax : bx, tz3 = self ? az : bz, th3 = self ? ah : bh;
        int tdx = self ? sx : dx, tdy = self ? sy : dy;
        anim.bg_color = RGB15(2, 2, 10);
        anim.bg_amount = t < 62 ? 12 : 0;
        anim_sfx_at(2, SFX_CRACKLE);
        static const s8 OFFX[3] = { -26, 24, -12 };
        static const s8 OFFZ[3] = { -12, 10, 14 };
        for (int k = 0; k < 3; k++) {
            int t0 = 10 + k * 10;
            anim_sfx_at(t0, SFX_ZAP);
            if (t >= t0 && t < t0 + 9 && !(t & 2)) {
                int spx, spy;
                w3_proj(tx3 + OFFX[k], th3, tz3 + OFFZ[k], &spx, &spy);
                for (int y = -8; y < spy; y += 16)
                    fx_spr(spx + (((y >> 4) & 1) ? 4 : -4), y, FX_BOLT, (k & 1) ? OBANK_FX_B : OBANK_FX_A);
                ring3(tx3 + OFFX[k], 0, tz3 + OFFZ[k], 6 + (t - t0) * 3, FXB_WAVE, OBANK_FX_A, t * 18, 1);
            }
            if (t >= t0 && t < t0 + 2) anim.bright = 7;
            if (!self && impact_when(t0 + 1, 0, tdx + OFFX[k] / 2, tdy))
                burst3(tgt, OFFX[k], 6, OFFZ[k], 4, 26, 18, FX_SPARK_A, OBANK_FX_B, 12, 4, P3_BOUNCE);
        }
        /* central mega-bolt climax */
        anim_sfx_at(42, self ? SFX_BUFF_SURGE : SFX_THUNDER);
        if (t >= 42 && t < 58) {
            int mt = t - 42;
            if (mt < 2) anim.bright = self ? 6 : 8;
            if (mt < 10 || !(mt & 2)) {
                for (int y = 0; y < tdy + 8; y += 26)
                    dyn_big_draw(tdx, y, FXDB_PILLAR, OBANK_FX_A, 320, 288, 0, 0, mt > 10 ? ATTR0_BLEND : 0);
                for (int y = -4; y < tdy + 4; y += 18)
                    fx_spr(tdx + (((y >> 4) & 1) ? 5 : -5), y, FX_BOLT, OBANK_FX_HIT);
            }
            a3_back_begin();
            big_draw(tdx, tdy, FXB_FLARE, OBANK_FX_HIT, 180 + mt * 18, 180 + mt * 18, mt * 10, 0, ATTR0_BLEND);
            a3_back_end();
            ring3(tx3, 0, tz3, 8 + mt * 3, FXB_WAVE, OBANK_FX_B, mt * 20, 1);
            if (self && battle.pair && side_mon(side ^ 2)->hp > 0)
                ring3(pair_w3_side_x(side ^ 2), 0, pair_w3_side_z(side ^ 2), 8 + mt * 3, FXB_WAVE, OBANK_FX_A,
                      -mt * 18, 1);
        }
        if (self) {
            anim.tint_side = side;
            self_pulse_when(43);
        } else if (impact_when(43, st + 1, tdx, tdy)) {
            shake(96, 0);
            feel.zoom = 20;
            burst3(tgt, 0, th3, -6, 9, 34, 22, fx2, OBANK_FX_B, 16, 3, P3_BOUNCE | P3_SHRINK);
        }
        if (t >= 12 && t < 60) {
            anim.tint_amount = (t & 2) ? 10 : 5;
            if (!self) anim.mon_dx[foe] = (t & 2) ? 2 : -2;
        }
        break;
    }
    case AK_SOLAR_FLARE: {
        /* giant 32x32 FXDB_CROWN sun ignites high above -> searing FXDB_PILLAR solar beam -> golden halo flash */
        anim.bg_color = RGB15(31, 24, 6);
        anim.bg_amount = t < 64 ? (t < 14 ? t : 11) : 0;
        anim_sfx_at(2, SFX_CHARGE);
        anim_sfx_at(24, SFX_BEAM);
        anim_sfx_at(32, SFX_ERUPT);
        int sun_y = 18;
        if (t < 60) {
            int sc = t < 20 ? 112 + ease_out(t, 20) * 260 / 256 : t > 48 ? 372 - (t - 48) * 28 : 372 + ((t & 2) ? 28 : 0);
            if (sc > 24) {
                dyn_big_spr(dx, sun_y, FXDB_CROWN, OBANK_FX_A, sc, sc, t * 4, 0);
                a3_back_begin();
                big_draw(dx, sun_y, FXB_GLOW, OBANK_FX_HIT, sc, sc, 0, 0, ATTR0_BLEND);
                a3_back_end();
            }
        }
        if (t >= 24 && t < 56) {
            int bt = t - 24;
            int h = ease_in(bt < 8 ? bt : 8, 8) * (dy + 16) / 256;
            int w = bt < 22 ? 320 + ((bt & 2) ? 40 : 0) : 320 - (bt - 22) * 28;
            if (w > 24)
                for (int y = sun_y; y < sun_y + h; y += 26)
                    dyn_big_draw(dx, y, FXDB_PILLAR, (y & 32) ? OBANK_FX_B : OBANK_FX_A, w, 288, 0, 0, ATTR0_BLEND);
            if (bt >= 6) {
                dyn_ring3(bx, 0, bz, 26, FXDB_SIGIL, OBANK_FX_B, bt * 8, 1);
                ring3(bx, 0, bz, 8 + (bt % 12) * 3, FXB_WAVE, OBANK_FX_A, 0, 1);
                orbit3(foe, bh + (a3_sin(bt * 12) >> 5), 24, 50, bt * 14, 5, FX_HALO, fx2, 224, 1);
            }
            if (bt >= 6 && bt < 9) anim.bright = 7 - (bt - 6) * 2;
            anim.wobble = 2;
            anim.tint_amount = 11;
        }
        if (impact_when(31, st + 1, dx, dy)) {
            feel.zoom = 18;
            burst3(foe, 0, bh, -6, 8, 30, 22, FX_EMBER, OBANK_FX_B, 20, 1, P3_SHRINK);
        }
        break;
    }
    case AK_ECLIPSE: {
        /* deep twilight -> giant FXDB_SIGIL eclipse behind foe -> tendrils implode -> negative flash rupture */
        anim.bg_color = RGB15(2, 1, 8);
        anim.bg_amount = t < 66 ? (t < 14 ? t : 14) : 0;
        anim_sfx_at(2, SFX_DUSK);
        anim_sfx_at(18, SFX_GRAVITY);
        anim_sfx_at(38, SFX_VORTEX);
        anim_sfx_at(50, SFX_EXPLODE);
        if (t >= 6 && t < 54) {
            int sc = t < 20 ? 160 + (t - 6) * 22 : 468 - (t > 44 ? (t - 44) * 36 : 0);
            dyn_big3t(bx, bh + 18, bz + 16, FXDB_SIGIL, OBANK_FX_A, sc, sc, t * 4, foe, 0);
            fx3(bx, bh + 32, bz - 10, FX_MOON, OBANK_FX_B, 384, 0, foe);
            big_draw(dx, dy - 20, FXB_RING, OBANK_FX_B, sc * 3 / 4, sc * 3 / 4, -t * 6, 0, ATTR0_BLEND);
        }
        if (t >= 18 && t < 50) {
            int r = 50 - (t - 18) * 44 / 32;
            orbit3(foe, bh, r, 60, t * 14, 6, FX_TENDRIL, fx2, 240, 1);
            ring3(bx, 0, bz, 8 + r / 2, FXB_RING, OBANK_FX_B, -t * 10, 1);
            a3_cam_zoom = 256 + (t - 18) / 2;
            anim.scale_x[foe] = 256 - (t - 18);
        }
        if (t >= 48 && t < 54) anim.bright = -12 + (t - 48) * 2;
        if (impact_when(50, st + 1, dx, dy)) {
            feel.zoom = 22;
            shake(88, 0);
            burst3(foe, 0, bh, -8, 10, 34, 16, fx, OBANK_FX_B, 18, 1, P3_SHRINK);
        }
        if (t >= 50 && t < 68) {
            int dt = t - 50;
            big_draw(dx, dy, FXB_FLARE, OBANK_FX_B, 160 + dt * 24, 160 + dt * 24, dt * 7, 0, 0);
            ring3(bx, 0, bz, 8 + dt * 3, FXB_WAVE, OBANK_FX_A, dt * 8, 1);
            anim.tint_amount = 10;
        }
        break;
    }
    case AK_PHANTOM_REAP: {
        /* ghostly phase-out -> mist rises -> looming 32x32 FXDB_SKULL + chains -> giant FXDB_SWORD reap */
        anim.bg_color = RGB15(3, 2, 9);
        anim.bg_amount = t >= 4 && t < 58 ? 11 : 0;
        anim_sfx_at(2, SFX_TELEPORT_ZIP);
        anim_sfx_at(16, SFX_HOLLOW);
        anim_sfx_at(32, SFX_SLASH);
        anim_sfx_at(36, SFX_KNELL);
        if (t < 12) {
            anim.scale_x[side] = 256 - t * 18;
            if (t & 1) fx_spr(sx + fx_rand(20) - 10, sy + fx_rand(20) - 10, FX_WISP, OBANK_FX_B);
        } else if (t < 48) {
            anim.hide[side] = 1;
        } else {
            anim.scale_x[side] = 64 + (t - 48) * 12;
        }
        if (t >= 14 && t < 46) {
            int stt = t - 14;
            int sc = stt < 10 ? 144 + stt * 22 : 364;
            dyn_big3t(bx - dir * 10, bh + 30 + (a3_sin(t * 8) >> 6), bz - 10, FXDB_SKULL, OBANK_FX_A, sc, sc, 0, foe,
                      ATTR0_BLEND);
            orbit3(foe, bh, 28, 50, t * 12, 4, FX_CHAIN, FX_WISP, 224, 1);
            ring3(bx, 0, bz, 22, FXB_VORTEX, OBANK_FX_B, -t * 8, 1);
        }
        if (t >= 30 && t < 44) {
            int rt = t - 30;
            int k = ease_out(rt < 9 ? rt : 9, 9);
            dyn_big_draw(dx - 20 + (k * 40 >> 8), dy - 14 + (k * 28 >> 8), FXDB_SWORD, OBANK_FX_B, 400, 400,
                         -40 + (k * 80 >> 8), 0, rt > 8 ? ATTR0_BLEND : 0);
            if (rt < 3) anim.bright = -8;
        }
        if (impact_when(34, st + 1, dx, dy)) {
            feel.zoom = 18;
            burst3(foe, 0, bh, -8, 8, 30, 18, FX_WISP, OBANK_FX_B, 18, 1, P3_SHRINK);
        }
        if (t >= 34 && t < 50) {
            ring3(bx, 0, bz, 8 + (t - 34) * 3, FXB_WAVE, OBANK_FX_A, 0, 1);
            anim.tint_amount = 10;
        }
        break;
    }
    case AK_VENOM_DELUGE: {
        /* boiling toxic pool -> 3 erupting acid/sludge geysers -> bouncing globs + corrosive steam */
        anim_sfx_at(2, SFX_BUBBLE);
        anim_sfx_at(16, SFX_VENOM);
        anim_sfx_at(26, SFX_SIZZLE);
        anim_sfx_at(42, SFX_SPLASH);
        anim.bg_amount = t >= 6 && t < 58 ? tint_amt : 0;
        if (t < 56) {
            int r = t < 14 ? 8 + t * 2 : 34;
            ring3(bx, 0, bz, r, FXB_VORTEX, OBANK_FX_A, t * 12, 1);
        }
        if (t >= 10 && t < 48 && (t & 2) == 0)
            p3_add(bx + fx_rand(40) - 20, 4, bz + fx_rand(30) - 15, fx_rand(12) - 6, 22 + fx_rand(14),
                   fx_rand(12) - 6, (t & 4) ? FX_BUBBLE : FX_GLOB, (t & 4) ? OBANK_FX_B : OBANK_FX_A, 22, 3, 10,
                   P3_BOUNCE);
        for (int g = 0; g < 3; g++) {
            int g0 = 18 + g * 10, gt = t - g0;
            if (gt < 0 || gt >= 20) continue;
            int ox = (g - 1) * 18;
            int h = ease_out(gt < 8 ? gt : 8, 8) * 76 >> 8;
            if (gt > 12) h = h * (20 - gt) / 8;
            for (int y = 0; y < h; y += 14)
                fx3(bx + ox, y, bz - 4 + (g & 1) * 8, (y / 14 + gt) & 1 ? FX_GLOB : FX_SPLAT,
                    (g & 1) ? OBANK_FX_B : OBANK_FX_A, 272, 0, foe);
            if (impact_when(g0 + 4, g == 2 ? st : 0, dx + ox / 2, dy))
                burst3(foe, ox, bh, -6, 5, 26, 22, fx2, OBANK_FX_B, 20, 4, P3_BOUNCE);
        }
        if (t >= 24 && t < 58) {
            fx_flags = ATTR0_BLEND;
            fx_spr_aff(dx + (a3_sin(t * 14) >> 5), dy - 10 - (t - 24) / 2, FX_STEAM, OBANK_FX_B, 256 + (t - 24) * 6, 0);
            fx_flags = 0;
            anim.tint_amount = 8;
            anim.wobble = 2;
        }
        break;
    }
    case AK_PETAL_STORM: {
        /* swirling diagonal tempest of 3D petals/leaves across every depth -> blooming cyclone burst */
        anim_sfx_at(2, SFX_WIND);
        anim_sfx_at(24, SFX_VORTEX);
        anim_sfx_at(44, SFX_SPARKLE);
        anim.bg_amount = t >= 6 && t < 60 ? tint_amt : 0;
        a3_cam_x = t < 54 ? a3_sin(t * 5) >> 6 : 0;
        for (int i = 0; i < 16; i++) {
            int pt = (t * 2 + i * 19) & 63;
            if (t < 8 && pt > t * 5) continue;
            if (t > 56 && pt < 24) continue;
            int z = 170 + ((i * 41) & 255);
            int x = dir > 0 ? -150 + pt * 5 : 150 - pt * 5;
            int y = 12 + ((i * 19) & 63) + (a3_sin(pt * 12 + i * 24) >> 4);
            fx3t(x, y, z, (i & 1) ? fx2 : fx, (i & 1) ? OBANK_FX_B : OBANK_FX_A, tumble(pt * 14 + i * 32, 64), 256,
                 pt * 8, z > (az + bz) / 2 ? foe : side);
        }
        if (t >= 20 && t < 56) {
            int r = t < 44 ? 32 : 32 + (t - 44) * 3;
            orbit3(foe, bh + (a3_sin(t * 8) >> 5), r, 60, t * 16, 6, fx, fx2, 240, 1);
            ring3(bx, 0, bz, 18, FXB_VORTEX, OBANK_FX_A, t * 14, 1);
        }
        impact_when(28, 0, dx, dy);
        if (impact_when(44, st, dx, dy)) {
            a3_sfx_cue(SFX_SHATTER);
            burst3(foe, 0, bh, -6, 10, 32, 22, FX_PETAL, OBANK_FX_B, 28, 1, P3_TUMBLE);
        }
        if (t >= 44 && t < 58) big_draw(dx, dy, FXB_FLARE, OBANK_FX_B, 144 + (t - 44) * 20, 144 + (t - 44) * 20, t * 6, 0, ATTR0_BLEND);
        break;
    }
    case AK_DRAGON_SURGE: {
        /* roaring coil + species cry + camera zoom -> spiraling 32x32 FXDB_JAW aura rush -> colossal slam */
        int self = move_is_self_status(&MOVES[anim.move]);
        anim_sfx_at(2, SFX_CHARGE);
        anim_sfx_at(22, self ? SFX_BUFF_SURGE : SFX_TELEPORT_ZIP);
        anim_sfx_at(36, self ? SFX_ERUPT : SFX_EXPLODE);
        anim.bg_amount = t >= 4 && t < 62 ? tint_amt + 3 : 0;
        if (t == 10 && !anim_frozen) {
            sfx_play_cry(side_mon(side)->species, CRY_FIERCE);
            a3_sfx_cue(SFX_WYRM);
        }
        if (self) {
            anim.tint_side = side;
            anim.tint_amount = t >= 10 && t < 54 ? 9 : 0;
            anim.scale_x[side] = t < 24 ? 256 - t : 256 + ((t < 42) ? 24 : 0);
            anim.scale_y[side] = t < 24 ? 256 + t * 2 : 256 - ((t < 42) ? 16 : 0);
            if (t < 48) {
                orbit3(side, ah, 28, 50, t * 18, 6, fx, fx2, 240, 1);
                dyn_ring3(ax, 0, az, 16 + (t < 24 ? t / 2 : 12), FXDB_CROWN, OBANK_FX_A, t * 10, 1);
            }
            if (t >= 26 && t < 52) {
                int dt = t - 26;
                dyn_big_draw(sx, sy - 6, FXDB_CROWN, OBANK_FX_B, 144 + dt * 14, 144 + dt * 14, dt * 6, 0, ATTR0_BLEND);
                ring3(ax, 0, az, 8 + (dt % 14) * 2, FXB_WAVE, OBANK_FX_A, -dt * 8, 1);
                if (dt < 4) anim.bright = 8;
            }
            self_pulse_when(28);
            break;
        }
        if (t < 22) {
            anim.scale_x[side] = 256 - t * 2;
            anim.scale_y[side] = 256 + t * 3;
            anim.mon_dx[side] = -dir * t / 2;
            a3_cam_zoom = 256 + t;
            orbit3(side, ah, 30 - t / 2, 50, t * 16, 6, fx, fx2, 240, 1);
            dyn_ring3(ax, 0, az, 12 + t, FXDB_CROWN, OBANK_FX_A, t * 10, 1);
        } else if (t < 40) {
            int pt = t - 22;
            int k = ease_in(pt < 14 ? pt : 14, 14);
            int x, y, z;
            pair_w3_path(side, foe, k, 22, &x, &y, &z);
            anim.mon_dx[side] = (dx - sx) * k / 256;
            anim.mon_dy[side] = (dy - sy) * k / 256;
            anim.afterimage = 1;
            dyn_big3(x, y, z - 10, FXDB_JAW, OBANK_FX_A, 320, dir > 0 ? 64 : 192, -1);
            helix3(foe, x, z, y - 14, y + 18, 22, 0, 256 * 2, t * 22, 6, fx, fx2, 256);
            if (pt & 1) p3_add(x, y, z, 0, 8, 0, FX_EMBER, OBANK_FX_B, 14, 1, 10, P3_SHRINK);
        } else {
            int k = 256 - ease_out(t - 40, 22);
            anim.mon_dx[side] = (dx - sx) * k / 256;
            anim.mon_dy[side] = (dy - sy) * k / 256;
        }
        if (impact_when(36, st + 1, dx, dy)) {
            shake(104, 0);
            feel.zoom = 24;
            burst3(foe, 0, bh, -8, 10, 36, 24, FX_SCALE, OBANK_FX_B, 24, 3, P3_BOUNCE | P3_TUMBLE);
        }
        if (t >= 36 && t < 54) {
            int dt = t - 36;
            if (dt < 4) anim.bright = 10;
            dyn_big_draw(dx, dy, FXDB_CROWN, OBANK_FX_A, 160 + dt * 20, 160 + dt * 20, dt * 6, 0, ATTR0_BLEND);
            ring3(bx, 0, bz, 8 + dt * 3, FXB_WAVE, OBANK_FX_B, 0, 1);
            anim.tint_amount = 10;
        }
        break;
    }
    case AK_GRAVITY_CRUSH: {
        /* dark purple sky -> overhead 32x32 FXDB_SIGIL presses downward -> concentric gravity rings squash foe */
        anim.bg_color = RGB15(6, 2, 16);
        anim.bg_amount = t < 58 ? 11 : 0;
        anim_sfx_at(2, SFX_GRAVITY);
        anim_sfx_every(14, 42, 9, SFX_MULTI_TICK);
        anim_sfx_at(44, SFX_EXPLODE);
        if (t >= 4 && t < 54) {
            int top_y = t < 16 ? 120 - ease_out(t - 4, 12) * 32 / 256 : 88 - (t < 44 ? (t - 16) * 2 : 56);
            if (top_y < 14) top_y = 14;
            dyn_ring3(bx, top_y, bz, 28, FXDB_SIGIL, OBANK_FX_A, t * 8, 0);
        }
        for (int r = 0; r < 3; r++) {
            int rt = t - 12 - r * 10;
            if (rt < 0 || rt >= 18) continue;
            int ry = 76 - ease_in(rt, 18) * 74 / 256;
            ring3(bx, ry, bz, 26 - rt / 2, FXB_RING, (r & 1) ? OBANK_FX_B : OBANK_FX_A, rt * 10, 0);
        }
        if (t >= 18 && t < 52) {
            int crush = t < 44 ? (t - 18) * 3 : (52 - t) * 9;
            anim.scale_x[foe] = 256 + clampi(crush, 0, 72);
            anim.scale_y[foe] = 256 - clampi(crush, 0, 88);
            anim.mon_dy[foe] = clampi(crush / 6, 0, 12);
            anim.mosaic = t > 34 && t < 48 ? 3 : 0;
            shake(24, 1);
            anim.tint_amount = 9;
        }
        if (impact_when(44, st + 1, dx, dy)) {
            shake(92, 1);
            feel.zoom = 18;
            burst3(foe, 0, 6, 0, 8, 30, 16, fx, OBANK_FX_B, 18, 4, P3_BOUNCE);
        }
        if (t >= 44 && t < 58) ring3(bx, 0, bz, 8 + (t - 44) * 3, FXB_WAVE, OBANK_FX_A, 0, 1);
        break;
    }
    case AK_CHAIN_BIND: {
        /* crossing arcs of FX_CHAIN links snap around foe -> counter-rotating shackles -> violent yank */
        anim_sfx_at(2, SFX_CHAIN);
        anim_sfx_at(18, SFX_SHIELD);
        anim_sfx_at(38, SFX_CHAIN);
        anim_sfx_at(44, SFX_EXPLODE);
        anim.bg_amount = t >= 6 && t < 56 ? tint_amt : 0;
        if (t < 20) {
            for (int side_k = -1; side_k <= 1; side_k += 2) {
                int segs = 6;
                int reach = t * 256 / 18;
                for (int s = 1; s <= segs; s++) {
                    int k = s * 256 / segs;
                    if (k > reach) break;
                    int x, y, z;
                    pair_w3_path(side, foe, k, 18, &x, &y, &z);
                    x += side_k * (a3_sin(k / 2) * 36 >> 8);
                    fx3(x, y, z, FX_CHAIN, side_k > 0 ? OBANK_FX_A : OBANK_FX_B, 256, k * side_k, -1);
                }
            }
        }
        if (t >= 18 && t < 54) {
            int clamp = t < 38 ? 28 : 28 - ease_in(t - 38, 8) * 16 / 256;
            orbit3(foe, bh + 8, clamp, 45, t * 10, 5, FX_CHAIN, fx2, 240, 1);
            orbit3(foe, bh - 8, clamp, -45, -t * 10 + 32, 5, FX_CHAIN, fx, 240, 1);
            ring3(bx, 0, bz, 14 + clamp / 3, FXB_RING, OBANK_FX_B, t * 8, 1);
            anim.mon_dx[foe] = t >= 38 ? ((t & 2) ? 2 : -2) : 0;
            anim.scale_x[foe] = t >= 38 ? 230 : 244;
            anim.tint_amount = 8;
        }
        impact_when(20, 0, dx, dy);
        if (impact_when(44, st, dx, dy)) {
            feel.zoom = 14;
            burst3(foe, 0, bh, -8, 8, 30, 18, FX_SPARK_A, OBANK_FX_HIT, 16, 3, P3_BOUNCE);
        }
        if (t >= 44 && t < 56) big_draw(dx, dy, FXB_FLARE, OBANK_FX_HIT, 160 + (t - 44) * 20, 160 + (t - 44) * 20, t * 8, 0, ATTR0_BLEND);
        break;
    }
    case AK_SHOCKWAVE_SLAM: {
        /* deep squat -> skyward launch -> supersonic center crash -> triple concentric arena shockwaves */
        anim_sfx_at(1, SFX_WINDUP);
        anim_sfx_at(10, SFX_FLY_WHOOSH);
        anim_sfx_at(26, SFX_ERUPT);
        anim_sfx_at(32, SFX_BOULDER);
        if (t < 10) {
            anim.scale_x[side] = 256 + t * 5;
            anim.scale_y[side] = 256 - t * 5;
        } else if (t < 20) {
            anim.mon_dy[side] = -ease_in(t - 10, 10) * 110 / 256;
            anim.scale_x[side] = 220;
            anim.scale_y[side] = 296;
        } else if (t < 26) {
            int k = ease_in(t - 20, 6);
            anim.mon_dx[side] = (dx - sx) * k / 256;
            anim.mon_dy[side] = (dy - sy) - 100 + 100 * k / 256;
            anim.afterimage = 1;
            fx_spr_aff(dx, dy - 38 + (t - 20) * 6, FX_SPEEDLINE, OBANK_FX_B, 288, 64);
        } else if (t < 36) {
            anim.mon_dx[side] = dx - sx;
            anim.mon_dy[side] = dy - sy;
            anim.scale_x[side] = 304 - (t - 26) * 5;
            anim.scale_y[side] = 208 + (t - 26) * 5;
        } else {
            int k = 256 - ease_out(t - 36, 20);
            anim.mon_dx[side] = (dx - sx) * k / 256;
            anim.mon_dy[side] = (dy - sy) * k / 256;
        }
        if (t >= 12 && t < 26) shadow3(bx, bz, 260 + (t - 12) * 24, (26 - t) * 9);
        if (impact_when(26, st + 1, dx, dy)) {
            shake(112, 1);
            feel.zoom = 24;
            burst3(foe, 0, 6, 0, 10, 34, 30, FX_CHUNK, OBANK_FX_B, 26, 4, P3_BOUNCE | P3_SHADOW);
        }
        if (t >= 26 && t < 56) {
            int dt = t - 26;
            for (int w = 0; w < 3; w++) {
                int wt = dt - w * 5;
                if (wt >= 0 && wt < 18) ring3(bx, 0, bz, 6 + wt * 3, FXB_WAVE, (w & 1) ? OBANK_FX_B : OBANK_FX_A, 0, 1);
            }
            if (dt < 14) dyn_big3(bx, 10, bz - 8, FXDB_BOULDER, OBANK_FX_A, 224 - dt * 10, dt * 12, foe);
            bead_ring3(bx, 2, bz, 12 + dt * 2, 10, dt * 4, FX_DUST, OBANK_FX_B, 220, foe);
            fx_spr_aff2(dx, side_gy(foe) - 4, FX_CRACK, OBANK_FX_A, 464, 208, 0);
            if (dt < 4) anim.bright = 9;
        }
        break;
    }
    case AK_SONIC_NOVA: {
        /* vibrating acoustic halo -> H-blank scanline distortion -> stacked sonic wave barrage */
        anim_sfx_at(2, SFX_SONIC);
        anim_sfx_every(14, 46, 8, SFX_MULTI_TICK);
        anim_sfx_at(36, SFX_ROAR);
        anim.bg_amount = t >= 8 && t < 56 ? tint_amt : 0;
        anim.wobble = t >= 10 && t < 52 ? 4 : 0;
        if (t < 14) {
            anim.mon_dx[side] = (t & 1) ? 2 : -2;
            fx_spr_aff(sx, sy - 6, FX_HALO, OBANK_FX_A, 144 + t * 18, t * 12);
        }
        for (int i = 0; i < 6; i++) {
            int pt = t - 10 - i * 6;
            if (pt < 0 || pt >= 22) continue;
            int k = pt * 256 / 20;
            int x, y, z, px, py;
            pair_w3_path(side, foe, k > 256 ? 256 : k, 0, &x, &y, &z);
            w3_proj(x, y, z, &px, &py);
            int sc = 112 + pt * 18;
            if (sc > 460) sc = 460;
            big_draw(px, py, FXB_RING, (i & 1) ? OBANK_FX_B : OBANK_FX_A, sc * 3 / 4, sc, a3_atan2(dy - sy, dx - sx),
                     0, pt > 15 ? ATTR0_BLEND : 0);
            if ((pt & 3) == 0) fx3(x, y + 10, z, fx2, OBANK_FX_B, 200, pt * 8, -1);
        }
        impact_when(24, 0, dx, dy);
        if (impact_when(38, st, dx, dy)) {
            shake(72, 0);
            feel.zoom = 14;
            burst3(foe, 0, bh, -8, 6, 28, 16, FX_HALO, OBANK_FX_B, 16, 0, P3_SHRINK);
        }
        if (t >= 24 && t < 54) {
            ring3(bx, 0, bz, 8 + ((t - 24) % 12) * 3, FXB_WAVE, OBANK_FX_A, t * 8, 1);
            anim.mon_dx[foe] = (t & 2) ? 2 : -2;
            anim.tint_amount = 7;
        }
        break;
    }
    case AK_AEGIS_DOME: {
        /* defensive stance -> gleaming 32x32 FXDB_SHIELD dome snaps over user + orbiting FX_SHIELD plates + glint */
        anim_sfx_at(2, SFX_WINDUP);
        anim_sfx_at(10, SFX_SHIELD);
        anim_sfx_at(28, SFX_COUNTER_GLINT);
        anim.tint_side = side;
        int k = t < 10 ? ease_out(t, 10) : t < 42 ? 256 : 256 - ease_in(t - 42, 12);
        anim.scale_x[side] = 256 + ((k * 20) >> 8);
        anim.scale_y[side] = 256 - ((k * 20) >> 8);
        anim.tint_amount = (k * 8) >> 8;
        if (k > 16) {
            int sc = (k * 416) >> 8;
            dyn_big_spr(sx, sy + 2, FXDB_SHIELD, OBANK_FX_A, sc, sc, 0, ATTR0_BLEND);
            dyn_ring3(ax, 0, az, (k * 28) >> 8, FXDB_SIGIL, OBANK_FX_B, t * 5, 1);
            orbit3(side, ah, 30, 36, t * 10, 5, FX_SHIELD, fx2, 224, 1);
        }
        if (t >= 26 && t < 40) {
            int gt = t - 26;
            fx_spr_aff(sx - 24 + gt * 4, sy - 18 + gt * 2, FX_STAR, OBANK_FX_HIT, 340, gt * 14);
            if (gt < 4) anim.bright = 5;
        }
        self_pulse_when(14);
        break;
    }
    case AK_COUNTER_FLASH: {
        /* tense crouched dark glint -> instantaneous counter blitz with triple afterimages -> mega starburst */
        anim_sfx_at(4, SFX_COUNTER_GLINT);
        anim_sfx_at(20, SFX_TELEPORT_ZIP);
        anim_sfx_at(26, SFX_EXPLODE);
        anim.bg_color = RGB15(2, 2, 8);
        anim.bg_amount = t < 44 ? 10 : 0;
        if (t < 18) {
            anim.scale_x[side] = 256 + t * 3;
            anim.scale_y[side] = 256 - t * 3;
            anim.tint_side = side;
            anim.tint_amount = 8;
            if (t >= 4 && t < 16) {
                big_draw(sx + dir * 6, sy - 12, FXB_FLARE, OBANK_FX_HIT, 96 + (t - 4) * 20, 96 + (t - 4) * 20, t * 12,
                         0, 0);
            }
        } else if (t < 32) {
            int k = ease_in(t - 18 < 8 ? t - 18 : 8, 8);
            anim.mon_dx[side] = dir * (56 * k / 256);
            anim.mon_dy[side] = -dir * (18 * k / 256);
            anim.afterimage = 1;
            fx_spr_aff(sx + dir * (k * 36 / 256), sy - 6, FX_SPEEDLINE, OBANK_FX_B, 300, a3_atan2(dy - sy, dx - sx));
        } else {
            int k = 256 - ease_out(t - 32, 16);
            anim.mon_dx[side] = dir * (56 * k / 256);
            anim.mon_dy[side] = -dir * (18 * k / 256);
        }
        if (impact_when(26, st + 1, dx, dy)) {
            feel.zoom = 22;
            shake(88, 0);
            burst3(foe, 0, bh, -8, 8, 34, 18, FX_STAR, OBANK_FX_HIT, 16, 2, P3_SHRINK);
        }
        if (t >= 26 && t < 44) {
            int dt = t - 26;
            if (dt < 4) anim.bright = 12 - dt * 2;
            dyn_big_spr(dx, dy, FXDB_CROWN, OBANK_FX_A, 160 + dt * 22, 160 + dt * 22, dt * 6, ATTR0_BLEND);
            big_draw(dx, dy, FXB_FLARE, OBANK_FX_HIT, 180 + dt * 24, 180 + dt * 24, -dt * 8, 0, 0);
            ring3(bx, 0, bz, 8 + dt * 3, FXB_WAVE, OBANK_FX_B, 0, 1);
            anim.tint_side = foe;
            anim.tint_amount = 10;
        }
        break;
    }
    case AK_CLEANSE_BLOOM: {
        /* radiant FXDB_SIGIL opens under user -> warm purifying chime + rising petal/halo helix + golden glow */
        anim_sfx_at(2, SFX_HEAL_CHIME);
        anim_sfx_at(18, SFX_SPARKLE);
        anim_sfx_at(36, SFX_BUFF_SURGE);
        anim.tint_side = side;
        anim.bg_color = RGB15(31, 30, 22);
        anim.bg_amount = t >= 6 && t < 52 ? 6 : 0;
        int k = t < 12 ? ease_out(t, 12) : t < 48 ? 256 : 256 - ease_in(t - 48, 12);
        if (k > 16) {
            dyn_ring3(ax, 0, az, (k * 28) >> 8, FXDB_SIGIL, OBANK_FX_A, -t * 5, 1);
            ring3(ax, 0, az, (k * 18) >> 8, FXB_RING, OBANK_FX_B, t * 7, 1);
            if (battle.pair && MOVES[anim.move].stages > 0 && side_mon(side ^ 2)->hp > 0)
                ring3(pair_w3_side_x(side ^ 2), 0, pair_w3_side_z(side ^ 2), (k * 22) >> 8, FXB_RING, OBANK_FX_A,
                      -t * 6, 1);
        }
        for (int i = 0; i < 8; i++) {
            int pt = (t + i * 7) % 32;
            if (t > 48 && pt < 10) continue;
            int a = i * 32 + pt * 12;
            int r = 28 - pt / 2;
            fx3(ax + (a3_cos(a) * r >> 8), 2 + pt * 2, az + (a3_sin(a) * r >> 8),
                (i & 1) ? FX_HALO : fx, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 224, pt * 8, side);
        }
        if (t >= 26 && t < 44) {
            int dt = t - 26;
            big_draw(sx, sy - 8, FXB_FLARE, OBANK_FX_B, 144 + dt * 14, 144 + dt * 14, dt * 5, 0, ATTR0_BLEND);
            if (dt < 4) anim.bright = 5;
        }
        anim.tint_amount = 6 + tri_sin(t * 10) / 16;
        self_pulse_when(26);
        break;
    }
    case AK_PIVOT_STRIKE: {
        /* crisp hit-and-run: crouch -> blazing curved dash -> cross slash burst -> acrobatic vault back */
        anim_sfx_at(1, SFX_WINDUP);
        anim_sfx_at(8, SFX_TELEPORT_ZIP);
        anim_sfx_at(18, SFX_SLASH);
        anim_sfx_at(26, SFX_FLY_WHOOSH);
        if (t < 8) {
            anim.scale_x[side] = 256 + t * 5;
            anim.scale_y[side] = 256 - t * 5;
            anim.mon_dx[side] = -dir * t;
        } else if (t < 18) {
            int k = ease_in(t - 8, 10);
            anim.mon_dx[side] = -dir * 8 + ((dx - sx) + dir * 8) * k / 256;
            anim.mon_dy[side] = (dy - sy) * k / 256;
            anim.scale_x[side] = 296;
            anim.scale_y[side] = 220;
            anim.afterimage = 1;
            fx_spr_aff(sx + dir * (k * 40 / 256), sy - 6, FX_SPEEDLINE, OBANK_FX_B, 288, a3_atan2(dy - sy, dx - sx));
        } else if (t < 24) {
            anim.mon_dx[side] = dx - sx;
            anim.mon_dy[side] = dy - sy;
            anim.afterimage = 1;
        } else {
            int pt = t - 24;
            int k = 256 - ease_out(pt, 22);
            anim.mon_dx[side] = (dx - sx) * k / 256;
            anim.mon_dy[side] = (dy - sy) * k / 256 - soft_sin(pt * 128 / 22) * 36 / 64;
            anim.scale_x[side] = 240;
            anim.scale_y[side] = 272;
            anim.afterimage = pt < 14;
        }
        if (impact_when(18, st, dx, dy)) {
            feel.zoom = 12;
            burst3(foe, 0, bh, -8, 6, 28, 16, fx2, OBANK_FX_B, 14, 2, P3_SHRINK);
        }
        if (t >= 18 && t < 32) {
            int dt = t - 18;
            fx_spr_aff(dx, dy, FX_CROSS, OBANK_FX_HIT, 352 - dt * 16, dt * 8);
            if (dt < 8) big_draw(dx, dy, FXB_FLARE, OBANK_FX_A, 160 + dt * 22, 160 + dt * 22, dt * 8, 0, ATTR0_BLEND);
            ring3(bx, 0, bz, 6 + dt * 3, FXB_WAVE, OBANK_FX_B, 0, 1);
        }
        break;
    }
    case AK_SWARM_VORTEX: {
        /* frantic buzzing 3D cloud of 14 darting creatures/thorns whipping front & back with rapid stings */
        int self = move_is_self_status(&MOVES[anim.move]);
        int tgt = self ? side : foe;
        int tx3 = self ? ax : bx, tz3 = self ? az : bz, th3 = self ? ah : bh;
        anim_sfx_at(2, SFX_BUZZ);
        anim_sfx_every(18, 48, 7, self ? SFX_MULTI_TICK : SFX_STING);
        anim_sfx_at(48, self ? SFX_BUFF_SURGE : SFX_EXPLODE);
        anim.bg_amount = t >= 8 && t < 56 ? tint_amt : 0;
        for (int i = 0; i < 14; i++) {
            int pt = t - (i % 7) * 2;
            if (pt < 0 || t >= 58) continue;
            int a = pt * (14 + (i % 3) * 4) + i * 18;
            int r = pt < 14 ? 56 - pt * 2 : t < 44 ? 26 + (a3_sin(pt * 12 + i * 40) >> 5) : 26 - (t - 44) * 2;
            if (r < 4) r = 4;
            int y = th3 + (a3_sin(a * 2 + i * 30) * 18 >> 8);
            fx3(tx3 + (a3_cos(a) * r >> 8), y, tz3 + (a3_sin(a) * r >> 8), (i & 1) ? fx2 : fx,
                (i & 1) ? OBANK_FX_B : OBANK_FX_A, 224, a + 64, tgt);
        }
        if (t >= 18 && t < 52) {
            ring3(tx3, 0, tz3, 20, FXB_VORTEX, OBANK_FX_B, t * 18, 1);
            if (self && battle.pair && side_mon(side ^ 2)->hp > 0)
                ring3(pair_w3_side_x(side ^ 2), 0, pair_w3_side_z(side ^ 2), 18, FXB_RING, OBANK_FX_A, -t * 14, 1);
            if (!self) anim.mon_dx[foe] = (t & 2) ? 2 : -2;
            anim.tint_amount = 7;
        }
        if (self) {
            anim.tint_side = side;
            self_pulse_when(34);
        } else {
            impact_when(22, 0, dx - 6, dy - 4);
            impact_when(34, 0, dx + 6, dy + 4);
            if (impact_when(48, st, dx, dy))
                burst3(foe, 0, bh, -8, 8, 30, 18, fx, OBANK_FX_A, 18, 2, P3_SHRINK);
        }
        break;
    }
    case AK_TENDRIL_LASH: {
        /* ground rumble -> 4 writhing 3D chains of FX_TENDRIL/fx erupt on both sides -> violent whip-slam */
        anim_sfx_at(2, SFX_QUAKE_RUMBLE);
        anim_sfx_at(12, SFX_LAUNCH);
        anim_sfx_at(34, SFX_SLASH);
        anim_sfx_at(38, SFX_EXPLODE);
        anim.bg_amount = t >= 8 && t < 56 ? tint_amt : 0;
        if (t < 12) shake(22, 1);
        for (int arm = 0; arm < 4; arm++) {
            int side_k = (arm & 1) ? 1 : -1;
            int depth_k = (arm >= 2) ? 14 : -14;
            int grow = t < 12 ? 0 : t < 28 ? ease_out(t - 12, 16) : t < 48 ? 256 : 256 - (t - 48) * 18;
            if (grow <= 8) continue;
            int slam = t < 32 ? 0 : t < 39 ? ease_in(t - 32, 7) : 256 - ease_out(t - 39, 14) * 160 / 256;
            for (int s = 1; s <= 5; s++) {
                int frac = (s * grow) >> 8;
                int x = bx + side_k * (30 - s * 4 - (slam * 18 >> 8)) + (a3_sin(t * 14 + s * 32 + arm * 64) >> 5);
                int y = s * 13 - ((slam * s * 6) >> 8);
                if (y < 4) y = 4;
                int z = bz + depth_k - ((slam * depth_k) >> 9);
                if (frac > 0)
                    fx3(x, y, z, (s == 5) ? fx2 : fx, (arm & 1) ? OBANK_FX_B : OBANK_FX_A, 240,
                        side_k * (24 + s * 10), foe);
            }
        }
        if (t >= 12 && t < 50) ring3(bx, 0, bz, 22, FXB_VORTEX, OBANK_FX_A, -t * 8, 1);
        if (impact_when(37, st, dx, dy)) {
            shake(76, 1);
            feel.zoom = 16;
            burst3(foe, 0, bh, -8, 8, 28, 22, fx2, OBANK_FX_B, 20, 3, P3_BOUNCE);
        }
        if (t >= 37 && t < 50) {
            big_draw(dx, dy, FXB_FLARE, OBANK_FX_HIT, 160 + (t - 37) * 20, 160 + (t - 37) * 20, t * 8, 0, ATTR0_BLEND);
            ring3(bx, 0, bz, 8 + (t - 37) * 3, FXB_WAVE, OBANK_FX_B, 0, 1);
            anim.tint_amount = 8;
        }
        break;
    }
    case AK_STAR_BARRAGE: {
        /* cosmic FXDB_SIGIL opens above user -> rhythmic cascade of 8 arcing comets -> explosive star flares */
        anim_sfx_at(2, SFX_CHIME_RUNE);
        anim.bg_color = RGB15(4, 3, 14);
        anim.bg_amount = t >= 4 && t < 60 ? 10 : 0;
        if (t < 46)
            dyn_ring3(ax, ah + 28, az, 12 + (t < 12 ? t : 12), FXDB_SIGIL, OBANK_FX_B, t * 8, 0);
        int shots = 7;
        for (int i = 0; i < shots; i++) {
            int s0 = 8 + i * 5;
            int pt = t - s0;
            anim_sfx_at(s0, i == 0 ? SFX_LAUNCH : SFX_MULTI_TICK);
            if (pt < 0) continue;
            int travel = 16;
            int jx = ((i * 19) % 27) - 13, jy = ((i * 13) % 19) - 9, jz = ((i * 11) % 17) - 8;
            if (pt < travel) {
                int k = pt * 256 / travel, x, y, z;
                pair_w3_path(side, foe, k, 46 + (i & 3) * 12, &x, &y, &z);
                x += (jx * k) >> 8;
                y += 18 - ((18 - jy) * k >> 8);
                z += (jz * k) >> 8;
                fx3(x, y, z, (i & 1) ? fx2 : fx, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 272, pt * 24, -1);
                if (pt & 1) p3_add(x, y, z, 0, 2, 0, FX_SPARKLE, OBANK_FX_HIT, 8, 0, 10, P3_SHRINK);
            } else if (pt < travel + 10) {
                int it = pt - travel;
                int px, py;
                w3_proj(bx + jx, bh + jy, bz + jz, &px, &py);
                if (impact_when(s0 + travel, i == shots - 1 ? st : 0, px, py) && i == shots - 1) {
                    a3_sfx_cue(SFX_EXPLODE);
                    feel.zoom = 16;
                    burst3(foe, 0, bh, -6, 8, 30, 20, FX_STAR, OBANK_FX_HIT, 16, 2, P3_SHRINK);
                }
                if (it < 7) big_draw(px, py, FXB_FLARE, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 128 + it * 24,
                                     128 + it * 24, it * 10, 0, ATTR0_BLEND);
                ring3(bx + jx, 0, bz + jz, 6 + it * 2, FXB_WAVE, OBANK_FX_A, 0, 1);
            }
        }
        if (t >= 24 && t < 58) anim.tint_amount = 7;
        break;
    }
    case AK_CATACLYSM: {
        /* ULTIMATE CLIMAX: eclipse + camera zoom -> FXDB_SIGIL + FXDB_CROWN lock -> FXDB_PILLAR cataclysm + debris */
        int rel = 34;
        anim.bg_color = t < rel ? RGB15(2, 1, 6) : TYPE_TINT[anim.type];
        anim.bg_amount = t < 78 ? (t < 14 ? t : 14) : 0;
        anim_sfx_at(2, SFX_CHARGE);
        anim_sfx_at(16, SFX_GRAVITY);
        anim_sfx_at(rel, SFX_ERUPT);
        anim_sfx_at(rel + 4, SFX_THUNDER);
        anim_sfx_at(rel + 10, SFX_EXPLODE);
        if (t < rel) {
            a3_cam_zoom = 256 + t * 3 / 4;
            dyn_ring3(bx, 0, bz, 10 + t, FXDB_SIGIL, OBANK_FX_A, t * 8, 1);
            dyn_big_draw(dx, 20, FXDB_CROWN, OBANK_FX_B, 96 + t * 10, 96 + t * 10, -t * 6, 0, ATTR0_BLEND);
            for (int i = 0; i < 8; i++) {
                int pt = (t * 2 + i * 9) % 24;
                int a = i * 32 + t * 4, r = 56 - pt * 56 / 24;
                fx3(bx + (a3_cos(a) * r >> 8), bh + (a3_sin(a * 2) * r >> 9), bz + (a3_sin(a) * r >> 8),
                    (i & 1) ? fx2 : fx, (i & 1) ? OBANK_FX_B : OBANK_FX_A, 240, t * 12, foe);
            }
            anim.tint_side = side;
            anim.tint_amount = t * 9 / rel;
            anim.scale_x[side] = anim.scale_y[side] = 256 + t / 2;
        } else {
            int it = t - rel;
            int w = it < 28 ? 384 + ((it & 2) ? 48 : 0) : 384 - (it - 28) * 24;
            if (w > 24 && it < 44) {
                for (int y = 0; y < side_gy(foe); y += 26)
                    dyn_big_draw(dx + (a3_sin(t * 20 + y) >> 7), y, FXDB_PILLAR,
                                 (y & 32) ? OBANK_FX_B : OBANK_FX_A, w, 288, 0, 0, it > 26 ? ATTR0_BLEND : 0);
            }
            if (it < 36) {
                int gs = 160 + it * 14 > 512 ? 512 : 160 + it * 14;
                dyn_big_spr(dx, dy, FXDB_CROWN, OBANK_FX_A, gs, gs, it * 5, ATTR0_BLEND);
                a3_back_begin();
                big_draw(dx, dy, FXB_FLARE, OBANK_FX_HIT, gs, gs, -it * 7, 0, 0);
                a3_back_end();
            }
            for (int r = 0; r < 3; r++) {
                int rt = it - r * 6;
                if (rt >= 0 && rt < 20) ring3(bx, 0, bz, 6 + rt * 3, FXB_WAVE, (r & 1) ? OBANK_FX_B : OBANK_FX_A, rt * 8, 1);
            }
            if (it < 24 && (it & 1))
                p3_add(bx + fx_rand(44) - 22, bh + fx_rand(24) - 12, bz + fx_rand(32) - 16, fx_rand(56) - 28,
                       24 + fx_rand(20), fx_rand(56) - 28, (it & 2) ? FX_STAR : FX_EMBER,
                       (it & 2) ? OBANK_FX_HIT : OBANK_FX_B, 22, 3, 14, P3_BOUNCE | P3_SHRINK);
            if (it < 16)
                for (int k = -1; k <= 1; k += 2)
                    dyn_big3(bx + k * (12 + it * 2), 18 + it * 3 - (it * it / 8), bz + k * 8, FXDB_BOULDER,
                             OBANK_FX_A, 200, it * 18 * k, foe);
            anim.bright = it < 8 ? 16 - it * 2 : 0;
            anim.wobble = it < 34 ? 4 : 0;
            shake(it < 32 ? 112 : 0, 1);
            if (impact_when(rel + 2, st + 2, dx, dy)) feel.zoom = 28;
            anim.tint_side = foe;
            anim.tint_amount = it < 36 ? 12 : 0;
        }
        break;
    }
    default:
        anim_rune_frame();
        break;
    }
    (void)fx2;
    (void)ah;
}

/* A short version for players who turned animations off. */
static void anim_short_frame(void)
{
    int t = anim.t, side = anim.side, foe = anim.target;
    const Move *mv = &MOVES[anim.move];
    if (mv->cat == CAT_STATUS || (anim.flags & HITF_NODMG)) {
        int target = move_is_self_status(mv) ? side : foe;
        anim.tint_side = target;
        anim.tint_amount = t < 8 ? t : 16 - t;
        if (t == 2) sfx_play(TYPE_SFX[mv->type]);
        return;
    }
    anim.mon_dx[side] = ((side & 1) ? -1 : 1) * (t < 4 ? t * 2 : t < 8 ? 8 - (t - 4) * 2 : 0);
    impact_when(3, move_strength(), side_cx(foe), side_cy(foe));
}

static void anim_miss_frame(void)
{
    int t = anim.t, side = anim.side, foe = anim.target;
    int dir = (side & 1) ? -1 : 1;
    anim_sfx_at(5, SFX_WINDUP);
    anim.mon_dx[side] = dir * (t < 8 ? t * 3 : t < 16 ? 24 - (t - 8) * 3 : 0);
    /* the target sidesteps with a crisp dodge lean and dust kick */
    anim.mon_dx[foe] = dir * (t < 6 ? t * 3 : t < 20 ? 18 : 18 - (t - 20) * 2);
    anim.mon_dy[foe] = t >= 6 && t < 20 ? -soft_sin((t - 6) * 128 / 14) / 10 : 0;
    if (t >= 4 && t < 14) anim.scale_x[foe] = 240, anim.scale_y[foe] = 272;
    if (t >= 6 && t < 14 && (t & 1)) {
        fx_spr(side_cx(foe) - dir * 12, side_cy(foe), FX_SPEEDLINE, OBANK_FX_B);
        p3_add(pair_w3_side_x(foe), 2, pair_w3_side_z(foe), -dir * 10, 8, 0, FX_DUST, OBANK_FX_C, 10, 1, 0, P3_SHRINK);
    }
}

static void anim_stat_frame(void)
{
    int t = anim.t, side = anim.side;
    int cx = side_cx(side), cy = side_cy(side);
    int sx3 = pair_w3_side_x(side), sz3 = pair_w3_side_z(side);
    anim_sfx_at(6, anim.variant ? SFX_BUFF_SURGE : SFX_DEBUFF_HEX);
    if (t < 32) {
        int r = anim.variant ? 12 + t / 2 : 28 - t / 2;
        if (r > 4) ring3(sx3, 0, sz3, r, FXB_RING, OBANK_FX_A, anim.variant ? t * 6 : -t * 6, 1);
    }
    for (int i = 0; i < 6; i++) {
        int pt = (t + i * 6) % 22;
        int a = i * 43 + (anim.variant ? pt * 10 : -pt * 10);
        int y3 = anim.variant ? pt * 3 : 66 - pt * 3;
        fx3(sx3 + ((a3_cos(a) * 24) >> 8), y3, sz3 + ((a3_sin(a) * 24) >> 8),
            anim.variant ? FX_ARROW_UP : FX_ARROW_DOWN, OBANK_FX_A, 240, 0, side);
    }
    if (t >= 20 && t < 30 && anim.variant)
        big_draw(cx, cy - 6, FXB_FLARE, OBANK_FX_A, 96 + (t - 20) * 16, 96 + (t - 20) * 16, t * 5, 0, ATTR0_BLEND);
    anim.tint_amount = 7 + tri_sin(t * 12) / 16;
    if (anim.variant) anim.scale_y[side] = 256 + (t < 10 ? t * 3 : t < 22 ? 30 - (t - 10) * 5 / 2 : 0);
    else anim.scale_y[side] = 256 - (t < 10 ? t * 3 : t < 22 ? 30 - (t - 10) * 5 / 2 : 0);
}

static void anim_status_frame(void)
{
    int t = anim.t, side = anim.side;
    int sx3 = pair_w3_side_x(side), sz3 = pair_w3_side_z(side), sh3 = pair_w3_side_h(side);
    int st = anim.variant;
    if (t < anim.dur - 4) ring3(sx3, 0, sz3, 18 + (a3_sin(t * 10) >> 6), FXB_RING, OBANK_FX_A, t * 5, 1);
    for (int i = 0; i < 4; i++) {
        int a = t * 10 + i * 64;
        int f = anim.fx;
        if (f == FX_FLAME_A && (t & 4)) f = FX_FLAME_B;
        if (f == FX_SPARK_A && (t & 4)) f = FX_SPARK_B;
        int y3 = sh3 + (a3_sin(a * 2) >> 5);
        if (st == STATUS_SLP) y3 = sh3 + 12 + ((t + i * 9) % 28);
        fx3(sx3 + ((a3_cos(a) * 22) >> 8), y3, sz3 + ((a3_sin(a) * 22) >> 8), f, OBANK_FX_A, 224,
            st == STATUS_FRZ ? t * 6 : 0, side);
    }
    anim.tint_amount = (t & 8) ? 9 : 4;
    if (st == STATUS_NUMB) anim.mon_dx[side] = (t & 2) ? 1 : -1;
    if (st == STATUS_FRZ) anim.scale_x[side] = 264;
    if (st == STATUS_SLP) anim.scale_y[side] = 256 - (t < 12 ? t : 12);
    if (st == STATUS_PSN) anim.scale_y[side] = 256 + soft_sin(t * 16) / 10;
}

static void anim_trait_frame(void)
{
    int t = anim.t, side = anim.side;
    int cx = side_cx(side), cy = side_cy(side);
    anim.tint_amount = t < 8 ? t * 2 : 16 - t / 2 > 0 ? 16 - t / 2 : 0;
    if (anim.tint_amount > 12) anim.tint_amount = 12;
    if (t < 24 && opt.battle_anims) {
        big_spr(cx, cy, FXB_RING, OBANK_FX_A, 112 + t * 14, 88 + t * 10);
        if (t < 14) big_draw(cx, cy - 8, FXB_FLARE, OBANK_FX_A, 160 + t * 14, 160 + t * 14, t * 8, 0, ATTR0_BLEND);
        ring3(pair_w3_side_x(side), 0, pair_w3_side_z(side), 10 + t, FXB_WAVE, OBANK_FX_A, t * 6, 1);
    }
}

static void anim_react_frame(void)
{
    int foe = anim.target;
    if (anim.t == 0 && anim.last_impact != 0) {
        anim.last_impact = 0;
        anim_impact_at(foe, 0, side_cx(foe), side_cy(foe));
    }
}

static void anim_legend_frame(void)
{
    int t = anim.t, side = anim.side;
    int sx = side_cx(side), sy = side_cy(side);
    int sx3 = pair_w3_side_x(side), sz3 = pair_w3_side_z(side);
    if (!opt.battle_anims) {
        anim.bg_color = TYPE_TINT[anim.type];
        anim.bg_amount = t < 16 ? 10 : 0;
        return;
    }
    if (t == 12 && !anim_frozen) {
        sfx_play_cry(side_mon(side)->species, CRY_FIERCE);
        a3_sfx_cue(SFX_ERUPT);
        feel.zoom = 20;
    }
    if (t < 12) {
        anim.scale_x[side] = 256 - t * 3;
        anim.scale_y[side] = 256 + t * 5;
        anim.mon_dy[side] = -t / 2;
        dyn_ring3(sx3, 0, sz3, 12 + t * 2, FXDB_SIGIL, OBANK_FX_A, t * 8, 1);
    } else if (t < 52) {
        anim.scale_x[side] = 288 + ((t & 2) ? 8 : 0);
        anim.scale_y[side] = 234;
        anim.mon_dy[side] = -6;
        shake(76, t & 8);
        dyn_ring3(sx3, 0, sz3, 30, FXDB_CROWN, OBANK_FX_A, t * 6, 1);
        if (t < 26)
            dyn_big_draw(sx, sy - 6, FXDB_CROWN, OBANK_FX_B, 160 + (t - 12) * 24, 160 + (t - 12) * 24, t * 5, 0,
                         ATTR0_BLEND);
        if ((t & 3) == 0)
            p3_add(sx3 + fx_rand(40) - 20, 4, sz3 + fx_rand(30) - 15, 0, 26, 0, FX_STAR, OBANK_FX_B, 18, 0, 12,
                   P3_SHRINK);
    }
    for (int i = 0; i < 4; i++) {
        int pt = t - 12 - i * 9;
        if (pt < 0 || pt >= 26) continue;
        int sc = 96 + ease_out(pt, 26) * 440 / 256;
        if (sc > 512) sc = 512;
        if (pt < 22 || (pt & 1)) big_spr(sx, sy - 8, FXB_RING, (i & 1) ? OBANK_FX_B : OBANK_FX_A, sc, sc * 3 / 4);
    }
    anim.bg_color = TYPE_TINT[anim.type];
    anim.bg_amount = (t > 10 && t < 20) ? 16 : (t >= 20 && t < 56) ? 8 : 0;
    anim.bright = (t >= 12 && t < 16) ? 10 - (t - 12) * 2 : 0;
    anim.tint_side = side;
    anim.tint_amount = (t > 12 && t < 18) ? 12 : 0;
}

/* ---------------- per-frame update ---------------- */

static void feel_update(void)
{
    for (int s = 0; s < BATTLE_ACTORS; s++) {
        if (feel.flash[s] > 0) feel.flash[s]--;
        /* squash & stretch spring back toward 256 */
        feel.vx[s] += (256 - feel.sx[s]) / 4;
        feel.vy[s] += (256 - feel.sy[s]) / 4;
        feel.vx[s] = feel.vx[s] * 3 / 4;
        feel.vy[s] = feel.vy[s] * 3 / 4;
        feel.sx[s] += feel.vx[s];
        feel.sy[s] += feel.vy[s];
        if (absi(feel.sx[s] - 256) < 2 && absi(feel.vx[s]) < 2) feel.sx[s] = 256, feel.vx[s] = 0;
        if (absi(feel.sy[s] - 256) < 2 && absi(feel.vy[s]) < 2) feel.sy[s] = 256, feel.vy[s] = 0;
        feel.kb[s] = feel.kb[s] * 3 / 4;
    }
    feel.zoom = feel.zoom * 3 / 4;
    if (feel.bright > 0) feel.bright--;
    if (feel.mosaic > 0) feel.mosaic--;
    feel.shake = feel.shake * 13 / 16;
    if (feel.shake < 4) feel.shake = 0;
}

static void parts_update(int frozen)
{
    for (int i = 0; i < PART_MAX; i++) {
        Particle *p = &parts[i];
        if (!p->life) continue;
        int x = p->x / 16, y = p->y / 16, age = p->max - p->life;
        switch (p->kind) {
        case PK_BIG_GROW:
            big_spr(x, y, p->fx, p->bank, 96 + age * 26, 96 + age * 26);
            break;
        case PK_RING_GROW:
            fx_spr_aff(x, y, FX_RING, p->bank, 128 + age * 24, 0);
            break;
        default:
            if (p->life > 3 || (p->life & 1)) fx_spr(x, y, p->fx, p->bank);
            break;
        }
        if (frozen) continue;
        p->x = (s16)(p->x + p->vx);
        p->y = (s16)(p->y + p->vy);
        p->vy = (s16)(p->vy + p->grav);
        p->life--;
    }
    fx_coarse = 1;
    for (int i = 0; i < P3_MAX; i++) {
        P3 *p = &p3s[i];
        if (!p->life) continue;
        int x = p->x >> 4, y = p->y >> 4, z = p->z >> 4, age = p->max - p->life;
        int ref = z > (pair_w3_side_z(SIDE_ALLY) + pair_w3_side_z(SIDE_ENEMY)) / 2 ? SIDE_ENEMY : SIDE_ALLY;
        int mul = (p->flags & P3_SHRINK) && p->life < 7 ? 64 + p->life * 28 : 256;
        if (p->flags & P3_FLAT) {
            ring3(x, y, z, 4 + age * 3, p->fx, p->bank, p->rot, 1);
        } else {
            if ((p->flags & P3_SHADOW) && y > 2) shadow3(x, z, 150, y);
            if (p->flags & P3_BIG) big3(x, y, z, p->fx, p->bank, mul, p->rot, ref);
            else if (p->flags & P3_TUMBLE) fx3t(x, y, z, p->fx, p->bank, (tumble(p->rot * 2, 64) * mul) >> 8, mul, p->rot, ref);
            else fx3(x, y, z, p->fx, p->bank, mul, p->rot, ref);
        }
        if (frozen) continue;
        p->x = (s16)(p->x + p->vx);
        p->y = (s16)(p->y + p->vy);
        p->z = (s16)(p->z + p->vz);
        p->vy = (s16)(p->vy - p->grav);
        p->rot = (u8)(p->rot + p->vrot);
        int floor = w3_floor(p->z >> 4) << 4;
        if (p->y < floor && (p->flags & P3_BOUNCE)) {
            p->y = (s16)floor;
            if (p->vy < -10) {
                p->vy = (s16)(-p->vy * 2 / 5);
                p->vrot = (s8)(p->vrot / 2);
            } else {
                p->vy = 0;
                p->vrot = 0;
            }
            p->vx = (s16)(p->vx * 3 / 4);
            p->vz = (s16)(p->vz * 3 / 4);
        } else if (p->y < -16 * 24) {
            p->life = 1;                  /* fell out of sight */
        }
        p->life--;
    }
    fx_coarse = 0;
}

/* Advance one frame and push particle sprites. Returns 0 when finished. */
static int anim_step(int frozen);

static int anim_update(void)
{
    int frozen = feel.hitstop > 0;
    anim_frozen = frozen;
    if (!anim_nodraw) {
        anim_frame++;
        a3_frame_begin();
        a3_cyc_reset();
    }
    int ret = anim_step(frozen);
    /* the camera: what the kind asked for plus the decaying punch-in */
    a3_cam_zoom += feel.zoom;
    /* Keep afterimages strictly on plain 1x sprites: double-size affine afterimages
     * burn 2x266=532 extra cycles/line in battle_draw_battlers() before the foe. */
    if (anim.afterimage) {
        int s = anim.side;
        if (battle.pair || a3_cam_moved() || feel.sx[s] != 256 || feel.sy[s] != 256) {
            anim.afterimage = 0;
        } else {
            anim.scale_x[s] = anim.scale_y[s] = 256;
        }
    }
    parts_update(frozen);
    anim_frozen = 0;
    if (!a3_defer_back) a3_flush_back();
    return ret;
}

static int anim_step(int frozen)
{
    /* this frame's shake offset */
    int amp = feel.shake / 16;
    if (anim_nodraw) {
        /* not shown: keep the offset of the last drawn frame */
    } else if (amp) {
        int s = (anim_frame & 1) ? amp : -amp;
        if (feel.shake_v) {
            shake_y = s;
            shake_x = (anim_frame & 2) ? amp / 3 : -amp / 3;
        } else {
            shake_x = s;
            shake_y = (anim_frame & 2) ? amp / 3 : -amp / 3;
        }
    } else {
        shake_x = shake_y = 0;
    }
    if (!frozen) feel_update();
    else feel.hitstop--;
    if (!anim.active) {
        anim_reset_offsets();
        return 0;
    }
    anim_reset_offsets();
    switch (anim.mode) {
    case ANIM_MOVE: anim_move_frame(); break;
    case ANIM_SHORT: anim_short_frame(); break;
    case ANIM_MISS: anim_miss_frame(); break;
    case ANIM_STAT: anim_stat_frame(); break;
    case ANIM_STATUS: anim_status_frame(); break;
    case ANIM_TRAIT: anim_trait_frame(); break;
    case ANIM_REACT: anim_react_frame(); break;
    case ANIM_LEGEND: anim_legend_frame(); break;
    }
    if (feel.mosaic > anim.mosaic) anim.mosaic = feel.mosaic;
    if (frozen) return 1;
    anim.t++;
    if (anim.t >= anim.dur) {
        anim.active = 0;
        return 0;
    }
    return 1;
}

/* Everything settled (for events that wait on the animation). */
static int anim_busy(void)
{
    return anim.active || feel.hitstop > 0;
}

static void anim_clear(void)
{
    anim.active = 0;
    anim_reset_offsets();
    parts_clear();
    for (int s = 0; s < BATTLE_ACTORS; s++) {
        feel.flash[s] = 0;
        feel.sx[s] = feel.sy[s] = 256;
        feel.vx[s] = feel.vy[s] = 0;
        feel.kb[s] = 0;
    }
    feel.hitstop = 0;
    feel.shake = 0;
    feel.bright = 0;
    feel.mosaic = 0;
    feel.bg_amount = 0;
    feel.zoom = 0;
    shake_x = shake_y = 0;
    a3_cam_x = a3_cam_y = 0;
    a3_cam_zoom = 256;
    a3_back_n = 0;
    a3_layer_back = 0;
}
