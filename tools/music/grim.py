"""GRIM & VOLCANIC: Ashen Fields, Duskmere and Cindermoor. A solemn
C minor march with clarinet, horn, pizzicato strings and timpani."""

from musiclib import arp, bass, ch, grid, pad, song

INTRO = "G7 | Cm"
LOOP = """Cm | Ab | Fm | G |
          Cm | Ab | Bb | G7 |
          Fm | Cm | Ab | G |
          Fm | G | Cm Ab | G"""

MELODY = """
    r1 | r2 r4 o4 g4 |
    L
    ; A: slow stride through the ash
    o5 c4 <g8 >c8 e-4 d4 | o5 c4 <a-4 >e-4 c4 | o5 f4. e-8 c4 <a-4 | o4 b2 g4 r4 |
    o5 c4 <g8 >c8 e-4 d4 | o5 c4 e-4 a-4 e-4 | o5 d4. c8 <b-4 >d4 | o4 b2 g4 r4 |
    ; B: embers under grey skies
    o5 f4 c8 f8 a-4 f4 | o5 e-4 c8 e-8 g4 e-4 | o5 c4 <a-8 >c8 e-4 c4 | o4 b4 >d4 g4 d4 |
    o5 f4. e-8 c4 <a-4 | o4 b4 >d4 g4 f4 | o5 e-4 c4 c4 <a-4 | o4 b4 g4 d4 <b4 |
"""

HORN = """
    r1 | r1 |
    L
    o4 e-2 g2 | o4 e-2 c2 | o4 c2 f2 | o4 d1 |
    o4 e-2 g2 | o4 e-2 c2 | o4 d2 f2 | o4 d1 |
    o4 c2 f2 | o4 c2 e-2 | o4 c2 e-2 | o4 d1 |
    o4 c2 f2 | o4 d2 g2 | o4 e-2 c2 | o4 d1 |
"""

PAD_I = pad(INTRO, voices=2, center=58)
PAD_L = pad(LOOP, voices=2, center=58)
TIMP = "o2 g1 | c2 g2 | L " + bass(LOOP, "half", low=36)

song("GRIM", "Ashen March", tempo=8, chords=LOOP, level=0.96, channels=[
    ch("lead", "clarinet", MELODY, vol=90, gate=7, check=True),
    ch("horn", "horn", HORN, vol=54, gate=8),
    ch("pizz", "pizz", arp(INTRO, "0121", step=24, center=58) + " L " + arp(LOOP, "0121", step=24, center=58),
       vol=58, gate=6),
    ch("bass", "tuba", bass(INTRO, "half", low=34) + " L " + bass(LOOP, "rf4", low=34), vol=84, gate=6),
    ch("pad", "strings", PAD_I[0] + " L " + PAD_L[0], vol=36, gate=8),
    ch("pad2", "strings", PAD_I[1] + " L " + PAD_L[1], vol=32, gate=8),
    ch("timpani", "timpani", TIMP, vol=78, gate=8),
    ch("drums", "drums", grid(16, 2, J="x.......x.......") + " L " +
       grid(16, 16, J="x.......x.o.....", Z="....x.......x..."), vol=88),
])
