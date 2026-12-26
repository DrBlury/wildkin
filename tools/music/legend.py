"""LEGEND BOUT: urgent E minor storm anthem for legendary encounters.
Violin lead, brass stabs, fast chip arpeggio, choir, timpani and driving drums."""

from musiclib import arp, bass, ch, grid, pad, song, PPQ

INTRO = "B | B7"
LOOP = """Em | C | D | Em |
          Em | C | Am | B |
          C | D | Em | G |
          Am | B | Em C | B7"""

MELODY = """
    o4 b16 >c16 <b16 a+16 b16 >c16 d16 e16 f+16 g16 a16 b16 >c8 r8 | o5 e2 d+4 <b4 |
    L
    ; A: stormfront breaks
    o5 e4. <b8 >g4 f+8 e8 | o5 e4 d8 c8 e4 g4 | o5 f+4. e8 d4 a4 | o5 b2. r4 |
    o5 g4. f+8 e4 b4 | o5 c4 <g8 >c8 e4 g4 | o5 a4. g8 e4 c4 | o5 d+2 <b4 f+4 |
    ; B: soaring through lightning
    o5 g8 a8 b8 >c8 <g4 e4 | o5 f+8 g8 a8 b8 f+4 d4 | o5 e8 f+8 g8 f+8 e4 <b4 | o5 g4 d4 b4 g4 |
    o5 c4 e4 a4 g4 | o5 f+4 d+4 <b4 >f+4 | o5 g4 e4 g4 e4 | o5 f+4 d+4 <b4 a4 |
"""

STAB = [PPQ * 3 // 2, PPQ * 3 // 2, PPQ]
PAD_I = pad(INTRO, voices=2, center=60, rhythm=STAB)
PAD_L = pad(LOOP, voices=2, center=60, rhythm=STAB)
TIMP = "o2 [b16]16 | [b16]8 b4 b4 | L " + bass(LOOP, "half", low=35)

song("LEGEND", "Brink of the Storm", tempo=5, chords=LOOP, level=0.88, channels=[
    ch("lead", "violin", MELODY, vol=94, gate=7, check=True),
    ch("arp", "chip_arp", arp(INTRO, "0123", step=12, center=67) + " L " + arp(LOOP, "0213", step=12, center=67),
       vol=42, gate=6),
    ch("bass", "synth_bass", bass(INTRO, "drive16", low=35) + " L " + bass(LOOP, "gallop", low=35),
       vol=94, gate=5),
    ch("brass", "trumpet", PAD_I[0] + " L " + PAD_L[0], vol=46, gate=5),
    ch("choir", "choir", PAD_I[1] + " L " + PAD_L[1], vol=42, gate=8),
    ch("timpani", "timpani", TIMP, vol=80, gate=8),
    ch("drums", "drums", grid(16, 1, S="x.x.x.x.x.x.x.x.") + grid(16, 1, S="xxxxxxxxXXXXXXXX") +
       " L " + grid(16, 7, K="x..x..x...x..x..", S="....x.......x...") +
       grid(16, 1, K="x..x..x...x.....", S="....x...x.x.xxxx") +
       grid(16, 7, K="x..x..x...x..x..", S="....x.......x...") +
       grid(16, 1, K="x.....x.....x...", S="....x...xxxxXXXX"), vol=92),
    ch("hats", "drums", grid(16, 2, H="................") + " L " +
       grid(16, 1, C="x...............", H="..x.x.x.x.x.x.x.") + grid(16, 7, H="x.x.x.x.x.x.x.x.") +
       grid(16, 1, C="x...............", H="..x.x.x.x.x.x.x.") + grid(16, 7, H="x.x.x.x.x.x.x.x."), vol=90),
])
