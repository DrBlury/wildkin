"""LUMEN CITY: clockwork brass and marimba over a walking electric bass,
built for the eastern capital of gears and lanterns."""

from musiclib import arp, bass, ch, grid, pad, song

INTRO = "C7 | F"
LOOP = """F | C/E | Dm7 | Bb |
          F | Bb | Gm7 | C7 |
          F | A7 | Dm | Bb |
          Gm7 | C7 | F Bb | C7"""

MELODY = """
    r1 | r2 r4 o4 c8 d8 |
    L
    ; A: brisk clockwork fanfare
    o5 c4 <a8 >c8 f4 c4 | o5 e4. d8 c4 <g4 | o4 a4 >c4 f4 e4 | o5 d2. r4 |
    o5 c4 <a8 >c8 f4 a4 | o5 f4 e8 d8 d4 <b-4 | o4 b-4 >d4 g4 f4 | o5 e2. r4 |
    ; B: climbing through the spires
    o5 f4 c8 f8 a4 f4 | o5 g4 e8 g8 e4 c+4 | o5 d4. e8 f4 a4 | o5 f2 d4 <b-4 |
    o4 b-4 >d4 g4 f4 | o5 e4 g4 b-4 g4 | o5 f4 c4 d4 <b-4 | o5 c4 <b-8 a8 g4 e4 |
"""

COUNTER = """
    r1 | r1 |
    L
    o4 a2 f2 | o4 g2 e2 | o4 f2 a2 | o4 f2 d2 |
    o4 a2 c2 | o4 d2 f2 | o4 d2 g2 | o4 g2 e2 |
    o4 a2 f2 | o4 a2 e2 | o4 f2 d2 | o4 f2 d2 |
    o4 d2 g2 | o4 g2 e2 | o4 a2 f2 | o4 g2 c2 |
"""

PAD_I = pad(INTRO, voices=2, center=60)
PAD_L = pad(LOOP, voices=2, center=60)

song("CITY", "Lumen City", tempo=7, chords=LOOP, level=0.98, channels=[
    ch("lead", "trumpet", MELODY, vol=88, gate=6, check=True),
    ch("marimba", "marimba", arp(INTRO, "0212", step=12, center=65) + " L " + arp(LOOP, "0212", step=12, center=65),
       vol=66, gate=7),
    ch("counter", "clarinet", COUNTER, vol=48, gate=7),
    ch("bass", "finger_bass", bass(INTRO, "rf4", low=36) + " L " + bass(LOOP, "walk", low=36), vol=96, gate=6),
    ch("pad", "strings", PAD_I[0] + " L " + PAD_L[0], vol=36, gate=8),
    ch("pad2", "strings", PAD_I[1] + " L " + PAD_L[1], vol=32, gate=8),
    ch("drums", "drums", grid(16, 2, K="x.......x.......", R="....x.......x...") + " L " +
       grid(16, 16, K="x.......x.x.....", S="....x.......x..."), vol=92),
    ch("perc", "drums", grid(16, 2, B="..x...x...x...x.") + " L " +
       grid(16, 16, H="x.o.x.o.x.o.x.o.", B="....x.......x..."), vol=84),
])
