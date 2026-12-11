BLN-1 ready-made sets

Sets for BLN-1 on the M-VAVE FM-1. A set is a .dub1 file of pieces to play together, each piece whole (its sound as
it was made, and its name), with the set's own Mode, Transition, the sirens' knobs and Tune. The FM-1 comes with the
first two below: BLN-1 stores them at its first start, into the first empty set numbers (usually 1 and 2). Berlin 1
and Berlin 2 bring the twelve Berlin presets into your pieces; The Pieces brings back DUB-1's own eight.

How to use one:
- Hear it first in the emulator, in the browser: https://ugobriasco.github.io/bln-1/emu/ ("Hear a set": pick one
  of these, or choose the file).
- Send it to the FM-1 from the Sets page, https://ugobriasco.github.io/bln-1/sets/ (Chrome or Edge, the FM-1
  connected by USB and stopped): choose the file, pick a set number, Send, and answer GLO on the FM-1. Then Load it
  into your pieces, from the page or on the FM-1 itself (GLO twice, the Set page's KNOB 4, Load). Or from a computer: python3 tools/dub1_set.py send 1 sets/hauptraum.dub1
- Loading a set replaces your pieces 1 onwards (a set of five: 1 to 5); back up first (the Sets page's "Back up
  everything").

The sets:

hauptraum.dub1   "Hauptraum", 6 pieces: Klettern, Raster, Stahl, Rost, Tresor, Hart
    The main room at peak time: six Berlin presets climbing from 128 to 142 BPM, from Atlantik's endless climb
    through Robert Hood's minimal, Dettmann's functional and Ancient Methods' industrial to Jeff Mills' loop and
    Kobosil's hard techno. Set mode with Transition Mix 16: press PLAY and it plays itself, about 40 minutes, each
    song's outro mixed into the next over 16 bars while the tempo glides. A new FM-1 comes with it.

morgengrauen.dub1   "Morgengrauen", 5 pieces: Spaeti, Frost, Dunkel, Ufer, Floss
    The closing hours into the morning: from Kaufmann's bounce and Ben Klock's rolling to Rødhåd's deep and dark,
    then Basic Channel's dub and Porter Ricks' submerged dub to close, 130 down to 124 BPM. Set mode with Transition
    Mix 16, about 35 minutes. A new FM-1 comes with it.

berlin-1.dub1   "Berlin 1", 8 pieces: Ufer, Klettern, Floss, Glas, Tresor, Raster, Stahl, Hart
    BLN-1's own eight Berlin techno presets, as a new FM-1 has them in its slots: load it to get them back after
    another set. Each is after one record (BLN-1's preset catalog): Ufer, Basic Channel; Klettern, Atlantik; Floss,
    Porter Ricks; Glas, Monolake; Tresor, Jeff Mills; Raster, Robert Hood; Stahl, Marcel Dettmann; Hart, Kobosil.

berlin-2.dub1   "Berlin 2", 4 pieces: Frost, Dunkel, Spaeti, Rost
    The other four Berlin presets, the firmware's recipes 9 to 12: Frost, Ben Klock; Dunkel, Rødhåd; Spaeti,
    Kaufmann; Rost, Ancient Methods. Load it into your first four pieces; Endless.

the-pieces.dub1   "The Pieces", 8 pieces: Basic, Chamber, Steppers, Fog, Concrete, Night Drive, Pressure, Haze
    DUB-1's own eight pieces, as DUB-1 has them, in their order. Load it to play the originals on BLN-1 (it replaces
    all eight of your pieces: back up first). Endless, as a new FM-1.

How they were made: Berlin 1 and 2 from the firmware's own recipes, Hauptraum and Morgengrauen from those as the Sets
page's "Make a set" would (tools/make_berlin_sets.py); The Pieces by the host simulator from a fresh DUB-1
(tools/make_sets.sh). GPL-3.0, as BLN-1.

dub1/ keeps DUB-1's own ready-made sets (Winter Set, 4 to 5 a.m., B-Channel, Uptown) for the tests; they are not
published on the site.
