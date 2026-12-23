# BLN-1 for the M-VAVE FM-1

> **This is a fork.** BLN-1 (repository [ugobriasco/bln-1](https://github.com/ugobriasco/bln-1)) is a fork of
> [DUB-1](https://github.com/sbegueria/fm1-dub) by sbegueria, itself a fork of [AMB-1](https://github.com/charlesvestal/fm1-amb)
> by Charles Vestal. It was taken from DUB-1 1.6.2 (commit d6a40fd) and is developed separately, with its own releases
> numbered from 0.0.1. It is not affiliated with or supported by DUB-1's or AMB-1's authors: please report BLN-1 issues
> here, not upstream. Like DUB-1, it is free software under the GPL-3.0-only licence (see [LICENSE](LICENSE) and
> [LICENSING.md](LICENSING.md)).

BLN-1 is a Berlin techno take on DUB-1, the generative dub techno firmware for the M-VAVE FM-1. It keeps DUB-1's
platform, panel and generative core, and is being retuned step by step toward a harder, darker, more hypnotic sound: a
driving four-on-the-floor kick with a long rumble, 16th hats, a rolling bass, and long filter builds, with the dub echo
pushed back into the room.

**Work in progress.** Releases are numbered from 0.0.1; the latest is 0.1.1. So far BLN-1 adds twelve Berlin techno
presets (eight in the slots, four more as the ready-made set Berlin 2) and two ready-made sets that mix one piece into
the next (Hauptraum, Morgengrauen); a kick that never stops in songs and sets, with Pickup, Roll and Shape moves; the
Drop (a one-press climax, four variations, then a descent on HOME's Drop page) and the scenes S1 to S3; sound keys
U1 to U3; Drive as a set's crescendo; a master EQ; a tempo that glides and never drops; the **Play pages** (SEL again
on the Arrangement page: the FM-1's keys play a synth over the music, with Drive, Crush, Sync and a REC loop; MIDI
channel 2 plays it too); MIDI clock sync with any DJ mixer or laptop; and the BLN Web Studio in the browser. The
controls are DUB-1's, with those additions; the rest of this README describes DUB-1's core as BLN-1 keeps it (DUB-1
version numbers say when DUB-1 added something).

---

BLN-1 turns the M-VAVE FM-1 into a generative techno machine. It plays itself
from the moment it's switched on: a hard kick with a long rumble that ducks the rest, 16th hats, a rolling bass,
chord stabs through a resonant low-pass into a tape echo, short FM pings on loops of unequal length, and a noise
bed under them. An eight-bar arrangement takes the kick out for a break, thins the layers and
brings them back with a fill, and now and then a stab is thrown into the echo, each repeat coming
back darker and more dissolved. The drums and the bass play in phrases, a main bar three times and
a variant on the fourth. You don't play it, you steer it: pick a piece and a scale, take notes out,
sweep the filter, push the echo, hold it, mute and solo the layers, lock the groove.

DUB-1, which BLN-1 is forked from, is itself a fork of [AMB-1](https://github.com/charlesvestal/fm1-amb), Charles
Vestal's generative ambient firmware for the FM-1, and keeps its platform, its panel and much of its sound engine.

![BLN-1's main screen, the Form page: Ufer and FULL with the phrase's eight bar cells in the header, the spectrum under the chord Dm, the seven lanes below, FORM 1/3 on the rule and the knobs Energy, Vary, Motion and Drift](docs/img/screen-main.png) ![The Arrangement page: a desk's meters, a row a part and the master, the duck's gain reduction under it](docs/img/screen-perform.png) ![Dub hold: the rings, the chord's name and HOLD in red](docs/img/screen-hold.png) ![The Play page: the FM-1's keys play a synth, VOICE Saws, CUTOFF, DRIVE, CRUSH](docs/img/screen-play.png)

- **Try it in your browser** (no FM-1 needed): <https://ugobriasco.github.io/bln-1/emu/>
- **Install it** (Chrome or Edge, with the FM-1 plugged in): <https://ugobriasco.github.io/bln-1/install/>
- **Hear the presets** part by part, and every voice: <https://ugobriasco.github.io/bln-1/sounds/>
- **Read the manual**: <https://ugobriasco.github.io/bln-1/manual/> (source: [docs/MANUAL.md](docs/MANUAL.md))
- **Print the cheat sheets** (fourteen, one page each, A4): <https://ugobriasco.github.io/bln-1/cheatsheets/>
- **Keep your sets** (Chrome or Edge): <https://ugobriasco.github.io/bln-1/sets/>: back up the
  pieces and the sets, send a set to the FM-1, make your own from the pieces you choose. The FM-1 comes with two sets.
- **Download the firmware file**: [the site's Download page](https://ugobriasco.github.io/bln-1/firmware/) (the release, and
  main's dev build, marked unstable) or the [releases](https://github.com/ugobriasco/bln-1/releases)
- To build it and listen to changes on a computer, see [EMULATOR.md](EMULATOR.md).
- How versions, dev builds, tags and releases work: [CONTRIBUTING.md](CONTRIBUTING.md).

Installing it is at your own risk, though it's hard to get stuck: the web installer and M-VAVE's own
updater can put the stock firmware back, and an FM-1 that fails to start twice comes up in a safe mode that the
installer can reach. Plug it straight into the computer (not through a hub) to install: an install cut off halfway
is resumed when the FM-1 comes back, but if it doesn't, it can end in the chip's own download mode, which the
[rescue](docs/MANUAL.md#recovering-an-fm-1-that-won-t-start) or M-Flasher brings back.

## In short

| | |
|---|---|
| Keys | The scale: each key adds its note or takes it out |
| PLAY · REC · EDIT | Play / rest (in Song or Set mode a song: an intro, the main, an outro, then silence; HOME held + PLAY: the outro from the next phrase, in any mode, again back to the main) · a tap: dub hold, held: the effects grid (16 effects on the white keys) · a tap: the Chords page (eight slots: root, kind, type; Play Hold, Loop or Walk), again the Walk page (the circle of fifths: the walk's character, Change), held: the next chord, held on: new chords |
| SEL | A tap: the Arrangement page: every part's level on a desk's LED meters (the chord, the synth, the pings, the bass, the kick, the hats, the noise, the master; the duck as gain reduction); the knobs Width (how far the echoes spread to the sides, each repeat wider, the dry in the middle; the piece's), Wet (the whole music dry or drowned in the echo) and the piece's Duck; white keys 1–7 mute the parts (their levels kept; held, the part's **channel strip**: its Level, Echo send, Plate send and Filter on the knobs (centred: left a low-pass, right a high-pass, the middle off), the synth's its Level, Cutoff, Drive and Crush; the chord, synth, pings, bass, kick, hats and noise), black keys 1–5 solo the chord, pings, bass, kick and hats: a tap solos that part, held throws it into the echo (slammed in 6 dB under its own level, the feedback climbing so the repeats stack; the chord's twice, quickly, throws the synth); white 8, held: the **master EQ**, a DJ mixer's Low, Mid and High on the knobs (far left a kill; for playing, not saved; an EQ tag on the rule while a band is off 0); white 9–12, held: push the echo, open, shut, cut (the kick and the bass out); black 6, a tap: the **Drop** (BLN-1: a build, the landing on the next phrase, then the descent); white 13–16, held: four effects (Riser, False stop, Wash, Stutter); black 8–11, the dub sirens into the echo (Wail, Whoop, Hi-lo, Laser; Whoop out of tune on purpose, a box's, the others tuned to the key): a tap a short one, about a bar, held a slow one looping until let go, its own page while held: the knobs its **Pitch**, **Rate**, **Depth** and **Echo** (past half, the repeats stack), kept for its next tap or hold and saved. The keys that do something are lit; a page's button leaves it. Held: **Lock**, each phrase keeping the kick, the drums' and the bass's plan and the noise's groove |
| FX · ENV · LFO · GLO / HOME · SAVE · ARP · SEQ | The pages, as the buttons sit: Dub (the echo and the plate: Echo, Echo time, Feedback in seconds, Reverb), Chord (Density: 1 to 6 stabs a bar, then the figures Quadrant, Loop and Skank (the reggae chop on 2 and 4), Throws, Change: how long a chord lasts, Vary: how often the stabs' pattern turns), Bass (Groove: past Quadrant, Steppers and the reggae riffs Nile, Zion and Satta, in key on any root and mode; Vary, Density: Sparse, then Pickups from 30, Fifth), the **Set** page (the eight pieces by name, the one playing lit; PRESETS picks the piece, ALGORITHM its tempo; its **Mode**: Endless, Song or Set, a set the pieces in turn to the last, the set's **Transition**: LP, a pause between songs; Segue, the next from the bar after the outro; Mix, the tempo glided to the next piece's, its pulse under the old echo, over 8 bars (Mix 4 and Mix 16: 4 or 16); **Store**, your pieces kept as a set on the FM-1; and **Load**, a set stored on the FM-1 loaded from the FM-1 itself; both asked first, while stopped) / Form (Energy, Vary: how much the loop changes, 50 the classic records' middle, Motion: how much the arrangement changes, in three zones, Breathes, Sections and Breaks, **Drift**: how much the sound moves, the LFOs, the filter's sweeps, the echo's wander and the **dub mixer**'s slow rides of the parts' levels and sends), Noise (Density, Vary), Pings (Density, Vary), Drums (Kick: its shapes, Drop among them, the reggae one drop on 3, Hits: Shaker, Open hat, Offbeats, Rim, Vary): each layer's part, its Vary a trim on the Form page's Vary (0 follows it, the far left Hold); KNOB 1–4 set their four values; the line above them names the page (and its place, 2/4) at its left and the voice at its right; the big ring says what the one turning does. The header shows where you are: the section (or INTRO, OUTRO) and the phrase's eight bars, and in a song a hairline that is the whole song. FX again: the Echo page (Blur, Tone, Size, Cloud). HOME again: the **Song** page (the piece's Intro, Main and Outro in bars, a phrase a click, and its Kind: Ambient first or Pulse first; the song's shape on the screen, the song's hairline along the header while it plays); again: the Key page (tempo, 40 to 160, gliding there while playing, root, mode, swing); again: the **Drop** page (BLN-1: the descent's five stages). A layer's button again: its voice page (Chord voice: Attack, Decay, then Chord filter: Cutoff around the piece's own, Reso, Env, Env decay; Pings voice: Octave, Tone, Length, Bend; Bass voice: Octave, Shape, Gate, Glide; the drums' Kick: Tune, Length, Punch (left of −50 its Soft zone: the kick swells in over 1 to 40 ms, no click, the dub kick), Rumble, then Hats: Level, Tone, Length). A button with one page stays on it pressed again; one with several steps through them |
| SELECT | The DJ filter, on every page (left shut, right open, Off in the middle; a ring shows it; each piece keeps its own) |
| SEQ, twice, three, four times | The Kick page, the Hats page, then the **Pattern page**: five lanes (kick, shaker, open hat, rim, clap) of sixteen steps on the white keys, accents, chance; a step's key held, the knobs are that step's own (Accent, Pitch in semitones, Chance, Sound: a tuned kick walking `x.x.\|x...\|x.x.\|x...`); ALGORITHM there, the lane's sound, any kit's |
| ALGORITHM | On a layer's page, its voice (7 chord, 9 ping, 5 bass voices, 5 kits); on the Chords page, the walk (Home, Wander, Free, Prog); on the Noise page, its character; on the Chord LFO page, where the chord's LFO goes (Cutoff, Reso, Colour); elsewhere **Drive**, 0–100: the groove pushed without touching the BPM (the set's crescendo: step by step more groove in the drums and the bass, the shaker to 16ths, open hats, rim and clap, the bass fuller and rolling on the offbeats, a deeper pump; a climax at 90); for playing, not saved. The mode is on the Key page (HOME a third time). A layer's button a third time: its FM page (the algorithm, ratio, feedback; the chord's Colour and the bass's Bite, on every voice, FM or not; the pings' Upper, operators 3 and 4's ratio). ENV a fourth time: the **Chord LFO** page (a wave on the filter and a slow random wander with it, like a hand riding the filter, as much as Form's Drift says: Drift, more or less of it for this LFO, Wave, the wave's share against the wander (0 the wander alone, 100 the wave alone), Rate 1 to 32 bars, Target: Cutoff, Reso or Colour; the screen its past, now and the wave ahead, its reach in Hz); the bass and the pings have no LFO. ENV again: the **Chord glide** page (1.6.0: one knob, Cutoff, Reso, Colour, Decay or Level, moved one way across a song's main, from the piece's own: Target, Amount, Fall or Rise, Span; in Song and Set; the stabs shortening to stubs, say; or Wander, a slow drift around the piece's value, its Period 8 to 64 bars, Endless too) |
| PRESETS | The piece, mixed in at the next phrase; on the Set page (GLO), or with GLO held, at once 3 s after the last click (eight slots; twelve Berlin presets, the other four as the set Berlin 2) |
| OCT− / OCT+ | On a layer's page (Chord, Pings, Bass, Drums, Noise): its level, 5 a press (held: on), shown as a ring; both together, quickly: the layer muted or back, its level kept (the same mutes as the Arrangement page's); held 5 s: the update mode |
| SAVE | The Noise page (Density, Vary; ALGORITHM its character: Vinyl, Tape, Dust, Room, Machine); again, the Noise voice (Air, Tone, Decay, Width); again, the **Noise LFO** page (Drift, Wave, Rate, down to a round a negra (quarter), Target, as the chord's: Filter, a low-pass on the whole noise, Tone, Air, or Pan, its place swung left and right); again, the **Noise glide** page (its Filter, Tone, Air, Level or Width moved one way across a song's main, or wandering, as the chord's; Width the noise's spread and its Pan ping-pong's reach, from the middle out); held, a nudge to the noise |
| GLO | The Set page, again the Setup page; held, saves (held on, the piece back to its recipe) |

Hold a layer's button (ENV, ARP, LFO, SEQ) for a nudge: its sound a small step somewhere new. Every
long press says what it did on a card in the middle of the screen.

BLN-1 also tells the [FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/) what its
screen shows, over USB: the page and its knobs, a knob's value as it turns, the piece, the chord as
it moves, and what each button did.

The [manual](docs/MANUAL.md) has the rest, and the [cheat sheets](https://ugobriasco.github.io/bln-1/cheatsheets/) a page for each part. [PLAN.md](PLAN.md) has the design, what's done and
what's still to do.

## Building and testing

The toolchain is the same as X0X's (see [BUILDING.md](BUILDING.md)):

```
tests/run_tests.sh      # the instrument, the platform pieces, the app in a simulator, the web builds
./build.sh              # build/amb.fwsc
python3 tools/fm1_install.py build/amb.fwsc     # install it over USB
```

`build/host/amb_host SCRIPT OUTDIR` runs the whole app on a computer from a script
(`tests/scenarios/*.amb`), with audio and screenshots coming out. `web/emu/build.sh` builds the
same code for the browser (the emulator); `web/app/build.sh` builds the engine alone into a web
app for phone and desktop. [EMULATOR.md](EMULATOR.md) says how to set these up on a Mac and how to
listen to a change.

## Credits

BLN-1 is a fork of [DUB-1](https://github.com/sbegueria/fm1-dub) by sbegueria (GPL-3.0-only), imported at
DUB-1 1.6.2 (commit d6a40fd). Everything below is DUB-1's own credits, kept as they are.

DUB-1 is a fork of [AMB-1](https://github.com/charlesvestal/fm1-amb) by Charles Vestal
(GPL-3.0-only): the engine's loops, echo chain, plate and pieces system, the UI and the platform
all come from there. The idea comes from AMB-1 and from dub techno in general: chords dissolving
in a tape echo over a steady kick. The reverb is Jon Dattorro's plate ("Effect Design, Part 1",
JAES 1997), as in [FoMni-1](https://github.com/charlesvestal/fm1-fomni); the granular cloud follows the
design of CLOUD in [JIANT](https://github.com/juanjiant-bit/JIANT) (GPL-3.0); the Euclidean rhythms
are Godfried Toussaint's reading of Bjorklund's algorithm; the noise machine (a crackle groove
ringing resonators tuned to the chord) follows Bahadirhan Kocer's "Using Resonators in Live". The platform (hardware layer, USB,
update loader, storage, installer) is [Felucca](https://github.com/hugelton/Felucca)'s by Leo
Kuroshita (Hügelton Instruments), by way of [X0X](https://github.com/charlesvestal/fm1-x0x),
FoMni-1 and AMB-1. The idea of running FM-1 firmware in the browser comes from
[Groove OS](https://www.groove-os.com/). GPL-3.0-only; see [LICENSING.md](LICENSING.md).

**The random chords.** When no chord slots are set, the chords come from a weighted random walk over
the degrees of the piece's scale, taken from AMB-1's `chord_change` (Charles Vestal) and re-weighted
for dub. Each chord is stacked in thirds from the scale, so it always fits the piece. When Change (the
Chord page's) says it's time, the walk moves to another degree. In a seven-note scale the weights are iv 3.0, VII
2.0, v and VI 1.5, III 1.0 and ii 0.4. Away from home it goes back to i 65% of the time, so the
music keeps returning to its tonic. A degree whose fifth is diminished (the half-diminished chord)
is never chosen; in a shorter scale every degree weighs the same. The voicing comes from dub
techno's chord-memory stab (Basic Channel, Maurizio), where one chord shape is played from every
key. The shape is kept and moved whole, either an open seventh (root, 5th, 7th, 10th) or a ninth
without its fifth. Its root lands nearest the one before, within a tritone and between C3 and B3,
so the stabs slide in parallel instead of jumping. Vary now and then swaps one shape for the
other. AMB-1's own walk weights the degrees differently (home and the near, strong moves first).
The code is `chord_change` and `voice_chord` in `firmware/src/dsp/amb.c`.

M-VAVE and FM-1 are trademarks of their owners. DUB-1 is not affiliated with M-VAVE or Hügelton
Instruments.
