# Learn, the browser version of the Studio (agent notes)

Since 2026-12-27 (Ugo): **Studio is the Electron app** (`ugobriasco/bln-studio`). The page here is "some sort of free studio
version, a demo of what potentially studio can be", at `/learn`; its use is to guide people through the FM-1 with an
enhanced UI. It gets a feature from the app from time to time, not often: Studio work goes in bln-studio, and neither side
has to be kept level with the other. What the firmware changes (knobs, pages, CC, the set protocol) still has to work here.

- People read "Learn" (nav, landing card, title) or "this page"; never "Studio" or "Web Studio". Files, code, tests, the
  IndexedDB library (`bln-studio`, so saved sets are still there) and the FM-1's "BLN-1 STUDIO" tag keep `studio`.
- `/studio/` is a redirect to `/learn/` (`MOVED` in tools/make_pages.py): keep it, old links use it.
- "The Studio" and "Web Studio" below are this page.

## Before that

The browser app, then at `/studio` (Ugo, 2026-12-13/14: "BLN Web Studio"; 2026-12-19, after a branding workshop: BLN Web Studio is
the name everywhere people read it, "Web Studio" for short in the nav; the URL, file names and code keep `studio`). Design doc (Claude Doc) "BLN Web Studio: design" and a
clickable mockup exist outside the repo; this file is the technical side.

