"""NORTH & SNOW: Frosthollow, Frostpine and Rime Hall. A crystalline
celesta and oboe theme over warm choir, sub bass and winter wind."""

from musiclib import arp, bass, ch, grid, pad, song

INTRO = "Bb | Eb"
LOOP = """Eb | Bb/D | Cm | Ab |
          Eb | Ab | Bb | Bb7 |
          Cm | Gm | Ab | Eb |
          Fm | Bb | Eb Ab | Bb"""

MELODY = """
    r1 | r2 r4 o4 b-4 |
    L
    ; A: clear frost in the pines
    o5 g4. f8 e-4 <b-4 | o5 f4. e-8 d4 <b-4 | o5 e-4 g4 c4 e-4 | o5 c2 <a-4 >c4 |
    o5 g4. f8 e-4 <b-4 | o5 c4 e-4 a-4 c4 | o5 f4. e-8 d4 <b-4 | o5 f2. r4 |
    ; B: high over the ridge
    o5 g4 e-8 g8 >c4 <g4 | o5 g4 d8 g8 b-4 g4 | o5 e-4 c8 e-8 a-4 e-4 | o5 g2 e-4 <b-4 |
    o5 c4 f4 a-4 f4 | o5 d4 f4 b-4 d4 | o5 e-4 <b-4 >c4 <a-4 | o5 f4 d4 <b-4 >d4 |
"""

OBOE = """
    r1 | r1 |
    L
    o4 g2 e-2 | o4 d2 f2 | o4 g2 e-2 | o4 e-2 c2 |
    o4 g2 e-2 | o4 e-2 a-2 | o4 d2 f2 | o4 d2 <b-2 |
    o4 e-2 g2 | o4 d2 g2 | o4 c2 e-2 | o4 e-2 g2 |
    o4 f2 c2 | o4 d2 f2 | o4 e-2 c2 | o4 d2 <b-2 |
"""

PAD_I = pad(INTRO, voices=2, center=60)
PAD_L = pad(LOOP, voices=2, center=60)
WIND = "o5 c1 | o5 d1 | L o5 c1^1 | o5 d1^1 | o5 e-1^1 | o5 d1^1 | o5 c1^1 | o4 b-1^1 | o5 c1^1 | o5 d1^1 |"

song("SNOW", "Frostpine Peaks", tempo=9, chords=LOOP, level=0.86, channels=[
    ch("lead", "celesta", MELODY, vol=96, gate=7, check=True),
    ch("bell", "glock", "r1 | r1 | L " + arp(LOOP, "0312", step=48, center=72), vol=46, gate=8),
    ch("oboe", "oboe", OBOE, vol=54, gate=7),
    ch("bass", "sub", bass(INTRO, "whole", low=34) + " L " + bass(LOOP, "half", low=34), vol=88, gate=8),
    ch("pad", "choir", PAD_I[0] + " L " + PAD_L[0], vol=42, gate=8),
    ch("pad2", "choir", PAD_I[1] + " L " + PAD_L[1], vol=38, gate=8),
    ch("wind", "wind", WIND, vol=24, gate=8),
    ch("bells", "drums", grid(16, 2, I="x...............", X="........o.......") + " L " +
       grid(16, 16, I="x.......o.......", X="....o.......o..."), vol=80),
])
