"""SAFFRON DUNES & SUNWELL: warm desert mirage theme in D minor/Phrygian-touched
colours. Expressive oboe lead over shimmering harp, flute echoes, plucked bass
and sunlit hand-percussion."""

from musiclib import arp, bass, ch, grid, pad, song

INTRO = "A7 | Dm"
LOOP = """Dm | C | Bb | A7 |
          Dm | C | Gm | A7 |
          Bb | C | Dm | F |
          Gm | Dm | Bb C | A7"""

MELODY = """
    r1 | r2 r4 o4 a8 >c+8 |
    L
    ; A: mirage over saffron ridges
    o5 d4. c8 <a4 >f4 | o5 e4. d8 c4 <g4 | o5 d4. c8 <b-4 >f4 | o5 e4 c+4 <a4 >c+4 |
    o5 d4 <a8 >d8 f4 e8 d8 | o5 e4 c8 e8 g4 e4 | o5 d4 <b-8 >d8 g4 d4 | o5 e2 c+4 r4 |
    ; B: oasis cistern bells & warm wind
    o5 f4 d8 f8 b-4 f4 | o5 e4 c8 e8 g4 e4 | o5 d4 <a8 >d8 f4 d4 | o5 c4 <a8 >c8 f4 c4 |
    o5 d4 <b-8 >d8 g4 d4 | o5 f4 d8 f8 a4 f4 | o5 d4 <b-4 >e4 c4 | o5 c+4 <a4 >e4 c+4 |
"""

FLUTE = """
    r1 | r1 |
    L
    r1 | o5 c2 g2 | o4 b-2 f2 | o4 a2 e2 |
    r1 | o5 c2 g2 | o4 b-2 d2 | o4 a4 g4 e4 c+4 |
    o5 d2 f2 | o5 c2 e2 | o4 a2 d2 | o4 a2 c2 |
    o4 b-2 d2 | o4 a2 d2 | o4 b-2 c2 | o4 a2 e2 |
"""

PAD_I = pad(INTRO, voices=2, center=58)
PAD_L = pad(LOOP, voices=2, center=58)

song("DESERT", "Saffron Dunes", tempo=8, chords=LOOP, level=0.92, channels=[
    ch("lead", "oboe", MELODY, vol=94, gate=7, check=True),
    ch("flute", "flute", FLUTE, vol=54, gate=7),
    ch("harp", "harp", arp(INTRO, "0123", step=24, center=62) + " L " + arp(LOOP, "0213", step=12, center=64),
       vol=56, gate=8),
    ch("bass", "bass_pluck", bass(INTRO, "half", low=34) + " L " + bass(LOOP, "pulse", low=34), vol=96, gate=6),
    ch("pad", "warm", PAD_I[0] + " L " + PAD_L[0], vol=36, gate=8),
    ch("pad2", "warm", PAD_I[1] + " L " + PAD_L[1], vol=32, gate=8),
    ch("toms", "drums", grid(16, 2, J="x.....o...x.....") + " L " +
       grid(16, 16, J="x.....x...o.....", M="....x.......o...", T="..............x."), vol=90),
    ch("shaker", "drums", grid(16, 2, X="..x...x...x...x.") + " L " +
       grid(16, 16, X="x.o.x.o.x.o.x.o.", B="....o.......x..."), vol=86),
])
