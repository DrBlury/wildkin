"""EVOLUTION CEREMONY (Kindling Bloom): bright ascending wonder in G major.
Pulsing celesta & harp arpeggios, soaring violin melody, warm choir swells
and sparkling chimes for a kin's transformation."""

from musiclib import arp, bass, ch, grid, pad, song

INTRO = "D | D7"
LOOP = """G | D/F# | Em | C |
          G | C | Am | D7 |
          Em | Bm | C | G |
          Am | D | G C | D7"""

MELODY = """
    o5 d4. <a8 >d4 f+4 | o5 a2 f+4 d4 |
    L
    ; A: kernel pulsing with light
    o5 g4 d8 g8 b4 g4 | o5 f+4 d8 f+8 a4 f+4 | o5 e4 <b8 >e8 g4 e4 | o5 g2 e4 c4 |
    o5 d4 <b8 >d8 g4 d4 | o5 e4 c8 e8 g4 e4 | o5 c4 <a8 >c8 e4 c4 | o5 f+2 d4 r4 |
    ; B: blooming into a new form
    o5 g4 e8 g8 b4 g4 | o5 f+4 d8 f+8 b4 f+4 | o5 e4 c8 e8 g4 e4 | o5 d2 <b4 g4 |
    o5 c4 <a8 >c8 e4 c4 | o5 d4 <a8 >d8 f+4 d4 | o5 g4 d4 e4 c4 | o5 f+4 d4 <a4 >c4 |
"""

PAD_I = pad(INTRO, voices=2, center=62)
PAD_L = pad(LOOP, voices=2, center=62)

song("EVOLVE", "Kindling Bloom", tempo=6.5, chords=LOOP, level=0.98, channels=[
    ch("lead", "violin", MELODY, vol=92, gate=7, check=True),
    ch("celesta", "celesta", arp(INTRO, "0123", step=12, center=71) + " L " +
       arp(LOOP, "012321", step=12, center=71), vol=58, gate=7),
    ch("harp", "harp", arp(INTRO, "0212", step=24, center=60) + " L " +
       arp(LOOP, "0212", step=24, center=60), vol=60, gate=8),
    ch("bass", "finger_bass", bass(INTRO, "root4", low=36) + " L " + bass(LOOP, "rf4", low=36), vol=92, gate=6),
    ch("pad", "choir", PAD_I[0] + " L " + PAD_L[0], vol=40, gate=8),
    ch("pad2", "strings", PAD_I[1] + " L " + PAD_L[1], vol=36, gate=8),
    ch("timpani", "timpani", "o2 d2 a2 | d4 d4 a4 d4 | L " + bass(LOOP, "half", low=36), vol=66, gate=8),
    ch("chimes", "drums", grid(16, 2, I="x.......o.......") + " L " +
       grid(16, 16, I="x.......o.......", X="..o...o...o...o."), vol=84),
])
