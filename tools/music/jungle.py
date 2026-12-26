"""ROOTCOIL JUNGLE & CANOPY HEARTH: lush tropical adventure in G Mixolydian.
Bouncy marimba lead with soaring flute call-and-response, pizzicato rhythms,
warm groove bass, woodblock and rainforest drums."""

from musiclib import arp, bass, ch, grid, pad, song

INTRO = "F | G"
LOOP = """G | F | C | G |
          G | F | C | D |
          Em | C | G | D |
          C | Em | F D | G"""

MELODY = """
    r1 | r2 r4 o4 b8 >d8 |
    L
    ; A: sunlight through woven roots
    o5 d4 <b8 >d8 g4 d4 | o5 c4 <a8 >c8 f4 c4 | o5 e4 c8 e8 g4 e4 | o5 d2 <b4 >d4 |
    o5 g4 d8 g8 b4 g4 | o5 f4 c8 f8 a4 f4 | o5 e4 c8 e8 g4 e4 | o5 f+2 d4 r4 |
    ; B: swinging across the canopy
    o5 g4 e8 g8 b4 g4 | o5 e4 c8 e8 g4 e4 | o5 d4 <b8 >d8 g4 d4 | o5 f+4 d8 f+8 a4 f+4 |
    o5 e4 c8 e8 g4 e4 | o5 g4 e8 g8 b4 g4 | o5 f4 c4 f+4 d4 | o5 g2 d4 r4 |
"""

FLUTE = """
    r1 | r1 |
    L
    r1 | o5 c2 f2 | o5 e2 g2 | o5 d2 <b2 |
    r1 | o5 f2 c2 | o5 e2 c2 | o5 d4 c4 <a4 f+4 |
    o5 b2 g2 | o5 g2 e2 | o5 g2 d2 | o5 a2 f+2 |
    o5 g2 e2 | o5 b2 g2 | o5 a2 f+2 | o5 g2 d2 |
"""

PAD_I = pad(INTRO, voices=2, center=60)
PAD_L = pad(LOOP, voices=2, center=60)

song("JUNGLE", "Rootcoil Canopy", tempo=7.5, chords=LOOP, level=0.92, channels=[
    ch("lead", "marimba", MELODY, vol=104, gate=7, check=True),
    ch("flute", "flute", FLUTE, vol=62, gate=7),
    ch("pizz", "pizz", arp(INTRO, "0121", step=24, center=60) + " L " + arp(LOOP, "0212", step=24, center=60),
       vol=64, gate=6),
    ch("bass", "finger_bass", bass(INTRO, "rf4", low=36) + " L " + bass(LOOP, "pulse", low=36), vol=98, gate=6),
    ch("pad", "warm", PAD_I[0] + " L " + PAD_L[0], vol=36, gate=8),
    ch("pad2", "warm", PAD_I[1] + " L " + PAD_L[1], vol=32, gate=8),
    ch("toms", "drums", grid(16, 2, J="x.......x.......") + " L " +
       grid(16, 16, J="x.....x...o.....", M="....x.......o...", T="..o.......x....."), vol=92),
    ch("canopy", "drums", grid(16, 2, X="..x...x...x...x.") + " L " +
       grid(16, 16, X="x.o.x.o.x.o.x.o.", W="....x.......o...", U="..........o....."), vol=86),
])
