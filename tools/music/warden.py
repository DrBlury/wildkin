"""WARDEN BOUTS: spirited C minor trainer duel. Bold square & trumpet tandem
over sparkling chip arpeggios, punchy brass stabs, driving synth bass and
tight energetic percussion."""

from musiclib import arp, bass, ch, grid, pad, song, PPQ

INTRO = "G | G7"
LOOP = """Cm | Bb | Ab | G7 |
          Cm | Fm | Bb | G7 |
          Ab | Bb | Cm | Eb |
          Fm | G | Ab Bb | G7"""

MELODY = """
    o4 g16 a-16 g16 f+16 g16 b16 >d16 f16 g8 f8 e-8 d8 | o5 g2 f4 d4 |
    L
    ; A: warden's challenge
    o5 c4 <g8 >c8 e-4 g4 | o5 f4. e-8 d4 <b-4 | o5 e-4 c8 e-8 a-4 e-4 | o5 d2 <b4 g4 |
    o5 c4 <g8 >c8 e-4 g4 | o5 a-4. g8 f4 c4 | o5 f4 d8 f8 b-4 f4 | o5 g2 d4 <b4 |
    ; B: pressing the advantage
    o5 e-4 c8 e-8 a-4 e-4 | o5 f4 d8 f8 b-4 f4 | o5 g4 e-8 g8 >c4 <g4 | o5 b-2 g4 e-4 |
    o5 a-4 f8 a-8 >c4 <a-4 | o5 g4 d8 g8 b4 g4 | o5 e-4 c4 f4 d4 | o5 g4 d4 <b4 >d4 |
"""

HARMONY = """
    r1 | r2 o4 b4 g4 |
    L
    o4 g2 e-2 | o4 f2 d2 | o4 c2 e-2 | o4 g2 d2 |
    o4 g2 e-2 | o4 f2 c2 | o4 d2 f2 | o4 d2 <b2 |
    o4 c2 e-2 | o4 d2 f2 | o4 e-2 g2 | o4 g2 e-2 |
    o4 f2 c2 | o4 g2 d2 | o4 e-2 f2 | o4 d2 <b2 |
"""

STAB = [PPQ * 3 // 2, PPQ * 3 // 2, PPQ]
PAD_I = pad(INTRO, voices=2, center=60, rhythm=STAB)
PAD_L = pad(LOOP, voices=2, center=60, rhythm=STAB)

song("WARDEN", "Warden's Trial", tempo=5.5, chords=LOOP, level=0.93, channels=[
    ch("lead", "square", MELODY, vol=96, gate=7, check=True),
    ch("brass_lead", "trumpet", HARMONY, vol=54, gate=6),
    ch("bass", "synth_bass", bass(INTRO, "drive16", low=34) + " L " + bass(LOOP, "oct8", low=34),
       vol=98, gate=5),
    ch("arp", "chip_arp", arp(INTRO, "0123", step=12, center=67) + " L " + arp(LOOP, "0213", step=12, center=67),
       vol=44, gate=6),
    ch("stab1", "brass", PAD_I[0] + " L " + PAD_L[0], vol=42, gate=5),
    ch("stab2", "brass", PAD_I[1] + " L " + PAD_L[1], vol=38, gate=5),
    ch("drums", "drums", grid(16, 1, K="x...x...x...x...") + grid(16, 1, S="x.x.x.x.xxxxXXXX") +
       " L " + grid(16, 15, K="x.....x...x.....", S="....x.......x..o") +
       grid(16, 1, K="x.....x...x.....", S="....x...x.x.xxxx"), vol=96),
    ch("hats", "drums", grid(16, 1, C="x...............") + grid(16, 1, H="................") + " L " +
       grid(16, 1, C="x...............", H="..x.x.x.x.x.x.x.") + grid(16, 15, H="x.o.x.o.x.o.x.o."), vol=94),
])
