"""COAST & HARBOR: Port Brine, Saltwind, Gull Isle and the open sea.
An accordion and flute sea-breeze tune over guitar arpeggios and shaker."""

from musiclib import arp, bass, ch, grid, pad, song

INTRO = "D | G"
LOOP = """G | D | Em | C |
          G | C | D | D7 |
          Em | Bm | C | G |
          Am | D | G C | D"""

MELODY = """
    r1 | r2 r4 o4 b8 >c8 |
    L
    ; A: salt wind over the quay
    o5 d4 <b8 >d8 g4 d4 | o5 f+4 e8 d8 a4 f+4 | o5 g4. f+8 e4 <b4 | o5 c4 e4 g4 e4 |
    o5 d4 <b8 >d8 g4 d4 | o5 e4 g4 c4 e4 | o5 d4. c8 <a4 >d4 | o5 d2. r4 |
    ; B: out past the breakwater
    o5 g4 e8 g8 b4 g4 | o5 f+4 d8 f+8 b4 f+4 | o5 e4 g4 c4 e4 | o5 d2 <b4 g4 |
    o5 c4 <a8 >c8 e4 c4 | o5 d4 <a8 >d8 f+4 d4 | o5 g4 d4 e4 c4 | o5 d4 c8 <b8 a4 f+4 |
"""

FLUTE = """
    r1 | r1 |
    L
    r1 | r1 | o4 b2 g2 | o4 e2 g2 |
    r1 | r1 | o4 f+2 a2 | o4 f+4 d4 c4 <a4 |
    o4 g2 b2 | o4 f+2 d2 | o4 g2 e2 | o4 g2 d2 |
    o4 e2 c2 | o4 f+2 a2 | o4 b2 g2 | o4 f+2 d2 |
"""

PAD_I = pad(INTRO, voices=2, center=60)
PAD_L = pad(LOOP, voices=2, center=60)

song("COAST", "Saltwind Harbor", tempo=7, chords=LOOP, level=1.00, channels=[
    ch("lead", "accordion", MELODY, vol=94, gate=7, check=True),
    ch("flute", "flute", FLUTE, vol=62, gate=7),
    ch("guitar", "guitar", arp(INTRO, "0123", step=24, center=60) + " L " + arp(LOOP, "0123", step=24, center=60),
       vol=64, gate=8),
    ch("bass", "bass_pluck", bass(INTRO, "rf4", low=36) + " L " + bass(LOOP, "pulse", low=36), vol=92, gate=6),
    ch("pad", "warm", PAD_I[0] + " L " + PAD_L[0], vol=36, gate=8),
    ch("pad2", "warm", PAD_I[1] + " L " + PAD_L[1], vol=32, gate=8),
    ch("drums", "drums", grid(16, 2, J="x.......x.......") + " L " +
       grid(16, 16, J="x.....x...x.....", R="....x.......x..."), vol=90),
    ch("perc", "drums", grid(16, 2, X="..x...x...x...x.") + " L " +
       grid(16, 16, X="x.o.x.o.x.o.x.o.", B="....o.......x..."), vol=86),
])
