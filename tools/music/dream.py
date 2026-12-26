"""DREAM & MOONVEIL: Dreamspire, Moonveil, Mistfen and Mirror Hall.
Shimmering flute, harp arpeggios, music box and soft choir."""

from musiclib import arp, bass, ch, grid, pad, song

INTRO = "Dmaj7 | E"
LOOP = """A | E/G# | F#m7 | Dmaj7 |
          A | Dmaj7 | Bm7 | E7 |
          F#m | C#m | Dmaj7 | A |
          Bm7 | E7 | A D | E"""

MELODY = """
    r1 | r2 r4 o5 e4 |
    L
    ; A: drifting through silver mist
    o5 c+4. <b8 a4 >c+4 | o5 e4. d8 <b4 >e4 | o5 c+4 <a8 >c+8 f+4 c+4 | o5 a2 f+4 d4 |
    o5 e4. c+8 <a4 >e4 | o5 f+4 d8 f+8 a4 f+4 | o5 d4. c+8 <b4 >d4 | o5 e2. r4 |
    ; B: lantern light on still water
    o5 f+4 c+8 f+8 a4 f+4 | o5 e4 <b8 >e8 g+4 e4 | o5 d4 <a8 >d8 f+4 d4 | o5 e2 c+4 <a4 |
    o5 d4 <b8 >d8 f+4 d4 | o5 e4 <b8 >e8 g+4 e4 | o5 c+4 <a4 >d4 <f+4 | o5 b4 g+4 e4 <b4 |
"""

CHIME = """
    r1 | r1 |
    L
    o5 a2 e2 | o5 g+2 e2 | o5 a2 f+2 | o5 a2 f+2 |
    o5 e2 c+2 | o5 a2 f+2 | o5 f+2 d2 | o5 g+2 e2 |
    o5 a2 f+2 | o5 g+2 e2 | o5 f+2 d2 | o5 e2 c+2 |
    o5 f+2 d2 | o5 g+2 e2 | o5 e2 f+2 | o5 g+2 e2 |
"""

PAD_I = pad(INTRO, voices=2, center=60)
PAD_L = pad(LOOP, voices=2, center=60)

song("DREAM", "Moonveil Dream", tempo=9, chords=LOOP, level=0.76, channels=[
    ch("lead", "whistle", MELODY, vol=90, gate=7, check=True),
    ch("chime", "musicbox", CHIME, vol=54, gate=7),
    ch("harp", "harp", arp(INTRO, "012321", step=24, center=62) + " L " + arp(LOOP, "012321", step=24, center=62),
       vol=66, gate=8),
    ch("bass", "sub", bass(INTRO, "whole", low=33) + " L " + bass(LOOP, "half", low=33), vol=84, gate=8),
    ch("pad", "choir", PAD_I[0] + " L " + PAD_L[0], vol=40, gate=8),
    ch("pad2", "pad", PAD_I[1] + " L " + PAD_L[1], vol=36, gate=8),
    ch("warm", "warm", bass(INTRO, "whole", low=57) + " L " + bass(LOOP, "whole", low=57), vol=34, gate=8),
    ch("bells", "drums", grid(16, 2, I="x...............", U="........o.......") + " L " +
       grid(16, 16, I="x...............", U="....o.......o..."), vol=78),
])
