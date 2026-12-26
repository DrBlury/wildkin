"""WILLOW ACRE & FARMHOUSE: a warm sunlit pastoral waltz in C major.
Fiddle lead with a whistled counterline, rolling acoustic guitar, soft
walking waltz bass and brushed percussion."""

from musiclib import arp, bass, ch, grid, pad, song

INTRO = "G7 | C"
LOOP = """C | G/B | Am | Em |
          F | C | Dm7 | G7 |
          C | G/B | Am | F |
          C | G7 | C | C"""

MELODY = """
    r2. | r2 o5 c4 |
    L
    ; A: morning dew across the plots
    o5 e4 g4 e4 | o5 d4. c8 <b4 | o5 c4 e4 a4 | o5 g2 e4 |
    o5 f4 a4 f4 | o5 e4 g4 c4 | o5 d4 f4 a4 | o5 g2. |
    ; B: warm hearth & harvest
    o5 g4 e4 c4 | o5 d4 g4 d4 | o5 e4 c4 <a4 | o5 c2 a4 |
    o5 g4 e4 c4 | o5 d4 f4 <b4 | o5 c2 e4 | o5 c2. |
"""

WHISTLE = """
    r2. | r2. |
    L
    r2. | r2. | o5 e2 c4 | o5 e2 <b4 |
    o5 c2 a4 | o5 c2 g4 | o5 f2 d4 | o5 d2 <b4 |
    o5 e2 g4 | o5 g2 d4 | o5 c2 e4 | o5 f2 c4 |
    o5 e2 g4 | o5 f2 d4 | o5 e2 g4 | o5 e2. |
"""

PAD_I = pad(INTRO, voices=2, center=60, beats=3)
PAD_L = pad(LOOP, voices=2, center=60, beats=3)

song("FARM", "Willow Acre", tempo=8.5, beats=3, chords=LOOP, level=0.98, channels=[
    ch("lead", "violin", MELODY, vol=94, gate=7, check=True),
    ch("whistle", "whistle", WHISTLE, vol=54, gate=7),
    ch("guitar", "guitar", arp(INTRO, "012321", step=24, center=60, beats=3) + " L " +
       arp(LOOP, "012321", step=24, center=60, beats=3), vol=66, gate=8),
    ch("bass", "finger_bass", bass(INTRO, "waltz", low=36, beats=3) + " L " +
       bass(LOOP, "waltz", low=36, beats=3), vol=96, gate=6),
    ch("pad", "strings", PAD_I[0] + " L " + PAD_L[0], vol=36, gate=8),
    ch("pad2", "strings", PAD_I[1] + " L " + PAD_L[1], vol=32, gate=8),
    ch("drums", "drums", grid(12, 2, J="x...........") + " L " +
       grid(12, 16, J="x...........", Z="....o...x..."), vol=86),
    ch("chimes", "drums", grid(12, 2, X="....o...o...") + " L " +
       grid(12, 16, I="x...........", X="....o...o..."), vol=82),
])
