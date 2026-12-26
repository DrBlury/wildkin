"""RESONANCE WORKS & WORKSHOPS: playful clockwork invention in Bb major.
Crisp celesta and clarinet interplay over ticking marimba 16ths, plucked
bass, soft organ chords and precision woodblock percussion."""

from musiclib import arp, bass, ch, grid, pad, song

INTRO = "F7 | Bb"
LOOP = """Bb | F/A | Gm | Eb |
          Cm | F7 | Bb | F7 |
          Gm | Dm | Eb | Bb |
          Cm | F7 | Bb Eb | F7"""

MELODY = """
    r1 | r2 r4 o4 f8 a8 |
    L
    ; A: turning gears & humming coils
    o5 b-4 f8 b-8 >d4 <b-4 | o5 a4 f8 a8 >c4 <a4 | o5 g4 d8 g8 b-4 g4 | o5 g4 e-4 <b-4 >e-4 |
    o5 e-4 c8 e-8 g4 e-4 | o5 f4 c8 f8 a4 f4 | o5 d2 <b-4 >f4 | o5 c2 <a4 >c4 |
    ; B: tuning the Loom
    o5 b-4 g8 b-8 >d4 <b-4 | o5 a4 f8 a8 >d4 <a4 | o5 g4 e-8 g8 b-4 g4 | o5 f2 d4 <b-4 |
    o5 e-4 c8 e-8 g4 e-4 | o5 f4 c8 f8 a4 f4 | o5 d4 <b-4 >g4 e-4 | o5 f4 c4 <a4 >c4 |
"""

CLARINET = """
    r1 | r1 |
    L
    o4 f2 d2 | o4 f2 c2 | o4 d2 g2 | o4 e-2 g2 |
    o4 g2 e-2 | o4 a2 f2 | o4 f2 d2 | o4 f2 c2 |
    o4 g2 d2 | o4 f2 d2 | o4 e-2 g2 | o4 d2 f2 |
    o4 g2 e-2 | o4 a2 f2 | o4 f2 g2 | o4 a2 f2 |
"""

PAD_I = pad(INTRO, voices=2, center=60)
PAD_L = pad(LOOP, voices=2, center=60)

song("WORKSHOP", "Resonance Works", tempo=7, chords=LOOP, level=0.86, channels=[
    ch("lead", "celesta", MELODY, vol=90, gate=7, check=True),
    ch("clarinet", "clarinet", CLARINET, vol=62, gate=7),
    ch("marimba", "marimba", arp(INTRO, "0213", step=12, center=64) + " L " +
       arp(LOOP, "0213", step=12, center=64), vol=48, gate=6),
    ch("bass", "bass_pluck", bass(INTRO, "rf4", low=34) + " L " + bass(LOOP, "rf4", low=34), vol=96, gate=6),
    ch("pad", "organ", PAD_I[0] + " L " + PAD_L[0], vol=38, gate=8),
    ch("pad2", "warm", PAD_I[1] + " L " + PAD_L[1], vol=42, gate=8),
    ch("clock", "drums", grid(16, 2, J="x.......x.......", W="....x.......x...") + " L " +
       grid(16, 16, J="x.......x.......", W="....x...o...x...", R="..o.......o....."), vol=72),
    ch("tick", "drums", grid(16, 2, X="..x...x...x...x.") + " L " +
       grid(16, 16, I="x...............", X="..x.o.x...x.o.x."), vol=72),
])