The nav link is in every site header: web/*.html, tools/make_pages.py, make_guide.py, manual_html.py.

## Phases

1. **Web only, today's firmware** (this code). Everything it writes is a set the FM-1 already reads.
2. On-device sample study (gate: samples play cleanly on Ugo's FM-1).
3. Firmware: sample voice and sound kits (`FS_SOUNDS` frames), samples on the sound keys U1-U3 (the keys themselves
   with built-in synth sounds are done: docs/agents/sound-keys.md), scene keys S1-S3, written
   steps for chord/pings/bass/noise, a filter per track, the Wave voice. Each needs a format bump and new params:
   `P_NPARAMS` is 254 and the command queue carries the index in 8 bits (ceiling 255): widen that first.

The page marks phase-3 features as "Coming with new firmware" (dashed orange boxes). Don't present them as working.

## Files

- `web/bln_studio.html`: the page (DOM, IndexedDB library, Web MIDI, emulator). Served as `learn/index.html`.
- `web/studio_model.js`: the model, no DOM. Imports `bln1container.js`, `bln1cuetables.js`, `bln1makeset.js` (LIFT).
- `web/studio_panel.js`: the FM-1 panel under the lanes, no DOM: pages, knobs, keys (see "The panel").
- `tools/make_pages.py` copies them plus `bln1sets.js`, `bln1container.js`, `bln1cuetables.js`, `bln1makeset.js` into
  `learn/`. Ready-made sets come from `../sets/sets.json`; the emulator from `../emu/dev/` (main's), else `../emu/`.
- Test: `tests/host/studio_test.mjs` (needs `build/host/amb_host_bln`), in `tests/run_tests.sh` as `studio`;
  `tests/host/studio_panel_test.mjs` (no simulator; `studio-panel`): the panel's pages, knob names, controllers against
  ui.c, every knob turned on every ready-made set.

## Model

- A set opened is lifted to today's format (`LIFT`: older formats are today's values cut short, so missing values
  are 0). Only FULL pieces open; a RECIPE/DELTA piece throws `recipe`.
- Saved: SET container, today's format, every piece FULL, cues kept, unknown chunks kept at the end.
- `saveSet(set, 46)` writes for an older BLN-1 (cut to `LIFT[46]` = 239 values; Drum play > 1 bar becomes 1).
  `losses()` lists what that drops; the page asks before sending. `OLDEST` = 46. The emulator retries one format
  lower when `web_set_load` answers -6 (`D1C_ENEWER`), so the release emulator (older format) still plays.
- Values come from `bln1cuetables.js` (the firmware's table): names, ranges, the FM-1's text, the page each knob is
  on (`at`). The Sounds page groups knobs by those page names (`SOUNDS`). Regenerate the table after any knob change
  (`tools/gen_cue_tables.py`), or the Studio shows stale knobs.
- Drums: bar 1 `Kick steps`..`Clap steps`, bars 2-4 `... steps 2/3/4` (amb.h `EN_DPAT_W`), accents `... acc` (shared
  by all bars), `Drum play` 0 Auto / 1, 2, 4 bars, `Drum sounds` 3 bits a lane (0 the piece's Kit, 1-5 kit 0-4).
  A step written on Auto starts from a plain pattern (`START` in `setDrumBars`) and plays 1 bar.
- Seed profiles set `Play` (P_PMODE: bits 0-1 walk character Home/Wander/Free/Prog, bit 2 Loop, bit 3 Hold), Change,
  Vary, Motion, Drift. Smooth walk = Walk + Prog.
- Sirens: GLOB `sir[s * nsk + k]`, ranges from `T.sirens`; opened as project.c's `sir_clamp` takes them (an old siren
  untouched = the sound key's default).
- Storage: 17 frames: WORK, up to 8 sets, 2 kept erased (`FS_PREP`), the rest free (for sound kits later).

## Page

- Layout (Ugo, 2026-12-23; replaces the timeline, the status bar and the site header of 2026-12-15's "direction B"):
  an extension of the BLN-1. A 30 px bar: logo (link home), on/off, play/stop, tempo, Save, Download, the last message,
  the FM-1's dot. Left sidebar (foldable), all navigation, in groups: Set (name, songs: a click opens one), Library (my
  sets, ready-made), FM-1 (Connect, Live, slots, storage), Settings (Setup page, sound keys), BLN-1 site. Centre, split:
  the lanes (one quiet row per track of `TRACKS`) over the panel (its own height; tighter under 800 px of
  window). Right: Evolution, unchanged.
- The grid's look (Ugo, 2026-12-23, "too packed"; his pick A, "quiet rows", of
  https://claude.ai/artifact/MDM3xJJUFEudaWZVmLQ1y6): no boxes, a dot for an empty step, a block for a note; M, S, level and
  the window's button (⤢) only on the row chosen or pointed at (a pressed M or S stays); a label once, till it changes.
  Gone from it, as the panel has them: Tempo, Root, Swing (Key page), the pings' Density, Octave, Tone (Pings page), Dub (FX).
  A click on a name chooses the track and shows its page below (`pickTrack`); twice, or ⤢, opens its window (`openInst`).
  Top left: the drums auto or 1, 2, 4 bars. The windows' grids keep the boxes: the look is scoped to `.lanes`.
- The Synth row (`synth: true`, after Chord): the Play synth. Nothing of it is in the set (no notes, loop or knobs saved),
  so its lane is a line of text. Level is `LIVE.level`; M and S use the firmware's own mute (`synthMute`: white 2 on the
  Arrangement page, OCT- and OCT+ on the Play pages), read back from "SYNTH MUTED/ON". Emulator 0.1.1 has no such mute.
- The panel (`#panel`, `web/studio_panel.js`): the FM-1 without its screen. MASTER, SELECT, PRESETS, ALGORITHM, KNOB 1-4,
  the 12 buttons, OCT, 27 keys, each with what it does on the page shown. The pager lists the button's pages; the ones
  Setup's Pages on Basic hides are there too, marked with a dot. A held desk key shows its strip, a held step its Step page.
  Knobs, by where they go:
  - what the set keeps: the open piece or GLOB, heard through the debounced `setload`; at once by MIDI CC where `CC_MAP`
    has one (`PAR_CC`);
  - for playing, not saved (Energy, Wet, Drive, the EQ): CC to the emulator (`LIVE`);
  - the Play synth has no CC: encoder clicks, closed on what the firmware tells its screen reader (`synthPush`,
    `heardSynth`).
  Keys: Arrangement's and Play's go to the emulator as a key mask (a press lasts 80 ms or more, or the emulator misses
  it); Pattern's, Chords' and the scale's edit the piece. `emuFollow` parks the emulator on Arrangement or Play to match.
  PRESETS is the song on every page but Play's (as PR 83's firmware); it opens the song it stops on, without the FM-1's
  blend or 3 s wait. Not there with the mouse: long presses that nudge or shake, HOME + PLAY (outro), GLO + PRESETS
  (a connected FM-1 does them here).
- The FM-1 as the Studio's controls, "dongle mode" (Ugo, 2026-12-27: "in dongle mode the device shall not play its own
  music or change its state at all ... it needs to control studio only"; replaces that morning's MIRROR, where it played
  on and was followed). Set protocol DONGLE 0x42, body `u8 2` (setwire.c; HELLO byte 15 bit 4; the bytes are above ui.c's
  `sxw_dongle_io`), asked every 40 ms with "FM-1 controls this page" on (pager's right; the default once connected).
  - On the FM-1 (`dongle()`, called first in `input()`): stopped, `ui_quiet` (rendered at volume 0: a dub hold rings on
    otherwise), MIDI in dropped, and `ui_frame` returns before anything that moves the piece, the Set or autosave. Only
    presses, held masks, encoder clicks and MASTER are collected. Its lights are what the Studio sends; its screen
    (`draw_dongle`) is what the Studio plays: SEL's song line and skyline over the spectrum, larger (Ugo, 2026-12-28: "I
    would like to see the wave graph and the bars timeline of the SEL screen"). The bytes follow the lights in DONGLE's
    request: `pos_pack`'s (43, which the FM-1's own SEL is drawn from too) and 18 bands. The browser's BLN-1 packs them
    (ui.c's `sxw_show`, `web_show`, the worklet's `show` with "follow"); BLN Studio sends them on, the Learn page doesn't.
    Without them, or stopped: the splash (Ugo, 2026-12-27). Change `POS_N` or `SP_NB`: `DG_SHOW`; both ends must match, so
    a new layout needs another length. It ends when told, or 3 s after the last request of any kind, once nothing is held; stopped, else as it was (what
    wasn't saved still isn't). The set protocol's questions (Send, Load) are still answered on it.
  - In the Studio (`dongleTake`): buttons, keys and clicks go to the emulator, the same firmware, so holds, combinations,
    nudges, OCT, REC, PRESETS mean what they do on an FM-1. The emulator is switched on for it, and stopped till PLAY.
    What it did comes with each frame (worklet "follow", `web_mirrored`, ui.c's `sxw_mirror`, host builds only: state,
    events, each value changed by hand since) and `mirrorApply` puts it in the set and on the panel, without sending the set
    back (`edited(null, true)`). CC in is the Studio's own there, so it isn't told back.
  - `emuFollow` keeps the emulator on the panel's page meanwhile (`web_page`), so a page chosen with the mouse is the one
    the FM-1's knobs turn. `hear` loads the set as it is, on the open song (`web_set_piece`), songs numbered alike.
  - GLO held saves in the library; held 3 s, the song goes back to its preset. Store and Load (Set page) do nothing: the
    emulator has no sets of the user's. An instrument or sound-keys window takes KNOB 1-4 (and the keys) as before.
  - What is being pressed or turned, on the FM-1 or with the mouse, is lit green on the panel (`pressed`, `flash`: 0.2 s at
    least, a knob 0.45 s; Ugo, 2026-12-27).
  - Live and this exclude each other: Live makes the FM-1 the sound. An FM-1 without bit 4: KNOB 1-4 only (REMOTE).
  - Changing `V_*`, `EN_SY_*` or an answer: `VIEWS`, `MIRROR_LIVE`, `readMirror`, `readDongle`, `dongleAsk`. Tests:
    studio_dongle_test.mjs (nothing changes on the FM-1), studio_show_test.mjs (its screen; needs build/emu), studio_mirror_test.mjs (every control on the emulator told),
    studio_dongle_browser_test.mjs (the page; needs build/emu). Not tried on a real FM-1.
- New page, knob or CC in ui.c: change `BUTTONS`, `LABELS`, `PAR_CC` in studio_panel.js; studio-panel fails until then.
- Seed vs evolution (Ugo, 2026-12-15): the Studio is for designing the seed, with the FM-1 as a synth; how BLN-1 lets
  it evolve is a second step, never mixed in. Seed = the lanes (written steps, chord slots, bass groove, densities,
  tones, levels), the seed bar above them (Key page: Tempo, Root, Swing) and the instrument windows. Evolution = the
  right sidebar only: character profile, chord Hold/Loop/Walk + walk + Change, each part's vary + Pickup, Form (Vary,
  Motion, Drift, Shape), Song (Intro/Main/Outro/Intro kind, Song mode). `EVO` lists those params: an instrument's page
  shows an evolution knob as an empty "in Evolution" place (FM-1 KNOB n stays knob n for REMOTE); pages with only
  evolution knobs (Walk, Form, Song) are not shown. Add a new evolution param to `EVO_NAMES`.
- Racks are movable windows (Ugo: look at the grid while playing an instrument): non-modal `<dialog>.show()`, dragged
  by `.rack-head`, `win()` brings to front, positions kept per window in `st.winPos`, Esc closes the focused one.
  Others: FM-1 (slots Load/Read/Delete, send, read, storage), keys (the live panel drawn, Wail and U1-U3 knobs).
  Knobs are `rotary()`: drag up/down, wheel, arrows, double-click = default.
- Instrument windows (Ugo, 2026-12-16, mock C of https://claude.ai/artifact/9yJb3j1qYVkSJ3iY2iZToZ: "floating, one
  header row"): `#rack-inst`, one for every track, opened by its name or a double-click on its lane (`openInst(k)`,
  k = TRACKS index). Header row: grip, NAME, the sound's FM-1 pages as tabs (`instPages()`: M.SOUNDS pages minus
  evolution-only ones), last note, REC, ×. Left `.fm1`: the screen (`instScreen`: page, its 4 values, last note,
  "BLN-1 STUDIO" when the FM-1 is linked), KNOB 1-4 (2x2, REMOTE turns them), Sound (voice, or a drum lane's kit),
  Copy from another piece. Right, by `INS_OF(k)` (en_audition's t: 0 chord, 1 pings, 2 bass, 3+d drum lane d, -1
  none): Pings/Bass the roll (`#nt-roll`, `drawNotes`), Chord the slots + chord keys + strikes (`drawChordRack`, ids
  `cr-*`), a drum the 5 lanes with its own lit (`drawDrums`), Noise its amounts, Dub a line. Under it the FM-1's 27
  keys (`#in-keys`, F3..G5, key k = k-12 semitones over the chord's root, F4 = R; hidden for Chord, whose own keys
  name the slot's chord and, with REC on, strike). The computer's A W S E D F T G Y H U J K play from the root (Z/X
  octave). `play(semi, on, step)`: sounds in the emulator (`audition` message, worklet -> `web_audition` ->
  `en_audition`; older wasm: silent), lights the key, and with REC writes: Pings/Bass a note at the step and ties up
  to the release, Chord a strike, a drum a hit in the bar shown (Auto becomes 1 bar). Overdub; "BLN-1 plays it" clears.
- The step playing (`clockStep`, `st.ph`, polled 20 ms by `clockLoop`): the FM-1's (REMOTE's last byte, fresh for
  300 ms), else the emulator's (worklet frames carry `bars` = en_bars, `playing`), else with REC and nothing playing
  the Studio's own clock from the REC press at the piece's tempo. A key lands on the nearer step (`stepNow`); an FM-1
  key on the sixteenth the FM-1 reports. The playhead: `#ph` over the lanes (from `.ruler`'s box) and `.now` cells in
  the roll and the drum grid.
- Lanes (Ugo, 2026-12-16 "the grid is a timeline"): written Pings/Bass notes are bars (`noteBars`: a note + its ties;
  click an empty step = a note of the last pitch played, click a bar = gone, drag = move, drag its right edge =
  stretch; overlapped notes are dropped). Removing the last note hands the part back to BLN-1 (all words 0). Muted
  colours for notes (#7d4129 / #9c5236), not the accent.
- FM-1 knobs on the racks (Ugo, 2026-12-15): set protocol command REMOTE 0x40 (setwire.c; `u8 on` -> 4 bytes, each
  knob's clicks since the last poll + 64, kept to +-60). The page polls every 40 ms while an instrument window or the
  keys rack is open (`remoteLoop`), sends 0 once when it closes; the FM-1 gives KNOB 1-4 to the Studio while polled in the
  last second (ui.c: a STUDIO card, BLN-1's own knobs untouched) and has HELLO byte 15 bit 0 set. Older firmware NAKs:
  `st.remoteOk = false` till the next Connect. Device calls go through `exclusive()` so a poll never interleaves with
  a transfer. Not in the manual yet (MANUAL.md's MIDI chapter).
  Cost measured on the x86 simulator: ~280 B code, 12 B RAM, no fast code; check the release build's size line.
- REMOTE's instrument (2026-12-16, HELLO byte 15 bit 2): `u8 on, u8 instrument` (INS_OF + 1; 0 none). While set and
  polled, ui.c `studio_key` takes every key press/release on every page (BLN-1's key functions off): `en_audition(t,
  k-12, down)` (amb.c C_AUDIT -> `audition()`: the chord struck, a ping `ping_written`, the bass `bass_sound` held 64
  steps till release, a drum `drum_hit`; plays stopped or playing), a card INSTRUMENT/interval, and `sxw_key` queues up
  to 8 events. Answer: 4 knob bytes, `u8 n`, n x (key | 0x80 pressed, sixteenth playing or 0x80 stopped), then the
  sixteenth playing now (or 0x80). Older answers are 4 bytes: the page reads only what is there. RAM ~24 B more.
  Tests: tests/host/studio_keys_test.mjs (hostlink), set_wire_test.c, studio_inst_browser_test.mjs (page + simulator).
- Live (Ugo, 2026-12-15: "the FM-1 becomes a peripheral of the PC"): set protocol command PARAM 0x41 (setwire.c;
  `u8 n (0..60), n x (u16 index LE, i16 value LE)` -> `u8 taken, u8 piece playing`; index < 0x8000 = P_*, 0x8000 +
  siren*4 + knob = a siren/sound-key knob). Taken while playing (never BUSY), queued (64), applied by ui.c
  `studio_live()` through `knob_set` (same as a turn: autosaved, tempo glides). HELLO byte 15 bit 1. The page
  (`linkLoop`) sends n=0 every second while connected; PARAM or REMOTE in the last 3 s puts an orange "BLN-1 STUDIO"
  tag in the FM-1's header in place of the piece name (`sxw_studio`). Live button in the sidebar's FM-1 group: on = every value
  of the open piece (and the keys' knobs) that differs from what the FM-1 last took is sent, 60 per message, to the
  piece PLAYING on the FM-1 (whatever its number). Drum steps are params, so they go too; names and M/S do not. Older
  firmware: Live stays disabled. No emulator change (the emulator is not a USB device). Tests:
  tests/host/set_wire_test.c (PARAM), tests/scenarios/studiolive.amb (header, values), tests/host/
  studio_live_browser_test.mjs (page + simulator; needs Chrome with `--no-sandbox` as root: pass its path).
- Host build: `-U_FORTIFY_SOURCE` in host/build_host.sh. With Ubuntu's default fortify and `-std=c99`, glibc's
  `extern __inline read` became a real self-recursive `read`, so `sxpipe` hung on its first stdin line (every
  hostlink test in a cloud container).
- Lanes (Ugo, 2026-12-17): Chord, Bass and Noise are the same 16-step grid as the drums (`stepGrid` in
  `melLane`). Orange is written; grey is the home pattern BLN-1 starts from (`bassHome`, `chordStabs`, `noiseHome`
  in studio_model.js, copied from amb.c's GROOVE, RIFF, STAB_FIG, en_euclid and nz_dens: keep in step). A lit bass
  step names its interval (a riff's degree in the piece's mode; other grooves the root). A lit chord step names the
  chord: Hold's chord, or one chord of the Loop or Walk, paged by the names under the row. Noise is hits over two
  bars (1 | 2 under the row), not editable; the engine then turns and nudges them. The first click on a grey bass or
  chord grid writes that picture. Groove, Density, Fifth, the chord slots and the noise amounts stay in the
  instrument window. Pings show a line of text and, once written, bars.
- Written notes (format 48, docs/agents/written-notes.md): the bass and chord lanes are the step grid above; Pings
  still has "Write ›" (the root on 1) then bars. Opening an instrument shows the same picture: Bass the roll
  (`drawNotes`, grey ghost cells from `bassHome` until written, then the stored notes; the bar switch is `#nt-pages`),
  Chord the strike grid in `#cr-strikes` (home stabs until the first click writes them; "BLN-1" clears them),
  Noise the hit grid in `#nz-hits` with the 1 | 2 switch. The roll goes -12..+12 (click = a note, drag right = tie,
  shift-click = accent). The first click on a grey bass or chord plot writes that picture. Pings has no home pitches,
  so its roll stays empty until notes are written.
- Chord slots (Ugo, 2026-12-15: "write notes that BLN-1 takes as the seed"): edited in the Chord window, opened from
  the row (the lane shows when that chord strikes). The window leads with the progression strip (`drawProgression`):
  Hold, Loop or Walk, and Change, the same values as Evolution. Loop draws the chords that cycle, a length on each
  (one step of Change; a longer one is that chord plus holding gaps, and the last stays one step because trailing
  gaps end the loop), then back to the first. While the emulator plays a Loop, the strikes and the strip mark the
  chord that is sounding (`soundingChord`: the bar, from `en_bars`, divided by Change). Play notes on its keys, `chordOf()` names
  the chord and writes it. Slot semantics from amb.c: Kind != 0 = yours (Root = pitch class); Kind 0 + Root != 0 = walk
  slot (Root-1 = degree); both 0 = gap. Loop plays slots up to the last non-gap; Walk plays yours first, then walks on.
  No firmware change. Suffixes/intervals copy en_chord_iv: keep in step.
- Piece names (Ugo, 2026-12-15): double-click a song in the sidebar, or its ✎ when open, to rename it in place (`renameBox`, `M.fitName`: 12 characters the FM-1 shows); saved in each PIEC chunk.
- Keep text short: a `title` on the control instead of a sentence on the page (Ugo found the old page over-verbose).
- Power: `emuOn`/`emuOff`; Play switches it on first.
- Emulator: `../emu/dev/worklet.js` + `amb.wasm`, `setload` on every edit (debounced 350 ms). Loading a set while
  playing keeps playing (checked in Chromium). The open piece is moved first; M/S are applied to the copy sent to the
  emulator only (levels 0, a drum lane's steps cleared), never saved. PLAY is button bit 10; its light tells playing.
- Device: `findDevice`, `list`, `sendSet` (asks on the FM-1: GLO), `askOp(APPLY|DELETE)`, `read`. The device must be
  stopped for writes (BUSY otherwise: the error text says so).
- (PI("Shape") is the Arrangement's, 238, the evolution one; the bass voice's Shape is 45: two params share the name.)
- Library: IndexedDB `bln-studio`, store `items` ({ id, name, kind, bytes, origin, made, versions[] }, last 20 versions).

## Checking it locally

Download the release emulator (`gh api -H "Accept: application/octet-stream" repos/ugobriasco/bln-1/releases/assets/<id>`),
untar into `build/emu`, run `python3 tools/make_pages.py build/bln-X.fwsc X build/pages`, serve `build/pages` over
http and open `/learn/`. Playwright's Chromium runs the emulator headless (`--autoplay-policy=no-user-gesture-required`).
