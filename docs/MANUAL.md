# BLN-1

> **BLN-1 note.** BLN-1 is a fork of [DUB-1](https://github.com/sbegueria/fm1-dub), taken at DUB-1 1.6.2, with its own
> releases numbered from 0.0.1. This manual is DUB-1's, brought up to BLN-1: what BLN-1 adds or changes is marked
> (BLN-1). A DUB-1 version in the text (1.4.0, 1.5.0, 1.6.0) says when DUB-1 added something; BLN-1 has all of DUB-1 1.6.2.

BLN-1 turns the M-VAVE FM-1 into a generative techno machine, Berlin style, for a dark room and a long night. It
plays itself from the moment it's switched on: a hard kick with a long rumble that ducks the rest, 16th hats, a
rolling bass, short chord stabs through a resonant low-pass into a tape echo, FM pings on loops of unequal length,
and a noise bed under them. The arrangement builds, breaks and drops, a phrase at a time, and a set of pieces mixes
one into the next as a DJ would, the tempo never dropping. You don't have to play it, you steer it: change the
preset, ride the filter and the echo, throw the moves and the Drop, mute and solo the parts. And when you want to,
the FM-1's keys play a synth over it.

BLN-1 is a fork of DUB-1, sbegueria's generative dub techno firmware, itself a fork of AMB-1, Charles Vestal's
generative ambient firmware for the FM-1. Up to 0.1.1, BLN-1 adds twelve Berlin techno presets and two ready-made
sets (Hauptraum, Morgengrauen) that mix one piece into the next; a kick that never stops in songs and sets, with
its Pickup, Roll and Shape moves; the Drop, its four variations and its descent; the scenes S1 to S3; the sound
keys U1 to U3 (Squelch first); Drive as a set's crescendo; a master EQ; the Play pages, the FM-1's keys as a synth
with its own loop; MIDI clock sync with any DJ mixer or laptop; and the BLN Web Studio in the browser.

![A drawing of the FM-1 running BLN-1, each control labelled with what it does (SEL's Desk is the Arrangement page): the Controls section below says the same in words](img/fm1-panel.svg "The FM-1 (a drawing), running BLN-1, each control labelled")

---

## Contents

1. Install
2. Getting started
3. Controls
4. The screen
5. The layers
6. The arrangement
7. The pieces
8. The pages
9. MIDI
10. Saving
11. Troubleshooting
12. Parameters
13. Credits

**Cheat sheets:** sixteen one-page summaries, to print on A4 or keep open beside the FM-1:
<https://ugobriasco.github.io/bln-1/cheatsheets/> (The panel, Every screen, Arrangement, Play, Chords, Chord voice,
Pings, Bass, Drums, Noise, The space, Effects, Variety, Songs and sets, Presets, The screen).

---

## 1. Install

**Try it first** in the browser, with no FM-1: <https://ugobriasco.github.io/bln-1/emu/>. It's the
same code the FM-1 runs, with sound.

**Install from the browser:** open <https://ugobriasco.github.io/bln-1/install/> in Chrome or Edge
(they have Web MIDI), connect the FM-1 with a USB data cable, switch it on and press Install. Nothing
to install on the computer. Don't unplug it while it's writing; when it finishes, the FM-1 restarts
into BLN-1.
*Check this FM-1*, on the same page, says what the FM-1 runs before you install: BLN-1 with its full version (and
whether it's a test build or the release) and a link to the Sets page to back it up first, or another firmware.

**Release or dev:** the site offers two builds. The **release** (say 0.1.1) is the one to use: tagged, tested and
kept on GitHub Releases, and what the installer writes unless you choose otherwise. The **dev** build is main as it is
now, rebuilt with every change, to try what is coming: unstable, at your own risk. The switch at the top of the
install page (*Firmware: Release 0.1.1 | Dev · main 1a2b3c4*) picks one; on the Dev side a framed warning says so.
Both are on the [Download page](https://ugobriasco.github.io/bln-1/firmware/), side by side with their dates and
checksums. The version tells them apart, on the FM-1's start screen and to *Check this FM-1*: a release has three
numbers (`BLN-1  0.1.1`), a dev build a fourth (`BLN-1  0.1.1.12`, the 12th change after 0.1.1). To leave a dev
build, install the release over it: your pieces stay.

**Or from the command line:** download the firmware file (`bln-VERSION.fwsc`, the
[Download page](https://ugobriasco.github.io/bln-1/firmware/)), install Python 3 with `pip3 install mido python-rtmidi`, and run, in a checkout of the source:

```
python3 tools/fm1_install.py bln-0.1.1.fwsc
```

(More in the source's `docs/TOOLS.md`.)

**Before you install:** plug the FM-1 straight into the computer, not through a USB hub, and keep it
switched on (charged, or on USB power) until the install has finished. Both installs that stalled so far
went through a hub or a flaky connection.

**If the install stalls:** while writing, the FM-1 asks the computer for the firmware piece by piece. If it
stops asking, or drops off USB, the installer doesn't give up at once: it says *the FM-1 stopped answering;
waiting for it*, sends its last answer again, and if the FM-1 comes back within about 30 seconds (on the
same cable, or after you replug it), the write starts again. What is already written is only checked, not
written twice. It tries this up to three times. If the FM-1 doesn't come back:

1. Unplug the USB cable and plug it straight into the computer. Leave the FM-1 switched on.
2. Install again: if the FM-1 is still in update mode (its screen blank), the install finishes the write.
3. If the FM-1 isn't found at all and its screen stays blank, it may have dropped into the chip's own
   download mode, which no installer reaches: see
   [Recovering an FM-1 that won't start](#recovering-an-fm-1-that-won-t-start), then install again.

**A cut-off write** (from 1.5.0's package on): if the FM-1 restarts or is switched off before the write ends, it
doesn't start the half-written firmware. Switched on again, it comes back in update mode (its screen blank), and the
install goes on: by itself if the installer is still waiting for it, else when you install again. What is already
written is kept. (Older packages could start the half-written firmware instead and end up in the chip's download
mode: see above.)

**Your pieces after an update:** they stay as you saved them. A piece you never changed takes the new
release's sound by itself at the first start; a piece you changed keeps your settings (and so its older sound).
To hear the new release's version of a changed piece, hold GLO for 3 s on it (a red card, RESET: the piece back
to its recipe), or load the ready-made sets again from the Sets page.

**The install's log:** `fm1_install.py` writes a log of each install (each request and its timing, the
pauses, how it ended) to the `fm1-install-logs` folder in your home folder, and says where at the end.
The web installer keeps the same log in the page: after a failed install, *Copy the log* copies it. If
you report a problem with an install, include it.

**Go back:** the installer page's "Back to the stock firmware", or M-VAVE's own updater, M-UPGRADE,
puts the stock firmware back. To go back to an older BLN-1, install its `.fwsc` the same way (see
[Older saves](#older-saves) for what it finds).

**FM-1s with the newer flash chip** (the UC25HQ80, on units sold since autumn 2026): BLN-1 saves on
them, as DUB-1 has since 1.4.4. DUB-1 1.4.3 showed "NOT SAVED · FLASH ERROR" on them and refused another install
over it. To get such a unit off DUB-1 1.4.3, use [M-Flasher](https://github.com/jvitkauskas/m-flasher):
`download-mode`, then `firmware bln-0.1.1.fwsc` (it backs up first and keeps the bootloader).

> Installing other firmware is at your own risk. If the FM-1 ever won't start, see
> [Recovering an FM-1 that won't start](#recovering-an-fm-1-that-won-t-start).

---

## 2. Getting started

BLN-1 starts playing as soon as it's on. A few minutes with it:

1. **Listen.** The first preset, Ufer, is playing: D minor at 126, one minor stab drowning in tape
   echo over a soft round kick. Turn MASTER for the volume.
2. **Try another preset.** Turn PRESETS. Each of the eight in the slots has its own key, tempo, sounds,
   groove and amount of movement. While it plays, the new piece is mixed in at the next phrase, as a DJ
   would (see [Changing piece while playing](#changing-piece-while-playing-bln-1)).
3. **Change the scale.** Press a key whose note is lit: it leaves the scale, and nothing plays it
   any more. Press it again to bring it back. Any key that isn't lit adds its note.
4. **Move on.** Press EDIT: the chord moves to the next one at the start of the next bar.
5. **Hold the echo.** Press REC: dub hold. The echo stops listening and repeats what it holds,
   over and over, while the stabs, pings and drums go on dry above it. Press REC again to let it go.
6. **Shape a layer.** Each layer has a button: ENV the chord, ARP the pings, LFO the bass, SEQ the
   drums, SAVE the noise, FX the echo and the plate (the Dub page; again, the Echo page), HOME the whole
   (the Form page; again,
   the Key page: tempo, root, mode, swing), GLO the setup. The page's name is on the rule above the knobs, at its left.
   KNOB 1–4 set the four values at the bottom of the screen; while one turns, the line above them
   says what it does. SELECT is the DJ filter, on every page (each piece keeps its own).
   Try Cutoff on the Chord filter page (ENV three times), or
   Feedback on the Dub page. Or turn SELECT (the Filter) down, and
   bring it back. On a layer's page, OCT− and OCT+ turn that layer down and up; both together, a
   quick press, mute it (and bring it back).
7. **Rest.** Press PLAY: the music stops and the echo and reverb ring away. PLAY again and it
   starts from the top of a phrase.

Looking for one control? Type the question into the search at the top of the manual on the site ("how do I
change the BPM?"), or browse [the guide](https://ugobriasco.github.io/bln-1/guide/): every task, with the FM-1's
controls for it lit.

What you change is kept with the piece. BLN-1 saves it by itself while resting, or hold GLO for half a second.

Want a new colour? Hold a layer's button (ENV, ARP, LFO or SEQ) for half a second: its sound takes a small step somewhere new.

Like the groove as it is? Hold SEL for half a second: **Lock**. Each new phrase keeps the kick, the
drums' and the bass's patterns and the noise's groove until you hold SEL again.

---

## 3. Controls

The drawing at the top shows them all, each with its page or what it does (SEL's **Desk** is the Arrangement
page, the dub desk); here they are in more detail.

| Control | What it does |
|---|---|
| Keys | The scale. Each key adds its note to the scale or takes it out; the keys light up for the notes in it. Every octave of a note is the same key. The root stays ("THE ROOT STAYS"), and the scale keeps at least three notes ("3 NOTES AT LEAST"). |
| PLAY | Play / rest. DUB-1 starts playing by itself when it's switched on. At rest, the echo's feedback eases under 90% so its tails die away, the reverb rings out and the noise fades. Playing again starts from the first bar of a phrase. Lit while playing. On a piece whose Mode is Song or Set (GLO: [Songs](#songs-an-intro-the-main-an-outro)) PLAY starts a song from its intro, and the song stops PLAY by itself at its end (in a set, at each song's end with LP; with Segue or Mix only after the last piece). **HOME held + PLAY:** the **outro**, from the next phrase, in any mode (Endless too: a way to land a piece by hand); again, in it or while it waits: back to the main. |
| REC | A tap: **dub hold**: the echo stops listening and repeats what it holds, sample for sample, for ever; the reverb stops listening too and rings on; the chord doesn't move. The stabs, pings and drums go on, dry, above it. Tap again to let go. Lit while held. (BLN-1) **Held** (a third of a second): dub hold only while REC is down; let go and the echo listens again (if dub hold was already on, holding REC leaves it on). The effects grid is gone: see [REC held](#rec-held-dub-hold-while-held). |
| EDIT | A tap: the **Chords page** (below): the eight chords coming, to see and change (again, with Pages on All: the **Walk page**, the circle of fifths; again, back). Held (half a second): the next chord, at the start of the next bar (at once while resting; in dub hold, once you let go); a card says NEXT CHORD until the chord changes. Held on (1.5 s): **new chords**, the walk's all walked again (yours, the gaps and the one playing kept); a red card, NEW CHORDS. |
| SEL | A tap: the **Arrangement page** (PERFORM's until 1.4.0): the screen shows each part's level on a desk's meters, the knobs are Spread, Shape, Wet and Duck, and the keys stop being the scale: they mute and solo the parts (white 1–7 held: a part's channel strip; a black key held: that part thrown into the echo), make the dub moves, hold four effects, play the scenes and the sound keys (see below). **Again: the Play page** (BLN-1), the keys a synth ([SEL again: Play](#sel-again-play-bln-1)); again, Play 2 (Sync and the loop); again, back to the Arrangement page; a page's button leaves it (SELECT stays the DJ filter here too). Lit while on. **Held** (half a second), on any page: **Lock** on or off (below). |
| HOME | The **Form** page (Dub until 1.4.0): how the piece unfolds (Energy, Vary, Motion, Drift). Again: the **Song** page (its intro, main and outro, 1.4.0); again: the Key page (tempo, root, mode, swing); again (BLN-1): the **Drop** page (the energy's descent after a Drop), and again back to Form; HOME blinks on the Key page. Held on for 1.5 s (nothing turned meanwhile): **a shake of everything**, the chord, the pings, the bass, the drums and the noise at once ("SHAKE ALL"), the page kept; again and again, to explore until something sounds right. |
| ENV · ARP · LFO · SEQ | The layers' pages: Chord, Pings, Bass, Drums, each its part (see [The pages](#8-the-pages)). Again: the layer's voice page (**Chord voice**, **Pings voice**, **Bass voice**; the drums' **Kick**), then its FM page or, for the drums, the **Hats** page and then the Pattern page, then back. The chord has two more: between its voice page and its FM page, the **Chord filter** page (Cutoff, Reso, Env, Env decay), and after its FM page (for every chord voice: its Colour is there, and on the voice page), the **Chord LFO** page, then the **Chord glide** page (1.6.0: one knob moved one way across a song, in Song and Set, or wandering slowly around its value), then back. Held (half a second): a **nudge** to the layer's sound; held on (1.5 s): a **shake** (below). |
| FX · GLO | The **Dub** page, the echo and the plate (Space until 1.4.0; FX again: the **Echo page**, the echo's blur and tone, the plate's size and its cloud, FX blinking; again, back); the **Set** page, the eight pieces by name, where PRESETS picks the piece and ALGORITHM sets its tempo, with the Mode, Endless, Song or Set, a set's Transition, LP, Segue or Mix, **Store**, your pieces kept as a stored set from the FM-1 itself, and **Load**, a stored set loaded from the FM-1 itself (GLO again: the **Setup** page, for what holds for every piece: Tune, MIDI, Pages, Values, Lights; again, back). The lit button shows the page. FX held: a nudge to the space; held on: a shake (a new echo time). **GLO held** (half a second, then let go): **saves** all eight pieces (a card, SAVED). Held on: at 1.2 s a card says KEEP HOLDING (let go then and it only saves); at 3 s the piece goes back to its recipe (a red card, RESET). **GLO held + PRESETS:** picks the piece on any page, in 3 seconds after the last click (that hold then neither saves nor resets). |
| SELECT | **The DJ filter**, on every page (its only place since 1.4.0's Chord pages; the Arrangement page's Open and Shut keys push on top of it): left shuts it (a low-pass, under water), right opens it (a high-pass, thin and bright, on the noise too since 1.6.0), both on the music, the kick left out, Off in the middle, where it stops on its way through (three clicks to leave it). **Each piece keeps its own** (since 1.6.0): it is saved with the piece, in a set and in a `.bln1` file, and comes back when you choose the piece (PRESETS, a set's next piece), the filter gliding there in about a tenth of a second, so the change makes no click; every recipe has it Off. While it turns, a big ring in the middle shows it (FILTER over it, the amount inside, Shut or Open under it); the page stays. The pages are on their buttons; the page's name, on the rule above the knobs, says where you are. |
| ALGORITHM | On a layer's page (Chord, Pings, Bass, Drums): that layer's **voice** (see [The voices](#the-voices)); on the Pattern page, the edited lane's sound alone (any kit's). On the Noise pages: its character. On the LFO pages: where the LFO goes, its **Target**, as their KNOB 4 (the Chord LFO's: Cutoff, Reso, Colour; the Noise LFO's: Filter, Tone, Air, Pan). On the glide pages: what the glide moves, its **Target**, as their KNOB 1 (the Chord glide's: Cutoff, Reso, Colour, Decay, Level; the Noise glide's: Filter, Tone, Air, Level, Width). On the Chords page: the walk's character (Home, Wander, Free, Prog). On the Set page: the lit piece's **tempo**, 1 BPM a click, more on a quick turn; playing, the music glides there. Anywhere else: **Drive** (BLN-1, see the Form page below; the screen stays on the spectrum, see [The screen](#4-the-screen)). The mode, a piece's choice, is on the Key page (HOME again). |
| PRESETS | The piece (see [The Berlin presets](#the-berlin-presets-bln-1)). While playing, the piece you turn to is mixed in from the next phrase, and the header names both on the way ([Changing piece while playing](#changing-piece-while-playing-bln-1)). **On the Set page (GLO), or with GLO held on any page:** no mix, the piece comes in at once, 3 seconds after your last click. **HOME held + PRESETS:** at once, with no wait. On the Play pages: the synth's Level instead. |
| KNOB 1–4 | The four values on the screen. A few clicks are always single steps; a quick turn speeds up, so half a turn sweeps the range. While a knob turns, its value shows large in the middle of the screen, in a big ring with its name and what it does under it, on a panel that darkens what's behind it (on the Chords and Pattern pages, which show the change themselves, there's no big ring; a step's own knobs, its key held on the Pattern page, have it). Under the page, each knob is its name and one of three pictures, drawn for what it is: **a ring** for an amount (its **number** inside it only for a moment when the page opens, 1.5 s, then it fades; and in the big ring while it turns); **a ring with its unit inside** for an amount that has one (the strip's Filter "LP 2.6k", the song's bars, the Feedback's seconds; shortened to the figure where it's long); or, for a **choice** (a few positions, or named values: a voice, Wander, Four, 64 bars, Sine, the Root, the Mode), **the word itself, large**, with a dot for each option under it, the chosen one lit (a thin bar with its place past twelve). To see the numbers always, Setup's KNOB 4 (GLO), **Values: Always** (they show inside the rings). A knob with **zones** (Motion, the Drums page's Hits, the Bass page's Density) has its ring in segments, a gap where each zone begins; while it turns, the big ring names the zone and says what it adds. A **centred** knob (0 in the middle: the voice pages' −50…+50 ones, the chord's Cutoff, the Noise voice's Tone, the Filter, the Form page's Energy and the Arrangement page's Wet) has a **notch** at 0: turning through, it stops there, and to leave it takes three clicks the same way, each within 3 s of the last (the first two are held back: a slow turn, a click a second, leaves it; a stray click doesn't). A grey knob does nothing there. |
| OCT− / OCT+ | On a layer's page (Chord, Pings, Bass, Drums or Noise, and their voice, FM, Hats and Pattern pages, and the Noise pages): that layer's **level**, 5 down or up a press (a big ring in the middle, in the layer's colour, BASS over it, the level inside, until a second after the last press); held, it keeps going. **Both together**, let go within a second: the layer **muted** ("BASS MUTED"), its level kept; again, back ("BASS ON"). The drums mute the kick and the hats together. These are the Arrangement page's mutes (white 1–6): a mute made here shows there, and the other way round. Held together for five seconds: the update mode (see [Troubleshooting](#11-troubleshooting)); a long press never mutes. (BLN-1) **On the Arrangement page (SEL):** the **tempo**, 1 BPM down or up a press, held it keeps going; the music glides there at 2 BPM a second, as with the Key page's Tempo, and the big ring shows where it's going. Both together: back to the piece's own tempo (its recipe's). **On the Play page (SEL twice):** the keyboard an **octave** down or up, two each way. **On the Pattern page:** with Play on 2 or 4 bars, the **bar** shown and edited; both together copy it into the next bar (see [SEQ: Drums](#seq-drums)). On the other pages they do nothing. (The pings' octave is on the Pings voice page, KNOB 1.) |
| MASTER | Volume. |
| SAVE | The **Noise page** (below: its part); again, the **Noise voice** (its Air, Tone, Decay and Width; SAVE blinks); again, **Noise LFO** (its wave and wander, as much as Drift says, on its filter, its Tone, its Air or its place, Pan); again, **Noise glide** (1.6.0: its Filter, Tone, Air, Level or Width moved one way across a song, in Song and Set, or wandering slowly around its value); again, back to the Noise page. (Its sends are its channel strip's, on the Arrangement page.) Held: a nudge to the noise; held on (1.5 s): a shake (another noise character). Saving is on GLO. |

**One rule for the buttons:** a button with one page stays on it when you press it again
(SEL); a button with several steps through them (HOME: Form, Song, Key; EDIT: Chords, Walk; GLO: Set, Setup; FX: Dub, Echo; SAVE: Noise,
Noise voice, Noise LFO, Noise glide; a layer's: its page, its voice page, its FM page; the drums': Drums, Kick, Hats,
Pattern; the chord's, Chord, Chord voice, Chord filter, Chord FM, Chord LFO and Chord glide). To leave a page, press
another page's button.

#### Pages: Basic and All

BLN-1 has more pages than you need while playing. **Basic** (Setup's KNOB 3, Pages: the default) steps each button
through its main pages only; **All** brings back the expert ones. In Basic:

| Button | Basic | All adds |
|---|---|---|
| HOME | Form, Song, Key | Drop |
| ENV | Chord, Chord voice, Chord filter | Chord FM, Chord LFO, Chord glide |
| ARP | Pings, Pings voice | Pings FM |
| LFO | Bass, Bass voice | Bass FM |
| SEQ | Drums, Kick, Hats, Pattern | |
| SAVE | Noise, Noise voice | Noise LFO, Noise glide |
| FX | Dub, Echo | |
| EDIT | Chords | Walk |
| GLO | Set, Setup | |

The hidden pages keep working: the presets set them, they sound as ever, and a nudge that moves one of their values
says so on its card (the page stays where you are). The page's place on the rule above the knobs ("PINGS 1/2") counts
the pages shown.

**The Arrangement page** (SEL; PERFORM until 1.4.0). The mixing desk: the screen shows every part's
level, and the knobs act on the whole music. Wet is 0 in the middle (the piece as it is), with the
notch there, so it's easy to find:

| Knob | Down | Up |
|---|---|---|
| KNOB 1 · **Spread** | the echoes narrower, all in the middle at 0 (the lows are always mono) | wider: each repeat further out to the sides than the one before (1.6.0), the first near the middle; at 100 the second repeat already wide |
| KNOB 2 · **Shape** | 0: no rides, the kick and the rumble as their knobs have them | up to 100: the kick filtered in over a song's intro and out over its outro; the rumble tight and clean early in each phrase, longer, louder and driven into its end (below) |
| KNOB 3 · **Wet** | the whole music drier: the chord and the pings up front, less into the echo, the noise dry | the whole music drowned: the chord and the pings almost all echo, more into the echo, the noise into the echo and the plate |
| KNOB 4 · **Duck** | 0: the music still, the kick on top of it | up to 100: each beat pushes the rest down, to −12 dB, the music pumping |

**Shape** (BLN-1, saved with the piece; every preset has it on, 40 to 70) rides the kick and its rumble across the
song, the way a DJ or a producer automates them, so the energy builds and lands:

- **The kick's filter.** In a song's or a set's intro the kick starts thin, high-passed (up to about 900 Hz at
  100), and opens over the intro, so the four on the floor is there from bar 1 but grows into its weight. In a
  song's outro it thins again over the second half (not in a set's hand-over: the floor stays whole for the next
  piece). The rumble keeps the room the whole time (it's fed from before the filter). The Kick strip's own Filter
  still works: Shape only ever thins it more.
- **The rumble.** On each bar's downbeat: tight (a shorter tail) and clean in the phrase's first four bars, longer
  and a little driven in bars 5 to 7, longest, a few dB louder and driven hardest in bar 8 (a gritty roar into the
  next one), back tight and clean on the next phrase's one; long and clean in a Break. How much you hear depends on the Kick page's Rumble: the presets with more of it (Dunkel,
  Hart, Floss) show it most.

At 0 the kick stays whole, and the rumble is the Kick page's Rumble alone, never driven.

**Spread** (BLN-1's name; Width until then, the Noise voice's Width is another thing) is how far the echoes spread to the sides (1.6.0: the dry parts stay in the middle), the piece's own, saved with it (the Echo page's until
1.4.0's space pages). **Energy**, here until then too, is on the Form page alone (HOME): one value, in
one place. The Filter isn't here any more:
it's on SELECT, on every page. The Open and Shut keys push on top of it. **Wet** moves the chord's
and the pings' dry against their sends (each piece's own balance, on no knob) and the echo's send
together, and the noise with them (its dry down, its plate and echo up): one knob for the whole
music, dry and close or lost in the echo. It's an offset on top of everything else, the channel
strips' sends included (below), which stay where they are. Wet is for playing: it isn't saved, and it
stays where it is when you change piece, back in the middle when the FM-1 starts.

**The virtual dub mixer** is the desk riding itself, as a dub engineer's hand on the faders and the
sends. How far its slow rides go is the Form page's **Drift** (1.4.0, the variety plan; its own knob
here before, Mixer): the same amount that moves the LFOs and the filter's sweeps (Raster's least, 20;
Floss's most, 70). Its moves (below) are the Form page's **Motion**, its first zone, Breathes (the
variety plan's step 3): Tresor's fewest (Motion 10), Spaeti's most (80). At Drift 0 the desk stays where you
set it; at Motion 0 nothing is ridden out.

- **The rides:** each part's level, its echo send and its plate send, the chord's filter and the
  echo's feedback move slowly, each to a new place every 10 to 60 seconds, gliding there over most of
  the wait. They start anywhere in the bar, not on the phrases' lines: about one in eight lands on one,
  as chance would have it (the records' changes about a quarter, DUB-1's own arrangement nearly half).
  How far they go is Drift's: at 100 a level from −1.5 to −7 dB down and +1 to +3 dB up, never more;
  a send −8 to +6 dB; the filter half an octave either way. The kick moves least (its level only,
  ±1.5 dB): it never leaves the classics.
- **The moves** (Motion's): now and then, one thing more: a part ridden right out and back over a few
  bars (the pings, the hats or the noise; the chord or the bass down 12 dB, never out, the bass more often
  as Motion rises; with Kick on Four, every BLN-1 preset, the hats stay too, so the groove never stops), or a part's echo send swelled for a bar or two (the chord's, the pings', the hats' or the
  noise's), the feedback with it, the repeats left to ring. One at a time: about one a minute at Motion
  40, growing straight from none at 0, and up to one and a half a minute at 100. Half of them start on a
  phrase's line, half anywhere. The kick isn't ridden out: Motion has its own drop-out for it (see
  [The arrangement](#6-the-arrangement)).
- **Around your settings:** the rides move offsets around the knobs; your values stay as you set them.
  Turn a Level and the ride goes on around the new one.
- **When it rests:** the moves come only in Full and Groove phrases, never in a Break or a Thin, and
  not in a song's intro or outro (the song's; its rides are half as deep there); **Lock** and dub hold
  rest it all (nothing new; what's under way ends). Drift turned to 0, every ride glides home over four
  bars; Motion turned to 0, a move under way goes back.
- **On the screen:** the meters' white notches move with the rides, where each part's level is now; a
  held strip's Level, Echo and Plate knobs show the ride as the LFO's moving knob does: a band from
  your setting to where the ride has it, a white dot there.

![The Arrangement page with Drift at 100 after a minute: the white notches off their settings, where the rides have the levels now](img/screen-mixer.png "The dub mixer riding")
![The Chord strip held while the dub mixer rides: LEVEL, ECHO and PLATE each with a light band from the knob's value to a white dot, where the ride has it](img/screen-strip-ride.png "A strip's knobs showing the ride")

**Duck** is the piece's own (it was the Drums page's KNOB 4 until 1.3.0), saved with it: how far
each beat pushes the rest down, letting it back in over a little more than a tenth of a second. A
kick ducks it fully; a beat without one a little less, and less again while the arrangement has the
kick out (a Break), so the music keeps breathing (the ghost duck). The noise is ducked deeper than
the music. Up to 50 it's mostly the bass that pumps (to −12 dB at 50), the music dipping lightly;
past 50 the music goes down with it, to −12 dB at 100 (since 1.6.0: before, the music dipped 2 dB at most).

![The Arrangement page: ENDLESS and the bar and time at the top, the skyline level under them, eight rows of LED segments, CHD, PNG, BAS, KCK, HAT, NOI, SYN and MST, each with a white fader marker, the kick's and the master's reaching orange; under the master, DUCK, its yellow segments from the right; SPREAD, SHAPE, WET, DUCK](img/screen-perform.png "The Arrangement page")

**Where the set is, and what comes next** (BLN-1). The page's top line names the part of the song playing,
INTRO, MAIN or OUTRO in its colour, with the bars left of it. At the right it names the next noticeable
change and counts the bars to it: *BREAK IN 6*, *DROP IN 5*, *HATS IN 3*, *OUTRO IN 12*. Orange means
busier (DROP, DRUMS IN, KICK IN, BASS IN, HATS IN, CHORD IN); yellow means emptier (BREAK, the same parts
OUT, OUTRO, NEXT SONG, END). While it's more than 8 bars away the words stay grey. In its last bar they
become a solid tag that flashes and counts the four beats.

Under the line is **the skyline**: the bars around now, each as tall as it is busy, moving to the left. The
white line is where you are, with the last 4 bars behind it and about 28 ahead; the next change's first
bars are in its colour. The kick weighs the most, then the bass and the hats. A part you muted, or whose
level is 0, doesn't count.

It knows the song's intro and outro all along, and a scene (S1–S3) from the moment you press its key; once a
scene plays, it counts to its drop. The breaks and thinner stretches that Motion adds by itself (at 40 and
over) are decided a bar before they come, so they are announced for that one bar. Outside a song the line
reads ENDLESS, with the bar and the time since PLAY while nothing is coming. (The header's song line, the
whole song at a glance, stays on the other pages.)

![The Arrangement page in a song, a scene armed: MAIN and its 60 bars left at the top left, BREAK IN 4 at the right in yellow; under them the skyline, tall bars up to the break, low ones after it, its first four yellow](img/screen-arrangement-song.png "What comes next")

**The meters.** A row a part, top to bottom, as the white keys 1–7: the chord (CHD), the Play page's synth (SYN, in teal, BLN-1), the pings (PNG),
the bass (BAS), the kick (KCK), the hats (HAT: the shaker and the open hat, with the rim and the clap),
the noise (NOI), and under them the master (MST).
The synth has its own voices, so CHD and SYN each show their own part (the chord is muted as a Play page
opens the synth; white 1 brings it back, both playing). SYN is dimmed while
the synth is off, dark while it's muted (white 2, or OCT− and OCT+ together on a Play page), and its white notch
is the synth's Level (PRESETS on the Play pages). Each row is a meter of LED segments, left to right, from −48 dB to 0 dB, 2 dB a segment:

- **The lit segments:** the part's level as it plays, its peaks: up at once, falling back at about
  20 dB a second. The parts are measured dry, as each goes into the mix (their echo and plate are
  in the master, not in their rows), before the duck; the master as it goes out, after MASTER.
- **A lone segment above them:** the peak held, for a second; then it falls back.
- **The white notch** through a row: the part's level setting (its strip's Level, below; OCT− / OCT+ on
  its page), as a fader's position, 0 at the left, 100 at the right. Turn a level and it moves; the
  dub mixer moves it too, where its ride has the level now. The
  kick's and the hats' are their own faders, 50 in the middle as the piece has them; the drums' level
  (OCT− / OCT+ on the Drums pages) moves both.
- **Colours:** green, yellow from −12 dB, red in the top 4 dB, on every row. (A test build can
  colour each row in its layer's colour instead, the master white, its top two segments amber and red;
  the release has the classic colours.)
- **A muted part's row is dark** (its notch kept, grey); with a **solo** on, the rows soloed out are
  dimmed, the one you hear bright.
- **DUCK**, under the master, a row as the others: the duck, as a compressor's gain reduction, eating segments from the
  right with each kick (2 dB a segment): on the bass while it plays (the deepest, the pump you
  hear), else on the rest of the music. Duck at 0, it stays dark.
- **Red at the top of MST** means the output is at full scale: the soft clip is squashing it, and
  a red **!** lights in the header, on every page, for a second (turn MASTER or a level down).

On the Arrangement page, each key says what it did on a card in the middle for a moment (under a second, so the
meters under it show the effect): a mute ("PINGS muted", in the part's colour), a solo, a move as you press it
("CHORD THROW: every stab into the echo"). A page's button **leaves the Arrangement page**: the keys are the scale again
(the mutes and solos stay), and SEL brings it back.

**Hold white 1–7** for a part's **channel strip**, as on a mixing desk: KNOB 1–4 that part's
**Level**, **Echo** send, **Plate** send and **Filter**, until you let go. White 1 the chord, 2 the
synth, 3 the pings, 4 the bass, 5 the kick, 6 the hats (with the rim and the clap), 7 the noise: the meters' rows,
top to bottom. The strip comes up after a third of a second held, or at once if you turn a knob; its
name shows on the rule above the knobs ("KICK STRIP"), its row on the meters is lit behind, its knobs are in
its colour, and the big ring names what you turn ("HATS ECHO"). Let go and you're back on the
Arrangement page. A **tap** still mutes the part: the mute comes as you let go (a hold mutes nothing).
The **synth**'s strip (BLN-1, white 2) has its own four knobs, the Play page's: **Level**, **Cutoff**, **Drive** and **Crush**.
Its echo, plate and filter are the chord's strip's, as it plays the chord's voices.

![A channel strip: white 1 held, the chord's: its meter row lit, CHORD ECHO 60 in the big ring, LEVEL 42, ECHO 60, PLATE 50, FILTER Off](img/screen-strip.png "A channel strip")

| Knob | What it does |
|---|---|
| KNOB 1 · **Level** | the part's level: the same as OCT− / OCT+ on its page (the noise's too). The kick's and the hats' are their own: 50 as the piece has them (×1), about 12 dB down at 0 and 12 dB up at 100; the hats' is the Hats page's Level (the shaker and the open hat; the rim and the clap go with the drums' level, OCT− / OCT+ on the Drums pages, which moves the kick and the hats too) |
| KNOB 2 · **Echo** | how much it sends into the echo: 50 as the piece sends it, 0 none, 100 twice as much (+6 dB). The bass sends none in every piece (0): turn it up for a dub bass throw. The hats' is the hats', the rim's and the clap's. The kick sends none in every piece (0): turn it up and it goes into the echo too (100 a full send). The kick and the bass send a driven copy of themselves, as through a desk's overdriven aux (the echo leaves out the lows, so a clean kick or sub barely reached it): they echo as a dark thump, their dry sound untouched. The kick is low-passed before it is driven, so its echo repeats its body, a low "doom", not its click |
| KNOB 3 · **Plate** | how much it sends into the plate, the same way: 50 the piece's, 0 none, 100 twice (the kick's from 0, as its Echo). The kick's is its driven copy too (not low-passed first, so the plate keeps its attack); the bass's sends it clean up to 50 (every piece's, as before) and adds the driven copy past 50, all of it at 100 |
| KNOB 4 · **Filter** | a filter on the part, before its sends (so its echo and its plate are filtered too), centred like the DJ filter: **0 off** (nothing run). **Left, a low-pass** (12 dB an octave; 6 dB while the FM-1 is near its limit, the engine shedding work, then 12 again): the part darker, from about 18 kHz at −1 to about 200 Hz at −50 ("LP 800"). **Right, a high-pass** (6 dB an octave, as the Low cut was): the part thinner, from about 20 Hz at +1 to about 2.5 kHz at +50 ("HP 290"); the old Low cut's 600 Hz is near +36. The chord keeps its own gentle cut at about 160 Hz under it; the kick's leaves the rumble be (its own knob, on the Kick page). (Until 1.4.0's last builds, the Low cut: the high-pass alone, 0–100) |

![The Synth strip: white 2 held, the SYN row lit, SYNTH CUTOFF 65 in the big ring, LEVEL 65, CUTOFF 65, DRIVE 20, CRUSH 20](img/screen-strip-synth.png "The Synth strip")

![The chord's strip, its Filter turned left: CHORD FILTER LP 2.6k in the big ring, the low-pass darkening the chord and what it sends](img/screen-strip-filter.png "A strip's Filter, a low-pass")

![The Kick strip: white 5 held, its meter row lit, KICK FILTER HP 110 in the big ring, LEVEL 70, ECHO 0, PLATE 0, FILTER HP 110](img/screen-strip-kick.png "The Kick strip")

![The Hats strip: white 6 held, HATS ECHO 60 in the big ring, LEVEL 50, ECHO 60, PLATE 50, FILTER Off](img/screen-strip-hats.png "The Hats strip")

![The Noise strip: white 7 held, NOISE PLATE 60 in the big ring, LEVEL 30, ECHO 50, PLATE 60, FILTER Off](img/screen-strip-noise.png "The Noise strip")

A thrown stab (and any part thrown with its black key) still goes into the echo whatever its strip's Echo, and the Arrangement page's Wet
moves everything on top. The strips are the piece's, saved with it.

**Hold white 8 for the master EQ** (BLN-1), a DJ mixer's three-band EQ on the whole mix: KNOB 1–3 are **Low**,
**Mid** and **High**, until you let go. Each is flat at 0 in the middle (it stops there on the way through, as
every centred knob), boosts up to +6 dB to the right, and cuts down to the left the way a DJ mixer's knob does
(about −4 dB at −10, −12 dB at −25, −28 dB at −40), the band **killed** at the far left ("Kill"). The bands
split at about 250 Hz and 2.5 kHz, as an isolator's: Low is the kick and the bass, Mid the chords, the pings and
the snare's body, High the hats and the air. Turn Low to Kill in the last bars before a drop and back to 0 on the
downbeat. KNOB 4 does nothing. The MST row is lit behind while you hold the key, and the big ring names the band ("EQ LOW").

The EQ is for playing, as on a mixer: it isn't saved, and it stays as you set it when the piece changes (in a set
too), until you turn it back or switch the FM-1 off. While any band is off 0, an orange **EQ** tag shows at the
right of the Arrangement page's rule, so a kill can't be forgotten. A tap on white 8 does nothing but say "hold".
With all three at 0 the EQ is out of the sound completely (it fades in and out over about 20 ms).

![The master EQ: white 8 held, the MST row lit, EQ LOW Kill in the big ring, LOW Kill, MID 0, HIGH 0](img/screen-eq.png "The master EQ")
A page's button goes to its page (HOME: the Form page). The keys, from the lowest up, are the parts (a black key a
part's solo and throw), white 8 the master EQ, the global moves (white 9–12) and four effects (white 13–16); black 6–8
the **scene keys S1, S2, S3** (S1 the Drop, S2 Tunnel, S3 Rebuild); the three right-most black keys are the **sound keys U1, U2, U3**.
Each key that does something is lit:

| Keys | Notes | A tap | Held |
|---|---|---|---|
| **White 1–7** | F3 G3 A3 B3 C4 D4 E4 | mutes the chord, synth, pings, bass, kick, hats, noise (and back) | that part's channel strip on the knobs (above) |
| **Black 1–5** | F♯3 G♯3 A♯3 C♯4 D♯4 | solos the chord, pings, bass, kick, hats (and back); the chord's **twice**: the synth thrown | **throws** that part into the echo while held |
| **White 8** | F4 | nothing | the **master EQ** on the knobs: Low, Mid, High (above) |
| **White 9–12** | G4 A4 B4 C5 | | the global moves: **Echo**, **Open**, **Shut**, **Cut** |
| **White 13–16** | D5 E5 F5 G5 | | four effects: **Riser**, **False stop**, **Wash**, **Stutter** |
| **Black 6** | F♯4 | **S1, the Drop**: the preset's picked drop, a scene (below); again while it plays, on to its end; again, called off | alone, half a second: the **outro**, from the next phrase (again: back to the main), as HOME held + PLAY; with white 1–4 tapped: **Drop 1–4** picked |
| **Black 7** | G♯4 | **S2, Tunnel**: a scene of 32 bars, the filter shutting round the running kick, then opening into the landing (below; BLN-1) | |
| **Black 8** | A♯4 | **S3, Rebuild**: a scene of 32 bars, down to the kick alone, then a part back every 4 bars (below; BLN-1) | |
| **Black 9–11** | C♯5 D♯5 F♯5 | the **sound keys U1, U2, U3**: an industrial sound, struck on the next beat, 8th or bar (BLN-1) | struck on every one until you let go; its page: the knobs its Sound, Pitch, Sync, Echo |

The black keys 1–5 are the parts in the whites' order; the synth has none of its own (the chord's, twice, throws it) and
the noise none.

A **move** and a **scene** are different things: a move (Echo, Open, Shut, Cut) lasts as long as you hold its key; a scene
(S1–S3) is a tap, and plays by itself for a number of bars.

- **White 1–7, the chord, synth, pings, bass, kick, hats and noise:** a tap mutes the part, another brings it
  back (the mute as you let go: held, the key is the part's channel strip, above); lit while it plays.
  The levels stay as they are (a true mute: the strips' Levels don't move). They
  are the same mutes as OCT− + OCT+ on a layer's page (there, the drums' mute is the kick's and the
  hats' together): a mute made either way shows on the other. The mutes stay when you leave the Arrangement page.
  The music goes on underneath: a muted part comes back where it would have been. The synth's (white 2) is the Play
  page's OCT− + OCT+; the chord still rests while the synth is on, muted or not.
- **Black 1–5, a tap: solos.** A tap solos the part: the others go quiet (their echoes and reverb ring out). Solo
  more than one and they play together; tap again to let one go. A soloed key blinks; the white keys show what you
  hear. SOLO shows in the header, at its right end. Solos stay when you leave the Arrangement page, as the mutes do.
- **Black 1–5, held: throws** (past a third of a second; the key goes dark while it throws, and the release
  solos nothing). As a dub engineer slams a part's aux: the part goes into the echo while you hold it (6 dB under its
  own level since 1.6.0: at its full level it was almost deafening), whatever its strip's Echo and the piece's Echo (even at 0), and the echo's feedback climbs towards its top, so
  the repeats stack up over each other (the loop's soft clip keeps them in); the strikes stop ducking the repeats.
  It comes in over about 15 ms; let go and it leaves over about 60 ms, the feedback back where it was and the
  repeats ringing on. The **chord**'s also throws every stab ("CHORD THROW: every stab into the echo"), with the
  second head. The **pings**, the **hats** (with the rim and the clap) and the **kick** go in as they are. The
  **bass** goes in driven, as an overdriven aux: the echo takes nothing under about 350 Hz, so a round bass (Sub)
  would throw almost nothing; driven, its harmonics are heard. (1.4.0: the throws were nearly inaudible before:
  they went through the piece's Echo and the strip's send, the bass and the hats 10 to 25 dB under the part.)
- **Black 1 twice, quickly: the synth thrown** (BLN-1), while the Play page's synth is on (its loop going, or MIDI channel
  2 playing): "SYNTH THROW", until you let the second press go, and for a beat at least. The synth has the chord's voices,
  so it's the same throw. Meanwhile a single tap solos the chord a quarter of a second later: it waits for the second.
  With the synth off, black 1 is the solo at once, as the others. Another part's solo quiets the synth too; the chord's
  keeps it.
- **White 9–12, the global moves, held** (lit; dark while held):
  - **Open:** the music thins and brightens over the kick: a resonant high-pass on everything but
    the kick (the noise too, since 1.6.0) sweeps up to about 400 Hz, and the chords' filter opens three
    octaves and sings, the echo's band-pass and the pings brighter with it.
  - **Shut:** the music goes under water while the kick keeps pumping: a low-pass on everything but
    the kick and the noise sweeps down to about 230 Hz, the chords' filter and the echo's band-pass closing with it.
  - **Cut** (Drop in DUB-1): the floor falls away: the kick and the bass out while held (the bass let go at once),
    both back on the next beat when you let go. The kick's mute (white 5) takes it out until you
    press again; Cut is the move you hold for a bar or two and release on the downbeat.

  - **Echo:** the echo pushed: everything into it, feeding back more. Every part but the kick goes in
    as a throw at a fifth of the strength (14 dB under a black key's), the piece's echo send to full, and
    the feedback up with it, so the repeats build up (since 1.6.0: before, only the send and a
    little feedback, hardly heard).
  - Each sweeps in over about half a second; letting go eases back (to where the Filter knob is).
- **White 13–16, four effects, held** (lit; dark while held): **Riser** (a noise sweeping up, an octave and a half a
  second, louder as it climbs: a build into the next phrase, gone the moment you let go), **False stop** (the music
  stops for as long as you hold: below), **Wash** (BLN-1: the dry down, everything into the echo
  and the plate) and **Stutter** (a sixteenth of the mix caught and looped).
  - **False stop** (in Freeze's place): press it and every part drops out at once, only the echo and the reverb still
    ringing. Two beats later the chord is struck once, alone, into the echo; then silence for as long as you hold. Let
    go and everything slams back together **on the next beat**: the kick, the chord and a crash. To land on the one,
    let go during the bar's last beat; a hair late, just after a beat, still counts as on it. The song keeps counting
    underneath, so you come back in time. A part you have muted stays out. While the Play synth is on it has the
    chord's voices, so the stop has no lone chord.
- (BLN-1) **Black 6–8 (F♯4, G♯4, A♯4), the scene keys S1, S2, S3.** A **scene** is a short arrangement
  of the piece's own parts (a drop: 32 bars), as a producer arranges a breakdown, a build and a return: blocks of bars,
  each with its parts out, thin, in or full (the pads raised while the drums are out), a build (the filter
  opening on the chord, the hats coming in, Drive climbing; no noise riser and no clap roll), the DJ filter
  swept, the space dry or washed (the echo and the plate up, wetter, more and longer chord stabs), maybe one hit on a
  beat (a sound key, or the chord thrown into the echo) and a landing (the chord struck, no crash). Then
  the piece goes on as it was. **A tap** arms it (the key blinks) and it starts on the next phrase's downbeat;
  the key blinks while it plays and goes dark on the bar it lands. **Again** while it plays: on to
  its last part (a drop lands on the next bar); again there, or while it is armed: called off. Another scene key while
  one plays: that one stops, this one is armed. Not in a song's intro or outro. While a scene plays, the piece's
  own sections, fills and Motion's moves wait.

  **S1 is the Drop**, the set's climax. Each preset has four, picked by **holding S1 and tapping white 1–4** (the
  card says which: "DROP 2 · Fermata, 32 bars"; the pick is kept, saved, for every piece: Drop 2 is each preset's
  second). Every drop has the same frame, phrase-locked (Ugo's, 2026-12-16): from the next phrase's downbeat a
  **breakdown of 16 bars**, a **build of 8**, then **the drop** on the next phrase's downbeat and its **8 bars**;
  each has its own flavour in all three. All four are clean: no rising noise, no clap roll, no crash (Ugo's, 2026-12-22;
  for a rising noise, hold Riser, white 13):

  | Drop | Breakdown (16) | Build (8) | Drop (8) |
  |---|---|---|---|
  | **Impact** | no drums: the pads washed, the filter shutting, then opening on them, the pings up | light hats and still no kick, the filter all the way open; the last bar silent but for the chord struck once into the echo | everything at once and at its fullest, Drive at its top (open hats, claps, a busier bass); the descent follows |
  | **Fermata** | deep: the pads washed, the filter shut far | the filter opens on the chord, the hats and the pings come in; the kick and the bass out | two beats of near-silence where the drop is due, the chord struck alone into the echo; everything lands on beat three; the descent follows |
  | **Fake-Out** | busy: the pads and the pings up, the hats ticking in its second half | the filter opens on the chord, the hats come up; the kick and the bass out | it lands on a bare pause (2 bars: the chord struck, washed, no drums), then the real drop; the descent follows |
  | **Anti-Drop** | the bass stays under the pads | the bass goes too; the filter opens on the chord, the hats come in | it pulls back: the kick and the bass alone, the filter shut, dry; the rest back over the last 4 bars as the filter opens |

  Drop 1 is Impact on every preset, the most powerful of them. Drops 2 to 4 are Fermata, Fake-Out and Anti-Drop; on the
  deep presets (Ufer, Glas, Frost, Dunkel) Anti-Drop, Fake-Out and Fermata.

  The drops that land (Impact, Fermata, Fake-Out) go on into the **energy's descent**, five stages, each some phrases
  long (set per piece on the Drop page, HOME a fourth time; a stage at 0 is skipped):
  1. **Peak** (2 phrases): maximum impact. Energy pushed up (+30 over the knob: more notes, hits and stabs, the
     hats louder), the filter a little open, every phrase Full and four on the floor, no Breaks and no kick
     drop-outs.
  2. **Release** (1 phrase): the track breathes. The push eases back to the piece's own energy, no cut.
  3. **Bridge** (1 phrase): hypnotic. A little under the piece's energy, the phrases held (as Lock), the echo
     and the space rising.
  4. **Settle** (1 phrase): a steady groove. The section a Groove, the echo and the space easing back.
  5. **Lock in** (4 phrases): the piece's own energy, the phrases held, Full: a consistent, comfortable floor.

  **Hold S1** for half a second alone and it calls the **outro** from the next phrase, as HOME held + PLAY does
  (again: back to the main); the scene comes as the key is let go, a quick tap.

  **S2 is Tunnel and S3 is Rebuild**, two scenes as long as a drop (32 bars, from the next phrase's downbeat) but
  cleaner: no riser, no clap roll and no crash, and the kick keeps running until the bar before the landing. The same
  for every preset:

  | Scene | Bars 1–16 | Bars 17–24 | Bars 25–32 |
  |---|---|---|---|
  | **Tunnel** | the filter shuts round the running kick while the echo grows; the hats and the noise fade out at its deepest | the filter opens again and the hats return; one bar without the kick | everything lands together, the chord first up, then at its own level |
  | **Rebuild** | down to the kick and the bass, then the kick alone with U1 struck on the first beat; then the hats, then the pings, 4 bars apart | the bass back, then the chord out of the filter; one bar without the kick | the same landing |

  Rebuild strikes whatever sound U1 is set to. Pressed again while it plays, either goes straight to its landing, on the
  next bar. (Gate and the Wail siren had these keys before; a set's cues can still play both.)
- (BLN-1) **Black 9–11 (C♯5, D♯5, F♯5), the sound keys U1, U2, U3** (lit; dark while one sounds, blinking while
  it waits). Each plays one industrial sound, **locked to the groove**: tuned to the piece's key (its root, or a note
  of the key with Pitch), and struck on the grid, never between. **A tap** arms it (the key blinks) and it strikes on
  its next Sync point: the next 1/16, 8th, beat or bar. **Held**, it strikes on every Sync point until you let go,
  a roll on the 16ths or a hit on every bar. Stopped, a tap strikes at once (to hear it). Each key has its own voice,
  so the three can sound together. Each goes into the echo as its Echo knob says.

  | Key | Starts as | The sound |
  |---|---|---|
  | C♯5 | **U1: Squelch**, on the next 8th | a dark, rubbery FM pluck an octave down, through a low-pass, deep in the echo (Echo 90: the repeats stack up) |
  | D♯5 | **U2: Steam**, on the next 8th | a hiss of steam, a burst of high noise |
  | F♯5 | **U3: Boom**, on the bar | a deep hit falling into the root, two octaves down |

  The other sounds to pick: **Clank** (a short, hard metal knock), **Spark** (a tiny high zap), **Press** (a
  hydraulic thump, falling into place), **Ratchet** (a noise click struck four times, a 1/32 apart), **Stab** (one
  note of a dub techno stab, bright and darkening), **Shot** (a short wooden rim shot), **Tom** (a tuned tom, a fifth
  falling: held, a roll), **Clap** (three quick flams), **Perc** (a short conga), **Blip** (a bright FM bleep), **Ride** (a
  metal ride), **Snare** and **Bell** (an 808-style cowbell).

  **Held, a sound key is its own page**: **SOUND KEY · U1** and the knobs ride it while you hold it (it keeps
  striking meanwhile, so you hear each turn):

  | Knob | | Sound keys |
  |---|---|---|
  | 1 | **Sound** | Tom, Steam, Boom, Clank, Spark, Press, Ratchet, Stab, Shot, Clap, Perc, Blip, Ride, Snare, Bell, Squelch |
  | 2 | **Pitch** | an octave down to an octave up, a note of the key a click (0: the root) |
  | 3 | **Sync** | when it strikes: the next **1/16**, **8th**, **Beat** or **Bar** |
  | 4 | **Echo** | its send into the echo, 0 to 100 (U1 35, U2 25, U3 20) |

  Every key here keeps its own four settings, as a box's knobs stay where you left them: its next tap or hold
  starts from them. A tap uses them; the knobs move them only while the key is held. They are saved with the
  project and the same for every piece (format 34; an older save gives them as they start, and a save from before
  the sound keys gives U1–U3 as they start). Pitch steps through the key's notes, so a piece in another key keeps it
  in its own; when the scale changes it moves to its nearest note. Pitch has the centred knobs' notch at 0.

  Leaving the page lets a held key go.
- **SEL again: the Play page**, the keys a synth (see [SEL again: Play](#sel-again-play-bln-1)).
- MIDI notes in still change the scale (channel 1; channel 2 plays the synth).

**Lock** (SEL held for half a second, on any page; held again, off). The groove stays as it is:
each new phrase keeps the kick's shape, the noise's groove, the drums' and the bass's phrase plan
(its B bars still B: see [The arrangement](#6-the-arrangement)) and the shaker's pattern, and
the bass's borrowed groove rests. The sections still come and go, the
chords still move, and the stabs and the pings play on as Vary has them. LOCK shows in red
in the header, at its right end, the phrase's eight cells all alike, and a card says it ("the groove kept",
"the groove free"). A tap on SEL is still the Arrangement page. Lock isn't saved: the FM-1 starts with it off.

**The Chords page** (EDIT tapped): the chord machine, in view. The progression is eight slots. Each
slot is one of three:
- a chord from **the walk**, in teal: the random walk over the scale's degrees (see
  [The arrangement](#6-the-arrangement)). It's a degree of the scale, so it follows the key and the
  mode when you change them;
- a chord **you wrote**, in white: as written, whatever the key;
- a **gap**, "(HOLDS)": the chord before it goes on.

Under the slots, a **keyboard** (C3 to G5) shows the chord of the slot you're editing, its four notes lit as the
stabs play them (the root marked with a dot): white for yours, teal for the walk's, as their names. On a gap it shows
the chord the gap holds, dimmer. It follows the slot as you move to it, and the chord as you change it.

![The Chords page on Ufer: the eight slots, slot 1 (Dm) playing; under them the keyboard, the chord's notes lit, its root dotted; SLOT 1, CHORD Minor, TYPE Triad, PLAY Hold](img/screen-chords.png "The Chords page")

| | |
|---|---|
| KNOB 1 · Slot | the slot you're editing (1–8), outlined on the screen |
| Keys | its root, any note (lit on the keys). A walk's chord becomes yours, keeping its kind and type; a gap becomes a minor chord on it |
| KNOB 2 · Chord | its kind: Empty (a gap), Major, Minor, Sus2, Sus4, Dim, Aug. Turning a walk's chord makes it yours |
| KNOB 3 · Type | Triad, 6, 7, Maj7, 9, 11, Add9 |
| KNOB 4 · Play | **Hold**, **Loop** or **Walk** |
| ALGORITHM | the walk's character: **Home**, **Wander**, **Free** or **Prog**. Its chords (the teal ones) are walked again at once, all but the one playing; yours and the gaps stay. The character shows at the left of the knob row (no line on top any more) |

**Home, Wander, Free, Prog** (ALGORITHM; Wander is the default, Prog on the Berlin presets) set how the walk moves, from the most settled to the
most varied. Turning ALGORITHM rewrites the walk's chords on the page straight away, so you see and hear the
change; in Loop it rolls a new loop from the teal slots (turn until you like it, then leave it). **Home** goes back to the home chord often (about two times in three) and leans on the IV, the
way DUB-1 has always moved. **Wander** goes home less, spreads over more of the scale's chords and rarely
bounces straight back to the chord before last. **Free** goes home least and treats the other chords evenly.
**Prog** keeps to the moves of progressive techno, in a minor key: home (i), then bVI, bVII, iv, bIII or v, and
always back home within four chords. Only triads, now and then a sus2 or add9 when the mode has that note, voiced
close: no sevenths, nothing that clashes. The Berlin presets walk this way.

**Hold** (the Berlin presets start here): the chord playing stays. Change and the walk wait; **EDIT held** still
moves on by hand, and turning Play to Walk lets it go.

**Walk** (DUB-1's Endless): a new piece starts with eight chords from the walk, from home. The chord
playing is always slot 1. When it moves on (every Change bars, the Chord page's, or EDIT held), every slot moves up one:
a gap stays a gap, your chords stay yours. The walk then writes a new chord into slot 8, so you see
the chords coming and can change them before they arrive.

**Loop:** the eight in turn, from the one playing, a chord every Change bars, round again after the
last that isn't a gap. Nothing new is written. Gaps at the end make the loop shorter. Switching from
Walk to Loop keeps the eight you see, to catch a progression you like as it goes by. Back to
Walk, the one playing moves up to slot 1 and the walk goes on.

Editing the slot that's playing is heard at once. The slot playing is lit; in Loop the other pages
show "2/4" under the chord's name. EDIT again: the Walk page (below), and again back here; any page's button
leaves the page.
**EDIT held** (half a second), anywhere, moves to the next chord. The slots are kept with the piece.

#### The Walk page

**EDIT again** from the Chords page, with Setup's Pages on All (Chords 1/2, Walk 2/2): how far the walk moves, on the **circle of fifths** (C at
the top, a fifth a step clockwise, so neighbours are close chords and the far side is far away).

| | |
|---|---|
| KNOB 1 · Walk | the walk's character: **Home**, **Wander** or **Free** (the same as ALGORITHM, here or on the Chords page) |
| KNOB 2 · Change | how long a chord lasts, 2 to 64 bars or Hold: the Chord page's Change, the same setting |
| ALGORITHM | the walk's character, as on the Chords page |

What it shows:
- **The twelve notes** named round the circle, the key's bright and the others faint.
- **The chord's root**: a single dot, white with each kick (red in dub hold).
- **When the chord changes**, an arrow from the root before to the new one, fading over four bars: a step to a
  neighbour is a close move, a jump across the circle a far one.
- **Round the outside**, dots filling up on the way to the next chord (Change).
- **At the left**: the chord's name, the walk's character (or LOOP and where it is, "2/8"), and the eight slots'
  chords in two columns, the one playing lit (a gap: the chord before it holds).

![The Walk page on Ufer: the circle of fifths, the root's dot on D, the chord's name Dm, LOOP 1/1 and the slots' list at the left, slot 1 Dm lit; WALK Prog, CHANGE 64 bars](img/screen-walk.png "The Walk page")

#### REC held: dub hold while held

(BLN-1, UX plan) The effects grid that REC held used to show is gone: nine of its sixteen effects were already on
the Arrangement page or inside the Drop, and the two worth keeping moved there too. Hold REC for a third of a second
and dub hold is on **only while you hold it**: the echo and the reverb stop listening and repeat what they hold;
let go and they listen again ("DUB HOLD HELD", then "OFF"). A tap still turns dub hold on and off for good. If it is
already on, holding REC leaves it on.

Where the grid's effects are now: Riser, Wash and Stutter on the Arrangement page's white 13, 15 and 16, with the False
stop on 14 in Freeze's place (Time x2, Tape stop, Pump and Freeze gone from the keys);
Gate gone from the keys too (black 7 is S2, Tunnel); Throw on each part's black key held; Low-pass and High-pass as Shut and
Open (white 11 and 10) or the SELECT knob; Swell as Echo (white 9, stronger); Siren gone from the keys (black 9–11 are the sound keys); Riser
on white 13. Wah, Phone, Verb, Crash, Pump and Gate are no longer on the keys (a set's cues can still play
every effect).

**The nudge** (ENV, ARP, LFO or SEQ held for half a second). The layer's sound takes a step somewhere new:
three or four of its sound values move, each up to an eighth of its range (up to 12 on a −50…+50 value), like a
random walk. The walk is pulled back to the piece's recipe: the further a value has gone, the likelier its next
step goes back (a quarter of the range away, always), so nudging again and again explores round the piece's
sound and never wanders off. A card in the middle, outlined in amber, says the biggest change
("CHORD NUDGE", "Env amount −8"), and the page with that knob comes up, the knob lit (the layer's voice
page, or its FM page, the Hats page, the Noise page: wherever it moved most; on the Arrangement page,
you stay where you are).

**The shake** (keep holding, 1.5 s): the wild one. The layer gets **another voice** (the drums another kit;
the chord's Noise is left to ALGORITHM) and every one of its sound values takes a big step. A red card says the
new voice ("CHORD SHAKE", "Keys").

**Shake everything:** hold **HOME** for 1.5 s (without turning anything) and the chord, the pings, the
bass, the drums and the noise all take a shake at once, one card for all ("SHAKE ALL"); you stay on the
page you're on. Do it again and again to explore the piece's variations until one sounds right, then
save it (GLO held) or keep it with Lock (SEL held).

| Held | Nudges |
|---|---|
| ENV | the chord: Attack, Colour, Reso, Decay, Cutoff, Env and Env decay; on an FM voice, its ratio and feedback too (the page shown: Chord voice, or Chord filter when Reso, Cutoff, Env or Env decay moved most, or Chord FM when the FM did) |
| ARP | the pings: Tone, Ratio, Length, Bend (an FM voice: its upper ratio and feedback); now and then one note of one loop (the page shown: Pings voice, or Pings FM) |
| LFO | the bass: Bite, Shape, Gate, Glide, the Fifth (an FM voice: its ratio and feedback; the page shown: Bass voice, or Bass FM, or the Bass page for the Fifth); its shake also moves the **groove** to a neighbour (Drone, Offbeat, Dotted, Sync, Roller, in that row; from Quadrant to Roller, never into it) |
| SEQ | the drums: the kick's tune, length and punch, the hats' tone and level (the page shown: Kick, or Hats) |
| SAVE | the noise: Tone, Density, Decay, Air (the page shown: Noise voice, or the Noise page for Density); its shake: another noise character |
| FX | the Dub page's: the echo's send and feedback (smaller steps), the reverb, the plate's size, the cloud; its shake: a new echo time |

Saving (GLO held) keeps what you like; GLO held on for 3 s puts the piece back to its recipe. Nothing nudges by itself
(1.4.0: Evolve's own nudges went with it; the sound moves with Drift, on the Form page).

**The cards.** Every long press says what it did on a card in the middle of the screen, for about a
second: a nudge (amber) or a shake (red), the layer and what changed; EDIT held, NEXT
CHORD (gone the moment the chord changes); EDIT held on, NEW CHORDS (red); GLO held, SAVED (teal);
GLO held on, RESET (red); SEL held, LOCK.

![A nudge: an amber card in the middle, CHORD NUDGE, Env amount −8; behind it the Chord filter page, ENV lit at −33](img/screen-nudge.png "A nudge")
![Lock: a card in the middle, LOCK, the groove kept; LOCK in red at the header's right end](img/screen-lock.png "Lock")

---

## 4. The screen

![The main screen on the Form page: Ufer, and beside it in the header FULL and the phrase's eight bar cells, bars 4 and 8 taller; FORM 1/3 on the rule above the knobs; the spectrum with the chord's name Dm above it, the seven lanes below, each with its level meter at the left; ENERGY 0, VARY 40, MOTION 30 (its ring in segments, a zone each), DRIFT 60](img/screen-main.png "The Form page (HOME)")
![A Groove phrase: GROOVE lit in the header, fewer stabs in the top lane; MOTION 57 (Sections)](img/screen-groove.png "A Groove")

- **The header, where we are** (1.4.0): the piece in a tag, always (its key is on the Key page,
  HOME again); beside it **the phrase**: the section playing (FULL in grey; BREAK, GROOVE and THIN lit
  up; in a song, INTRO and OUTRO) and the phrase's eight bars, a cell each, lit up to the bar playing,
  the one playing in teal and flashing white on each beat. Bars 4 and 8, the B bars of the phrase plan
  (see [The arrangement](#6-the-arrangement)), are taller and brighter, ahead and played; under Lock all
  eight are alike. On the phrase's last bar, cell 8 blinks when the next phrase brings a change: a new
  plan, another kick shape or another section. Resting, the cells are dim, with a play triangle after
  them. With a long piece name the cells get a little smaller; on Setup, where the load takes the room,
  the word may be left out.
  - **On the right, only what matters now:** HOLD and LOCK in red (dub hold, Lock) and SOLO in yellow
    while they are on; a small disk when there are unsaved changes; EXT while BLN-1 follows a MIDI clock; a red
    **!** for a second when the master clips (the output at full scale: the Arrangement page's meters
    show where; it is not Setup's grey "!n", the audio's dropouts, beside the CPU's load); the battery
    when it is low (under a fifth) or charging on USB (its bars filling in turn), and always on Setup,
    with its charge. (1.5.0) A long piece name takes the battery's place while it shows, except when the battery is
    low: then the battery stays and the name is cut short with "…".
  - **The tempo** isn't there any more: it lives on the Key page (KNOB 1).
  - **In a song,** a line along the header's bottom edge is the whole song, each part in its own hue: the
    intro teal, the main a light grey, the outro coral; each dim ahead and bright where already played, a
    white tip where the song is.
  - Messages ("ADDED F#", "NEXT CHORD ON THE BAR", "DUB HOLD ON", "KICK OFF") take the header for a
    moment; a knob turning or a level changing doesn't: its big ring names it.
- **Above the knobs, the rule:** at its left the page's name in teal and, in grey, its place among its
  button's pages (**CHORD VOICE 2/5**: the second of five); at its right the page's voice, kit,
  character or walk (SAWS, TIGHT, VINYL, WANDER; on an LFO page where it goes, TO RESO). Always there:
  a knob's help line shows under the big ring, in the middle.
- **The main area's corners** are free (1.4.0): the spectrum reaches them. The way to the next chord is on the Walk page.
- **The middle of the screen is the spectrum**, on every page that has no picture of its own (BLN-1: the ripples,
  the scope and the tape are gone, and ALGORITHM no longer changes the view: on those pages it is **Drive**). The chord's name sits at the top, a soft grey that flashes white with each kick, as strong as it
  hits (red in dub hold); a new chord comes in big and teal, bouncing big, small, big, small, and settles to white
  over about a second.
  - The **spectrum** splits the output into 18 bands, from the sub bass (43 Hz, left) to the hats
    (11 kHz, right). Each band is a column of segments: teal, then brass, amber and red at the
    top. The columns jump up with the sound and fall back slowly. A white cap stays at each
    column's peak for a moment before it drops. The columns span nearly the screen's width.
  - On a layer's own page (Chord, Pings, Bass, Drums) and its voice pages, the spectrum shows **that layer alone**,
    its sound dry. Below it, that layer's own lane, large (below), with the seven meters at its left, the layer's own
    bright and the others dimmed. The Noise pages follow it too, with the noise alone. Form, Dub, Echo and the other
    pages show the whole piece (the Arrangement page shows its meters).
  - A piece saved with another view (the ripples, the scope, the tape) comes back on the spectrum.
- The levels in full and the duck are on the Arrangement page (SEL), on its meters; the other pages
  show a short meter at each lane's left (since 1.4.0; the duck meter is the Arrangement page's).
- **The lanes** (Form, Dub, Echo, Setup, Key): the bar as it plays, sixteen steps, seven rows, top to
  bottom: **CHD** the stabs (teal), **PNG** the pings (blue: the sixteenths a loop's note falls on
  this bar, those played and those to come), **BAS** the bass (brass), **KCK** the kick (amber),
  **HAT** the hats (white: the shaker and the open hat), **R/C** the rim (pink) and the clap
  (yellow), side by side when both hit one step, and **NOI** the noise's hits this bar (grey, a
  ghost dimmer). A hit that only sometimes comes (the clap in Auto, a lane's Chance under 50%) is a
  ring, filled when it plays. The step playing is lit. A layer that's out (in a Break, muted on the
  Arrangement page, or at level 0) has an empty row at once. In the stabs' row, rings show where the
  echo's repeats land, fainter for each, as the echo's time and Feedback have them; each flashes white
  as the playhead reaches it.
- **The meters:** at each row's left, a short level meter in the row's colour, over a dim track:
  the chord, the pings, the bass and the noise as the Arrangement page's meters measure them (−48 to
  0 dB), the kick, the hats and the rim and clap from their own hits, jumping up with each and
  falling back (the R/C meter yellow when the clap was the last). A glance at the mix. A muted part's
  meter is dark; soloed out, dimmed (the kick and the hats each their own: the rim and clap follow the
  hats). On a layer's pages and the Noise pages the same meters stand in the same place, without the
  notes, the page's own bright (the Drums pages: KCK, HAT and R/C) and the others dimmed; its large
  lane to their right.
- **Bottom:** a rule (on a layer's page, the voice's name at its left: the Noise page's character,
  the Chords page's walk, the Chord LFO page's Destination, TO CUTOFF), then the page's four values, one for each knob: a dial (or, for a
  switch, its positions as dots) and the value. The one you're turning lights up, and while it
  turns, the rule says what it does ("HOW LONG THE REPEATS GO ON"); a moment after, the rule is
  back. A grey knob does nothing here (on an FM page, the voice not FM, the Chord FM page's Colour
  still turning; or Ratio on a two-operator algorithm).
- **The cards:** a long press's card, in the middle (see [The cards](#3-controls)).
- **The big ring:** a knob turning, in the middle: its value large inside, its name over it in large
  capitals, in its layer's colour (teal elsewhere; the page's name steps aside for it), and under the
  ring, in one or two lines, what it does; a 0–100 knob fills from the start, a centred one from the top, a
  switch shows its choice by name; a knob with zones (Motion, Hits, the bass's Density) is in segments, the
  zone's name under the value (Motion's three names round the ring too) and its sentence under the ring. SELECT's filter
  shows there too (the amount, Shut or Open), and OCT− / OCT+'s level (see [Controls](#3-controls)),
  and ALGORITHM's choice (a voice, a kit, the noise's character, the chord's LFO's Destination). One ring at a time,
  the last one turned; it fades a second after; a new page clears it.
- **The Bass page's lane:** the bass alone, large, under the ring: this bar's notes as bars as long
  as they hold (an octave note higher), the groove's other notes (those Density leaves out, or a B
  bar's) as outlines; at its left, A and B, the phrase's two bars (B: bars 4 and 8), the one playing lit. Turning Groove or
  Density shows there at once, under the big ring.
- **The Chord page's lane:** the chord's stabs alone, large: each a bar as tall as it was struck (those
  still to come this bar at a middle height), its tail fading for as long as it rings, the echo's
  repeats as rings where they land, as faint as they are; a thrown stab the tallest, in a white frame,
  its repeats brighter.
  Turning Density shows there at once.
- **The Pings page's lane:** the four loops, a row each (13, 17, 23 and 29 eighths, each across the lane,
  so you see them drift against each other), each note a dot at its pitch, the step each loop is on lit,
  brighter as it sounds. Turning Density shows there at once.
- **The Drums page's lane:** what its knobs move: the kick, a row (orange: a ghost dimmer), and the
  hats, a row (white: the shaker filled, the open hat an outline), all the same height; A and B at the
  left. Turning Density or Hits shows there at once. (The whole kit is on the Pattern page.)
- **The Noise pages' lane:** its groove, two bars of sixteenths, a row each (1 above 2), each hit a block
  as strong as it is (a ghost lower), its ring a tail fading as long as it rings (Decay); 1 and 2 at the
  left, the bar playing lit. A new groove (Density, a phrase's start) shows when it's drawn; the dry
  clicks come at random and aren't shown. (The noise's LFO shows on the Noise LFO page.)
- **The LFO pages' picture,** across the screen (1.4.0, the user's): the present in the middle, a dot on
  what's heard (white while playing) with a dotted line down through it. At the left, what it did: what
  you heard bold in the layer's colour, older fainter, the wave's part alone a thin white line and the
  wander's part a thin pink one; at the right, where the wave is going, thin and dim (the wander can't be known
  ahead). 4, 8 or 16 bars each side, as the Rate needs; under it the bars ticked, taller where the wave's
  cycle starts (on the wander alone, where a phrase starts). The faint line in the middle is the knob's own
  value (the chord's: its Target's knob, Cutoff, Reso or Colour; the noise's filter half open); the
  dotted lines above and below are the reach of the wave and the wander together, at one scale (the most
  it can reach: Drift and the LFO page's Drift grow and shrink it), with that reach at the left edge in its
  Target's units ("890 Hz", "290 Hz"; Reso's "+15", "−15"). No title over it: the knobs say the Rate, the
  Wave and the Target. See [The LFO pages](#the-lfo-pages).

![The Dub page with FEEDBACK lit as it turns, set to 6.7 s, the big ring in the middle saying HOW LONG THE REPEATS GO ON; ECHO 55, ECHO TIME 1/8., REVERB 35](img/screen-turning.png "Turning Feedback on the Dub page")
![The spectrum: eighteen columns of orange and pale segments, a white cap over each; Dm at the top](img/screen-spectrum.png "The spectrum")

![Dub hold: red rings, the chord's name red, and HOLD in red at the header's right end](img/screen-hold.png "Dub hold")
![The Arrangement page with a mute and a solo: PNG dark (muted), the bass soloed (SOLO at the header's right end), the other rows dimmed, the noise's too](img/screen-arrangement-solo.png "The Arrangement page: a mute, a solo")

---

## 5. The layers

BLN-1 plays four layers from one scale and one chord, on a grid of sixteenths.

- **Chord:** the stab. Four voices struck together, each two saws a few cents apart, or an FM
  electric piano (**Keys**), through a resonant low-pass that opens with each stab and closes
  again, then a soft clip. The stabs fall on a Euclidean pattern over the bar, off the beat. One
  voicing (an open minor 7th, root, fifth, seventh and tenth; or a ninth without its fifth) is
  shifted whole to each new root, the way a chord memory does, its root kept between C3 and B3. Much of
  the stab goes to the echo (its Wet, the piece's, sets the dry against it). Every so often (**Change**, on the Chord page) the chord moves to another degree of the
  scale: in a seven-note scale, most often the fourth, then the seventh, the fifth and the sixth; away from home, back
  home about two times in three. It never moves to a half-diminished chord.
- **Pings:** short FM blips played by four loops 13, 17, 23 and 29 eighths long. (BLN-1) Each loop holds a
  few hits on the chord's root, sometimes its fifth, all four in one register, each its own shade of tone, so
  the loops slide against each other as a rhythm, not a tune (dry in the middle; their echoes spread).
  They go mostly into the echo.
- **Bass:** a sub on the chord's root, sometimes its fifth, in the sub's band (E1 to Eb2 at home),
  on one of six grooves: Drone (one long note a bar), Offbeat (the four off-beat eighths), Dotted,
  Sync, Roller and Quadrant, all its notes or fewer (**Density**), in the phrase plan (see [The arrangement](#6-the-arrangement)); or, for reggae dub, Steppers (a note
  on every beat) and three riffs that play the key's notes, Nile, Zion and Satta. It slides briefly from note to note. It stays dry, out of the echo.
- **Drums:** a kick (a sine falling fast onto the key's root, F1 to B1, 44 to 62 Hz; below F its fifth; with a click), a
  shaker on the sixteenths, an open hat off the beat, and a **rim** (two short tones and a click,
  mostly sent into the echo, so it echoes away: the dub snare), on two and four once Hits is 70 or
  more (its Rim zone); and a **clap** (three quick bursts of noise and a tail, into the plate), rarely: on two or
  four now and then, about one chance in twenty (a little more with the drums' Vary), in Full and Groove phrases.
  The kick plays a **shape** a phrase at a time: none, the downbeat alone, three alone (the reggae one drop:
  Drop), one and three, four with two and four ghosted (10 dB down), or four on the floor. **Kick** (the Drums page's switch) is where the
  shapes centre; on Four it's four on the floor in every Full or Groove phrase. The kick ducks everything else (**Duck**,
  the Arrangement page's KNOB 4), and stays out of the echo; the hats send a little to it. On a beat with no kick the music still
  breathes, ducked a little less (less again while the kick is out, as in a Break): the **ghost
  duck**, so the pumping goes on whatever the kick does. The drums play in the phrase plan too.

Then the space: the tape echo (up to 5.6 seconds, synced to the tempo), a granular **cloud** and
Dattorro's plate reverb. The cloud records what goes to the reverb (the last 0.74
seconds, at a quarter of the sample rate) and plays it back in grains: up to six at a time, each
80 to 250 ms from anywhere in what it holds, at a random place in the stereo field, now and then
an octave down (rarely up). The grains go into the plate, so they bloom into its tail, and the
plate's tail goes back into the cloud: with **Cloud** (the Echo page) up the reverb turns into a moving wash, longer
with a bigger plate. The grains come thicker as the filter opens, and in a Break there is more of
the cloud. Dub hold freezes the cloud as it does the echo.

**The echo dissolves.** What goes into the tape is band-limited first (**Tone**, on the Echo page),
and the first repeat comes back clean, a copy of the stab on its time. Each repeat after it goes
through a chain of allpass filters on its way round (**Blur**): every repeat comes back softer and
darker than the one before, until it melts into a wash. Each new stab pushes the returns down
(by up to 6 dB, back over about 150 ms), so the repeats are heard in the gaps between the stabs,
not over them; a thrown stab's repeats ride over. In the feedback, a band-pass also makes each repeat thinner and
darker, and moves with the arrangement. **Feedback** (the Dub page) is how long the repeats go
on, in seconds: the loop's gain follows the echo's time, so a long echo dies away as soon as a
short one. A throw, and the Arrangement page's Echo key push it further; a soft clip lets the
feedback pass 100% then, so the echo swells on itself without running away. The echo plays from
one head, the dry sound in the middle and **the echoes dissolving progressively to the sides** (1.6.0, the user's:
the classics put the dry in the middle and the echo in the margins): the first repeat near the middle, the second a
little wider, the third and later ones out at the sides (**Width**, the Arrangement page's, how far: at 50 the side a
third of the second repeat, two thirds of the third, then about 0.7; at 100 the second repeat already wide, at 0 all in
the middle). How: the loop is mono, so the side is the tape read a loop and more earlier (what the repeats now
sounding were a pass or more before), a few milliseconds later still, brought to their level, added to the left and
taken from the right; in mono the side cancels and the repeats are whole (no comb, as the old 8 ms right head made:
the mono echo is 1.3 to 3.5 dB fuller than before), the rhythm unchanged. A second head, at three quarters of the loop,
joins in only while a thrown stab rings, to the right. With **Drift** up (the Form page's),
the heads wander across the field, and every so often the second head slides to another part of
the loop (two thirds, a half, three eighths, a quarter), bending its repeats in pitch on the way.
The dry stabs and pings sit in the middle (1.6.0; before, their four voices and loops were spread across the field
and a slow crossed chorus widened them with Width): the chord's voices together, one sound, its Tonewheel keeping
its own rotor's swirl. Under about 80 Hz the mix stays mono.

Under it all, **the noise** (the Noise page): a crackle groove that rings on the chord, and a quiet
hiss (see [SAVE: Noise](#save-noise)). It plays only while the music plays, fading in and out over
about half a second.

**Dub throws:** now and then a stab is thrown hard into the echo, which pushes the feedback up
for a moment: the repeats come back louder, and the stab's dry is 6 dB down, so it's the echo you
hear. **Throws** (the Chord page) sets how often: at 50, about one stab in eight; at 100, about one
in three; at 0, none but the last stab of a fill, which is always thrown. There are more in a
Break. How many get through is the piece's own looseness (its recipe's, on no knob): the tighter
pieces throw fewer. And they follow the chord's Vary (the Form page's plus the Chord page's trim,
1.4.0): at the piece's own as its recipe has them, more as it rises, fewer as it falls, none at 0 or
Hold (Vary 0 is no variation at all).

**Vary** (the Form page) keeps the patterns moving: every two bars the stab pattern may turn a step
or gain or lose a stab; stabs drop out of a bar, and now and then a whole bar has none, the echo
carrying it (about one bar in five at Vary 82, never in a Break); at a phrase's start the shaker's
steps may trade places or gain or lose one, and the drums' and the bass's plan is drawn again more
often (the bass gets an octave note more often); a ping changes note or moves at the end of a pass,
a ping loop sits a pass out, and when the chord moves it may change voicing. It also widens how far
the kick's shape wanders from Density. As Vary goes to 0 all of this stops: at 0 every stab plays
every bar, the kick keeps its shape and the phrase plan stays as it is. Each layer's own Vary
(its part page) is a trim on it: more or less of it for that layer, or Hold.

**The piece's looseness** (1.4.0: each piece's own, its recipe's; Evolve set it before) is how the
playing sits: each stab its own cutoff, a little darker or brighter; in Auto more of the hats rest
and lean later; the bass's late notes; and the throws above. Each preset has its own. (The throws also follow Vary: above.)

---

## 6. The arrangement

BLN-1 plays in phrases of eight bars. Each phrase is one of four sections:

| Section | What plays |
|---|---|
| **Full** | Everything. The filter sweeps somewhere between a little dark and open. |
| **Break** | The kick, the bass, the shaker and the open hat out; the music still breathes on the beat, lightly. The filter goes dark, then from the third bar opens up over two bars or so. Throws are more likely. The noise's hits fewer, ringing longer. |
| **Groove** | Every other stab of the pattern; the filter in the middle. |
| **Thin** | No bass, no shaker; the kick's shape a step sparser. The filter a little darker. The noise's hits fewer, ringing longer. |

In the last bar of each phrase, the next one is chosen. **Motion** has three zones, each adding a new
kind of event (its ring in segments; turning it, the big ring names the zone and says what it adds):

- **Breathes (0–39): the loop holds.** Full only, phrase after phrase; the music moves by its filter,
  its echo and its texture, as the classic records do (how much: the Form page's Drift, not Motion).
  At 0 nothing ever leaves. Above it, the dub mixer's moves (a part ridden out and back, an echo
  swelled: see [the dub mixer](#3-controls)), about one a minute at 40, and (unless Kick is on Four) the kick out for a bar or
  two inside a phrase (two bars four times in ten), about once in two minutes at 40: never on the
  phrase's line (from its second bar to its seventh), only in Full or a Groove, not in a piece's first
  two phrases or a song's intro or outro, not under Lock or dub hold; the bass plays on through it.
  Both grow straight from none at 0.
- **Sections (40–69): variations.** Groove and Thin phrases join, on the phrase lines: rarely at 40
  (one in twenty of the phrases that may leave Full), more often as Motion rises (half of them at 70);
  the kick half-time at most, never gone (on Four it stays four on the floor). The moves and the drop-outs go on, a little more often.
- **Breaks (70–100): Breaks too.** A Break now and then (the kick and the bass out for a phrase): none
  at 70, growing to six departures in ten at 100. From 70 a Full phrase may also draw the kick's shape
  None.

![Motion turned to 55: the big ring in segments, SECTIONS under the value, BREATHES, SECTIONS and BREAKS round it, "Thin and Groove phrases join, rarely to often" under it](img/screen-motion.png "Motion's zones")

Between two departures there are always at least four phrases (32 bars) of Full. From any other
section it goes back to Full three times in four. The Arrangement page's Drop breaks it by hand at
any Motion; Energy (the Form page) only leans it (far down a Groove becomes a Thin, far up a Break
becomes a Groove).

**Fills:** the last bar before the kick comes back from a Break is always a fill; from Motion 40 a
phrase ends with one when the section changes, and now and then otherwise (more often with Motion
up); under 40, never. In a fill
the kick (if it's playing, and not on Four) drops out for the second half of the bar, the open hat plays (if Hits
gives it any steps), and the last stab is thrown into the echo.

**The sweep:** the arrangement moves a slow filter sweep, from dark to open, and the Form page's
Drift sets how far it goes (at 0 it stays put, but a Break still goes dark, a Thin and a Groove a
little). In Full it goes to a new place every 6 to 20 bars, off the phrase's line, gliding there over 3
to 7.5 bars (a piece you changed in a project saved before 1.4.0, format 35, keeps the old pace, every 4 to 14
bars over 2 to 5: see [Saving](#10-saving)). A Break goes dark, then opens from its third bar. It opens
the stabs' filter (up to an octave and a half either way) and its resonance, moves the echo's band-pass, thins the pings in the dark, moves the noise's
tone and takes a little off the reverb when it's open.

**The kick, a few phrases at a time:** the kick takes a shape (none, the downbeat, three alone (Drop, only when
Kick is on it), one and three, four with two and four ghosted, four on the floor) and keeps it for two to six phrases (fewer as
Vary rises; at 0 it keeps it), drawn round the Drums page's Kick: the nearer a shape is to it, the likelier. On
Four it's four on the floor in every bar, steady: Full, Groove and Thin alike, through fills and B bars, never dropped
by Motion, from the first bar of a song's intro to the last bar of its outro, through a set's hand-overs, and
whatever Energy does; it leaves only in a Break (Motion 70 and up), a scene that takes it out (the Drops) and when you mute or cut it.
The variation is the hats', the rim's and the clap's.
Turning Kick takes effect from the next bar. Under Motion 70 its shape is never None in Full (Breathes' drop-outs aside, a bar or
two). A piece starts on four on the floor for its first two phrases, then comes down to Kick over the next six, and after a Break the kick comes back whole. Vary lets the shape
wander further; Energy (the Form page) moves it. With the Pattern page's Play on your own bars, your kick lane plays instead. The
shape is chosen in the phrase's last bar (dot 8 blinks if it changes), and Lock keeps it.

**The phrase plan** (the drums and the bass): a phrase plays **A A A B A A A B**. A is the main
bar, the same every time; B, on bars 4 and 8, is a variant, drawn once a phrase, either
**sparse** (the kick on the downbeat alone, the shaker on the eighths, no open hat, the bass on
every other of its notes) or **busy** (a ghost kick just before the next bar, the hats all in with
a pickup, the bass's whole groove and a pickup into the next bar, from the bass's Density 30, its Pickups zone;
under it the bass's B bars are all sparse). With Kick on Four the kick stays
four on the floor in a B bar too. Which of the hats' and the bass's notes rest (Hits, Density and
the piece's looseness), the hats' feel (each step's accent and how late it comes) and, now and then,
one bass note an octave up are drawn once a phrase too, the same every bar. At a phrase's start
the plan is kept (a motif that comes back) or drawn again: more often as Vary rises (at 88,
about half the time; at 100, four times in five), never at Vary 0. Lock keeps it. The screen
marks the B bars (dots 4 and 8, brighter) and blinks dot 8 when the next phrase brings a new plan.

### Songs: an intro, the main, an outro

![A song's intro on the Form page: INTRO in the header, and along its bottom edge the song's line, the intro orange, its tip near the start](img/screen-song-intro.png "A song's intro")

Each piece has its own **Mode** (GLO, the Set page's KNOB 1: it sets the piece you're on, the lit row).
**Endless**, the Mode a piece starts in, plays for ever, starting full, until you call its outro (HOME held + PLAY).
On **Song** a piece becomes a song: PLAY starts its **intro**, the
parts coming in one by one; then the **main**, the piece as Endless plays it; then the **outro**, the
parts leaving; then silence, the last echoes ringing out, and PLAY goes off by itself. **Set** plays
the same, then goes on to the next piece, up to the last (the eighth, or a loaded set's last piece: see
[Sets](#sets)); after it, BLN-1 rests.

So a set can mix the three: songs on Set run into each other, one on Endless holds the floor until you call its outro,
then goes on to the next, and one on Song ends the music there. An Endless piece the set comes to by Segue or Mix has
its intro first, so the hand-over is a mix, then stays. To prepare a set: stop, press GLO (the Set
page), choose each piece with PRESETS and turn its Mode.

How one piece hands over to the next is the set's **Transition** (on the same page, KNOB 2):

- **LP** (as an album): each song ends, PLAY goes off, the tails ring out, and the next piece starts
  from its intro about six seconds on.
- **Segue:** no stop, no wait. The next piece starts on the bar after the outro, the old one's tails
  under it. The last bars change for it: the chord's dry leaves over the outro's last five bars to
  its last, while its stabs go on into the echo (pushed, every one thrown); two bars before the end
  the chord is struck on the downbeat and the echo is held on it, as REC's dub hold does; the outro's
  last bar is the echo's alone (the next piece is set under it, unheard); the next piece starts on
  the downbeat under the held echo and the plate, and the hold lets go after its second bar. Its intro
  plays as from its second phrase, as a Mix's (below): its kick, its bass and its noise as that phrase
  has them, from the downbeat; its chord, pings and hats no sooner than the hold lets go, so the old
  harmony is the echo's alone for those two bars.
  The kick plays on (one and three) to two bars before the end and leaves over that bar.
  The tempo is the next piece's from the outro's last bar (BLN-1: unless that is slower: the tempo then stays as it
  is, see [Changing piece while playing](#changing-piece-while-playing-bln-1)), as the next piece is set under it; the
  echo's time glides to it, as a tape slowing or speeding up (about 5% at most: under a semitone).
- **Mix**, and (BLN-1) **Mix 4** and **Mix 16**: a DJ's hand-over. Mix 4 and Mix 16 are Mix with the
  tempo's glide over 4 or 16 bars (Mix 16's chord leaving over 8). To hand over now, start the outro by hand
  (HOME held + PLAY): the Mix comes at its end. Over the eight bars before the outro's last the tempo glides up to the next
  piece's (a slower next piece: no glide, the tempo kept), and the echo's time with it, so the echo keeps time; the last bar is at the new tempo. The kick plays on to the end, as a DJ's outgoing record: the
  piece's own beat to the outro's half, then one and three, out over the bar two before the end. The chord's dry leaves over bars 7 to
  3 before the end, the echo keeping its harmony (pushed, every stab thrown); the echo is held on the
  stab two bars before the end, as Segue. On the next downbeat the next piece's pulse: its kick at full
  level from the first beat, one and three, then four on the floor,
  and its noise, faded in; its bass a bar later at the soonest; its chord, pings
  and hats two bars later at the soonest, once the held echo has let go (after one bar) and faded:
  the old harmony is in the echo alone, gone before the new chord comes. Its intro plays as from its
  second phrase: the parts the first phrase would bring come in on those steps, the rest a phrase
  sooner; its length, and where its main starts, are as Intro has them. Over the hand-over the echo
  is never louder than the music was.

In all three the old piece's notes end cleanly (MIDI out gets an All Notes Off at the change). The
tape view's TIME starts again with each piece, as its song line does. PLAY stops a set by hand,
also while a Segue or a Mix hands over. The Mode is each piece's own; the Transition is the player's, as Tune: the
same for every piece. Both are saved.

How long each part is, and how the intro goes, is the piece's own, on the Song page (HOME again):
the **Intro**, the **Main** and the **Outro** in bars, a phrase (8 bars) a click, and its **Kind**:

- **Ambient** first: the noise and the chord's wash from the first
  bar, then the kick, sparse, a few bars on, the bass just after it, then the pings, and the hats last.
- **Pulse** first (every Berlin preset): the kick, sparse, and the bass from the
  first bar, then the chord, the pings, the noise, and the hats last.

With Kick on Four (every BLN-1 preset) the hats don't wait for the end: they come in a quarter of the
way into the intro (about bar 8 of 32; in a Mix, two bars after the hand-over), so the groove is kick and
hats from the first phrases on.

**In the intro** each part comes in at its place in that order, spread over the intro and not on the
phrase lines (a bar or so either way), each fading in over two to four bars (the first ones, on the
downbeat, over one or two: the song is heard from its first bar). With Kick on Four (every BLN-1 preset)
the kick is four on the floor from its first bar, as a DJ's record starts; on the other shapes it plays the
downbeat alone, then one and three, then four on the floor by the intro's end. The hats come in last
with a few of their hits, more each bar, to the piece's own. The chord's filter starts about an
octave darker and opens to its Cutoff, and the echo is a little wetter at first, so the wash leads.
There are no Breaks, Grooves or Thins in the intro: the arrangement starts with the main, the kick on
four for its first phrases as a piece's opening always is.

**In the outro**, the mirror: the hats leave first (with Kick on Four, only over the outro's last fifth,
so a set's hand-over has the hats gone for a bar or two, not a minute), then the pings and the bass; the kick, on Four, stays
four on the floor to the last bar (on the other shapes it thins, one and three, then the downbeat alone, and
stops); the chord and the noise stay longest. The pulse holds
through most of it, as a record's outro thins (the bass to about four fifths of the way, the kick a
little longer), so it is not much quieter than the main until its last quarter; for the last
bars every stab is thrown into the echo and the noise goes into it too, fading, so the song ends on
the echo's tails and the hiss, then silence. No sections in the outro either. (In a Set's Segue or
Mix the kick stays to the last bars: above; on Four, through the last bar too, so the next piece's kick follows
on the very next downbeat, at full level, with no gap: the next piece is set just after the last beat.) **The song ends on the key's own chord** (since 1.6.0): the
outro's chord changes go home, to the I (the walk's first degree, Fm7 in F minor), and stay there, so
the last chord, and the echo's tails, are the key's. It lands by the outro's half at the latest: if
Change is longer than that, the chord goes home on the outro's first bar. Loop's slots too (they are
left as written, only the outro plays the I); Change on Hold keeps its one chord; EDIT held still
moves on by hand.

**Outro now:** hold HOME and press PLAY: the outro starts from the next phrase, in any mode. In Endless
too: it plays the Song page's Outro, then goes on to the next piece as the Transition says (on Song, or on the set's
last piece, it rests). Again, in the outro
or while it waits: back to the main (in a song, for four phrases at least, then the outro as planned;
in Endless, on as ever). A card says which. In a Set's Segue or Mix, called in the intro, the outro is
as long as the intro had been (a phrase at least), and the chord, even if it never came in, is thrown
into the held echo at the end.

The knobs work as ever during a song: what you turn is kept, and the song's moves are around it (each
part's fader, the filter's and the echo's offsets), never on its values. Turning Main as it plays moves
the outro (if it's already past it, to the next phrase); turning the Mode to Endless lets the song
go, the parts back in, playing on. A song's lengths with the defaults (32, 160 and 32 bars) make
about 7 minutes at 122 BPM, the intro and the outro about 29% of it (the records' run from 3% to 37%).

---

## 7. The pieces

PRESETS chooses one of eight pieces. Each is a recipe for the whole machine: the layers, the
sounds, tempo, key and mode, the groove, the space, how busy it is and how far it moves. Each
remembers how you left it. Hold GLO for 3 s to put the piece you're on back to its recipe.
Tune, MIDI, Pages, Lights, Values, a set's Transition and the dub sirens' knobs are the same for all.

### Changing piece while playing (BLN-1)

There are two ways: PRESETS alone **mixes** the next piece in, and PRESETS with GLO **jumps** to it.

**On the screen**, on every page, the header shows where you are going: the piece playing, an arrow, and the next piece in
orange, with how long it takes. *IN 5* is five bars until the mix starts, *MIX 3/8* its third bar of eight, *2 S* two
seconds until a jump. When the new piece has arrived, its name stands alone again. When a set goes on by
itself (Segue or Mix), the last eight bars of the outro show it the same way.

![The header on the Form page while a mix is waiting: Glas in a white tag, an arrow, Tresor in an orange tag, IN 6](img/screen-next-song.png "From Glas to Tresor in six bars")

**The jump, for playing with a mixer:** on the Set page (GLO), or with GLO held on any page, turn PRESETS to the piece. It
comes in 3 seconds after your last click, at once and whole, so you can do the fade on your mixer. Each click starts the 3
seconds again; turn back to the piece that's playing to call it off. On the Set page an arrow and an orange name mark the
row you picked.

**The mix:** turn PRESETS alone. While the music plays the piece doesn't jump: it is **cued**, and if it's faster the tempo starts gliding up to its tempo straight away. The new piece comes
in on the next phrase's first beat (at least two bars away), and the two are mixed over eight bars, a
part at a time, as a DJ mixes one record into the next:

- **Before the change:** over the last four bars, the old chord and pings sink behind a closing filter.
- **Bar 1:** the new kick, hats and noise take over (the noise fades in). The old bass, chord and pings
  play on over them.
- **Bars 3 and 4:** the old pings fade out, and the old chord's last stabs are pushed into the echo.
  Halfway through bar 4 the echo is held, as REC's dub hold does.
- **Bar 5:** the basses swap on the downbeat, the new key with them. The old harmony rings on in the
  held echo alone.
- **Bar 7:** the echo lets go. The new chord comes in, its filter opening, and the new pings a bar later.
  By bar 9 the new piece is playing as it was left.

Turn PRESETS again before the change to cue another piece. Turn back to the piece that's playing to
call it off. A turn during the mix cues the piece after, which comes in on the next phrase once the mix
is done. **Hold HOME while turning PRESETS** to change at once, as before. At rest, PRESETS changes the
piece at once.

**A new song on Song or Set starts from its beginning**, not from as far in as the old one was. Its intro
starts on the change's first beat: the new kick alone, at full weight (Shape's filter waits for a song started with PLAY), the old bass, chord and pings over it for four bars as above,
then the new bass, and the rest as the intro brings them in ([Songs](#songs-an-intro-the-main-an-outro)). The old
song's hats and noise fade over its first two bars. With HOME held, or picked with GLO, the new sound is there at once and its intro
starts on the next bar. A song whose Intro is None starts at the first bar of its main. In a set, the set goes on
from the piece you turned to. A new piece on Endless comes in full. It's the new piece's Mode that counts, not the old one's.

**The tempo never drops** while the music plays (it's a set to dance to). If the new piece is slower, it
plays on at the tempo playing now: the PRESETS mix, HOME held + PRESETS, and a Set's Segue or Mix alike.
Its own tempo isn't changed (the Key page still shows it). Turn the Key page's Tempo or OCT− / OCT+ on
the Arrangement page to take the tempo from there. When the music stops, the piece is back at its own
tempo. Spinning PRESETS with HOME held past a faster piece doesn't carry that piece's tempo on.

### The Berlin presets (BLN-1)

BLN-1 has twelve recipes, each a Berlin techno style. A new FM-1 has the first eight in its
slots. The other four come as the ready-made set **Berlin 2**: send it from the Sets page and Load it (GLO,
KNOB 4) to put them into your first four pieces. **Berlin 1** puts the first eight back.

| Preset | Style | Tempo, key |
|---|---|---|
| **Ufer** | Dub techno: one minor stab drowning in tape echo, a soft round kick | 126, D minor |
| **Klettern** | The endless climb: one figure repeated, long builds, the kick back harder | 128, A minor |
| **Floss** | Submerged dub: chords smeared into a wash, tape hiss up front | 124, E Phrygian |
| **Glas** | Clicks and glass: crisp pings in short echoes over a thin chord, tight hats | 128, C Dorian |
| **Tresor** | Loop techno: a relentless bell riff, fast tight drums, no breakdowns | 136, A minor |
| **Raster** | Minimal: kick, closed hats, one short stab, small changes every few bars | 130, G Dorian |
| **Stahl** | Functional: punchy short kick, busy hats and rim, a hard bass, little reverb | 132, C Phrygian |
| **Hart** | Modern hard techno: fast, a punchy kick, open hats, a growling bass | 142, A Phrygian |
| **Frost** (Berlin 2) | Rolling: a deep kick with rumble, a cold chord, big plate space | 130, F minor |
| **Dunkel** (Berlin 2) | Deep dark: melancholic pad stabs, dark echo, for the late hours | 128, D minor |
| **Spaeti** (Berlin 2) | Dark and bouncy: a high ping riff, resonant stabs, a growling bass | 130, F# Phrygian |
| **Rost** (Berlin 2) | Industrial: a hard long kick, Machine noise, resonant noise stabs thrown into the echo | 134, C Phrygian |

The screen shows Späti as **Spaeti** (its font has no umlauts).

Each preset holds one chord, a plain minor triad on its key (Dunkel: that and the major chord on its sixth), on
the Chords page in Loop, so the stabs repeat rather than walk. They're written chords: changing the key on the Key
page leaves them where they are (write another on the Chords page, or turn Loop off for the walk).

To hear each preset's parts one at a time (chord, pings, bass, kick, hats, noise), and every voice each layer
can take, open the **Sounds** page on the [BLN-1 site](https://ugobriasco.github.io/bln-1/sounds/).

---

## 8. The pages

One page a part, each on its own button, with four values on KNOB 1–4. The buttons sit on the panel
as Dub (FX), Chord (ENV), Bass (LFO), Set (GLO), then Form (HOME), Noise (SAVE), Pings (ARP),
Drums (SEQ). This chapter takes them by layer.

Each layer has the same pages, its button pressed in turn (DUB-1 1.4.0): first **its part**, what it
plays and how that changes (its Density, how many stabs, pings, bass notes, kicks or noise hits, and
its **Vary**, how often its part changes); then **its voice**, how it sounds; then, for the chord,
the pings and the bass, its **FM page**; then the chord's and the noise's LFO, and their glide. A knob the layer
doesn't have is left empty, so the same thing sits in the same place on every layer.

| Layer | Its part | Its voice | Then |
|---|---|---|---|
| Chord (ENV) | Density, Throws, Change, Vary | Chord voice: Attack, Decay, Colour, — | Chord filter (Cutoff, Reso, Env, Env decay), Chord FM, Chord LFO, Chord glide |
| Pings (ARP) | Density, Vary, Octave, Tone | Pings voice: Octave, Tone, Length, Bend | Pings FM |
| Bass (LFO) | Groove, Vary, Density, Fifth | Bass voice: Octave, Shape, Gate, Glide | Bass FM (its Bite) |
| Drums (SEQ) | Kick, Hits, Vary, — | Kick: Tune, Length, Punch, Rumble | Hats: Level, Tone, Length; Pattern |
| Noise (SAVE) | Density, Vary, Air, Tone | Noise voice: Air, Tone, Decay, Width | Noise LFO, Noise glide |

**Vary**, on every layer's part page, is a trim on the Form page's Vary (1.4.0): that layer's amount
is Form's Vary plus its trim. The ring starts at the top: 0 follows Form's Vary (each preset's trims
are its own); to the
right, that layer more restless than the rest, up to +50; to the left, stiller; at the far left,
**Hold**, the ring's start marked and the word inside it: that layer never turns, whatever Form's Vary
says. A trim counts in the knob's steps, added to Form's Vary on its scale (see [HOME: Form](#home-form)).
(Each layer's Vary before 1.4.0 was a factor on Evolve, 50 as Evolve alone: an older project's are
kept as the trims that sound the same.) What changes is each layer's own: the chord's stab pattern, the pings' loops (a note moved,
a pass sat out), the bass's plan (its phrase's figure, the octave note), the drums' (how long the
kick holds its shape and how far it wanders, the shaker's steps trading places, the clap), the
noise's groove (drawn anew, or kept).

The layers' **levels** aren't on their pages: OCT− / OCT+ set them on each layer's pages (the
noise's on the Noise pages), 5 a press, and both together mute it (see
[Controls](#3-controls)); the Arrangement page's meters show them all, and each part's level, its sends and its
Filter are its **channel strip** there (its white key held: the kick and the hats each their own).

### The voices

On a layer's page, ALGORITHM steps through that layer's voices (after the last, the first again).
The voice's name shows at the left of the knob strip, and a message says it ("VOICE Organ").
Each piece keeps its own. On the drums' Pattern page it changes the edited lane's sound alone (a kit's:
the shaker Dusty under a Deep kick); on the other Drums pages, the whole kit, every lane with it.

| Page | Voices |
|---|---|
| Chord (ENV) | **Saws** (two detuned saws a voice), **Keys** (an FM electric piano), **Organ** (four drawbars, longer), **Pad** (the saws swelling in, long), **Bell** (FM at 3.5, the clang dying first), **Tonewheel** (a second organ: drawbars, a quick percussion and a key click at each strike, a rotary speaker turning left and right), **Noise** (noise through the resonant filter, a little saw under it) |
| Pings (ARP) | **Drop** (the pitch falling from an octave up) and BLN-1's four: **Metal** (a dark clang, short), **Thud** (a short round knock, a muted pluck), **Bounce** (a hollow blip, its pitch dipping), **Hollow** (a dark, soft tone). The Berlin presets play their pings an octave down, with a low Tone and little echo. DUB-1's Blip, Marimba, Glass and Wood are gone: a set or save that used one plays a stand-in (Blip as Hollow, Marimba and Wood as Thud, Glass as Metal) |
| Bass (LFO) | **Sub** (a sine and a little of its octave), **Punch** (FM, four operators stacked: a thump in the first 90 ms), **Rubber** (FM, two pairs, one an octave under, op 4 feeding back), **Pluck** (FM at 3, gone in 50 ms), **Growl** (FM at 1: a bite at each note) |
| Drums (SEQ), the kit | **Tight** (its rim a short, high, dry wood crack; its clap tight and dry), **Deep** (long, 808-ish; a lower, woodier rim, a darker, longer clap), **Punch** (short and hard; a snapping rim on a loud click, a driven, punchy clap), **Soft** (a muffled thump, no click; a round, quiet rim, a soft, airy clap), **Dusty** (darker, noisier hats; a gritty, noisy rim, a crack like a shaker's, and a crunchy, lo-fi clap) |

The voices are matched in level, so changing one keeps the mix.

### The FM pages

Keys and Bell (chord), every ping voice, and Punch, Rubber, Pluck and Growl (bass) are **FM
voices**: sine operators modulating each other, as in the FM-1's own firmware and the 4-operator FM
synths. The layer's button pressed a third time (after its voice page) opens its **FM page**. On
a voice that isn't FM (Saws, Organ, Pad, Tonewheel, Noise; Sub) the page says so and names the FM
ones: turn ALGORITHM there to pick one. Until you do, Algo, Ratio and Feedback are grey and do
nothing when turned (what you set on an FM voice is kept for when you come back to one). The
fourth knob is the chord's **Colour** on the Chord FM page and the bass's **Bite** on the Bass FM
page: every voice's, so they turn whatever the voice ("IS NOT FM: ITS COLOUR ALONE", "ITS BITE
ALONE"). On the Pings FM page (every ping voice is FM) the second is the pings' **Ratio** (the
modulator's, from harmonic to clangy) and the fourth their **Upper** (operators 3 and 4's pitch, the
other pages' Ratio).

![The Chord FM page on Saws: SAWS IS NOT FM: ITS COLOUR ALONE, ALGORITHM, FOR ONE: KEYS, BELL; ALGO, RATIO and FEEDBACK grey, COLOUR 0](img/screen-chord-fm.png "The Chord FM page, a voice not FM")

- **Algo:** which operators modulate which. *Voice* (the voice's own), or one of the classic eight
  4-operator algorithms (1: a stack of four; 5: two pairs; 8: four sines side by side), or 2-op
  (one modulator into one carrier). The screen draws it: the carriers (heard) on the line, each
  modulator above the one it modulates, operator 4's feedback as a loop. Its ten positions show
  as dots.
- **Ratio** (the Pings FM page's **Upper**): operators 3 and 4's pitch against the note, from half
  to twice the voice's. On a two-operator algorithm (2-op, or a voice's own: Pluck, Growl, and every
  ping voice) there are no operators 3 and 4, so it's grey and rests. (The Pings FM page's
  own **Ratio** is its modulator's: the ping from harmonic to clangy, a step of the ratio at a
  time.)
- **Feedback:** operator 4 modulating itself, more than the voice's own (0) towards gritty, and
  noise.
- **Colour** (the chord's): as each voice has it: the saws' detune, the FM voices' brightness (the
  modulators' level), the organs' upper drawbars, the noise against its saw; −50 to +50 around the
  voice's own (0). The Chord LFO can move it (its Destination, below).
- **Bite** (the bass's): the drive, clean to growling, on every voice, and on the FM ones their bite
  (the modulators' level); −50 to +50 around the voice's own.

Algo and Ratio are relative to the voice (Voice, 0); Feedback starts from the voice as it is at 0.
Each stays when the voice changes, and is kept by the piece.

### The LFO pages

![The Chord LFO page: TO CUTOFF, DRIFT, WAVE, RATE 4 bars, TARGET Cutoff; the picture across the screen: the past at the left, now a dot in the middle, the wave ahead at the right, 1.0 kHz and 250 Hz at the left edge, the bars under it](img/screen-chord-lfo.png "The Chord LFO page")

Two layers move by themselves, slowly: the chord's filter (or, by its Target, its resonance or
its Colour) and a filter on the whole noise, its hits and its hiss (or, by its Target, its Tone
or its Air). Each moves two ways at once, a
**wave**, a sine locked to the bars, and a **wander**, slow and random; how much of each, the page's
**Wave**; how far the two together, the Form page's **Drift** (1.4.0, the variety plan: each its own
Depth and Drift before), each page's own **Drift** more or less of it (the same name as Form's, as the
layers' Vary: it is Form's Drift for this LFO). Each has an
**LFO page**: ENV a fifth time (Chord, Chord voice, Chord filter, Chord FM, **Chord LFO**, then the Chord glide), and SAVE
a third time (Noise, Noise voice, **Noise LFO**, then the Noise glide). The button blinks while you're
there. Its knobs: **Drift**, **Wave**, **Rate**, **Target** (KNOB 4, or ALGORITHM: where it goes); the
noise's character is on its other pages.

The picture runs across the screen, the present in the middle (a dot on what's heard, a dotted line
down through it):

- **At the left, what it did:** what you hear (the wave and the wander together) bold in the layer's
  colour, older fainter; the wave's part alone a thin white line, the wander's part a thin pink one.
  Turn Wave and the two lines trade places: at 0 only the wander (the bold line is the pink one), at 100
  only the wave.
- **At the right, where the wave is going**, a thin dim line (the wander can't be known ahead: it isn't
  drawn there).
- **The span:** 4 bars each way for a wave of 1 or 2 bars, 8 for 4, 16 for 8 or more and for the
  wander alone, so a cycle or two shows on each side.
- **Under it, the bars:** a tick each, taller where the wave's cycle starts (on the wander alone,
  where a phrase starts).
- **At one scale,** the most it can ever reach, so it grows and shrinks in height with Form's Drift
  and the page's (flat when still); its reach now dotted above and below.
- **At the left edge, its reach in its Target's units,** just inside the reach on a dark patch (outside
  it while the reach is small): the chord's cutoff in Hz (around the cutoff its knobs give, before each
  stab's own envelope opens it), Reso and Colour, the noise's Tone and Air as their knobs show them, the
  noise's Filter in Hz (20 kHz at the top: open).
- **No title:** the knobs under it say the Rate, the Wave and the Target, so the picture has the whole
  height.

The lane under it is the layer's, as on its page.

- **Drift:** more or less than Form's Drift for this LFO, centred: 0 (the middle, the notch) as Form's says,
  +50 twice as far, the far left **Still** (it doesn't move, whatever Form's Drift says). The chord's filter
  goes about an octave either way at Drift 50 (the wave and the wander together), 1.7 at
  100, 2.2 at most (Form's Drift 100, this one +50); on Reso or Colour as far along their knob (below). The
  noise's filter: open at the top of its reach, closing towards the bottom, up to three and a half
  octaves (from 20 kHz down to about 1.4 kHz) at Form's Drift 100 and this one +50 (on Tone or Air: below).
- **Wave** (1.4.0, the user's): the share between the wave and the wander, 0 to 100: **0** the wander
  alone, **50** half each, **100** the wave alone; continuous, the reach the same whatever it says.
  The wave is a sine, its top a quarter of the way into the cycle (the other shapes the test builds had,
  the triangle and the ramps, went: dub doesn't use them, and the balance matters more).
- **Rate:** how long the wave, a switch, one position a click: **1 bar** (one redonda (whole note)),
  **2, 4, 8, 16 or 32 bars**, locked to the bars. (At Wave 0 it has nothing to time.) The Noise LFO's goes
  faster too, left of 1 bar (1.6.0): **1/2** (a round a blanca (half note), two a bar) and **1/4** (a round a negra
  (quarter), four a bar), on the beat, for its Pan's ping-pong (or a quick wobble of its Filter, Tone or Air).
- **The wander** (Wave's other share). Like a hand riding the filter: every 8 to 32 bars it picks a new place somewhere
  within its reach (a real move, not a twitch), and glides there, smoothly, easing in and out, over
  most of the time until the next; then it rests there a little. Its moves don't wait for a barline,
  it never repeats a path, and the chord's and the noise's wander each on their own. It runs under
  the wave, so the wave rides on it. This is how the records move (the study behind it: they drift
  far more than they cycle).
  How much the whole piece breathes (the filter's long sweeps, the echo's wander) is the Form page's
  Drift's, not this page's.
- **Target** (KNOB 4, or ALGORITHM, round, a click a step): what the chord's wave and wander move: **Cutoff** (the filter, as ever), **Reso** (the filter's resonance) or **Colour** (the
  voice's colour, the Chord FM page's KNOB 4). On Reso and Colour they go as far along that knob as
  they would along the Cutoff's (an octave a 5.5th of its sweep: about ±18 of its 100 at Drift 50,
  ±40 at the most), never past the knob's own ends. The filter then stays where its Cutoff is. The
  big ring names it as ALGORITHM turns (DESTINATION over it), the rule over the knobs says TO CUTOFF, TO RESO,
  TO COLOUR, and the moving knob (see [ENV a third time: Chord filter](#env-a-third-time-chord-filter)) follows it to
  its page. Each piece keeps its own; every recipe's is Cutoff.
- **The noise's Target** (KNOB 4, or ALGORITHM, on the Noise LFO page): **Filter** (the low-pass on
  the whole noise, as ever), **Tone** (the Noise voice's Tone: its rings and its hiss darker and
  brighter) or **Air** (the hiss's level, rising and falling under the hits). On Tone and Air they go a
  quarter of the knob's sweep at Drift 100 (with this page's Drift +50: half of it either way), never past the
  knob's own ends; the filter then stays open. The big ring names it
  (DESTINATION), the rule says TO FILTER, TO TONE or TO AIR, and on the Noise voice page the Tone or
  Air knob shows it moving, as the chord's do (the Filter has no knob: the LFO page's path shows it).
  Every recipe's is Filter. **Pan** (1.6.0, the user's: *Quadrant Dub I*'s noise): the noise's place, left and right,
  its hits, rings and hiss together. The swing is the reach: 1.5 of its unit (Form's Drift 50 and this page's
  Drift 0: three quarters of the way to each side; this page's Drift +17: just to the sides); past the sides it holds
  there, so a deeper reach makes a squarer ping-pong (Form's Drift 100 and +50 here: nearly a square, left, right).
  Wave at 100 for a clean round; below it the ping-pong is the wave's share of the reach, and the wander only lets
  its middle drift a little, slowly (never more than a tenth of the way to a side, so the noise never sits on one
  side for bars); Rate **1/4** for a round each negra,
  the record's. It's a balance: what leaves one side goes to the other, the mono sum keeps the noise (about 1.3 dB
  lower at the sides, so the swing doesn't jump out). The LFO page's path shows L and R at its ends; the noise's
  echo and plate stay where they were. Back on another Target, the noise returns to the middle.
  **How far it swings is also the Noise voice's Width** (1.6.1): at Width 50 the reach above; below 50 less, and at
  Width 0 none (the noise stays in the middle); above 50 more, and at 100 the sides on every round (its shape kept).
  In 1.6.0 only a Width glide did this; the Width knob alone left the swing as it was.

![The Noise LFO page, ALGORITHM turned: the big ring, DESTINATION over it, Air in it, What the LFO moves under it; TO AIR on the rule](img/screen-noise-lfo-dest.png "The Noise LFO page: the Destination")

![The Chord LFO page, ALGORITHM turned: the big ring, DESTINATION over it, Reso in it, What the LFO moves under it; TO RESO on the rule](img/screen-chord-lfo-dest.png "The Chord LFO page: the Destination")

Every preset moves (its Drift 20 to 70: Raster's least, Floss's most), each LFO with its own Drift, Wave and
Rate. The defaults: Wave 50, 4 bars, Drift 0.

The bass and the pings have no LFO (DUB-1 1.4.0: the records never move a dub bass that way, and the
pings' was barely heard). The bass moves with the arrangement and the hand: Energy, Motion, a
nudge.

### The glide pages

![The Noise glide page half way through a song's main: TO LEVEL, TARGET Level, AMOUNT 60, DIRECTION Rise, SPAN Main; the picture: the song across, its main in grey, the noise's Level from 30 at the main's start up to 72 at its end (60% of the way from 30 to 100), the way played bright, a white line where the song is and a dot on what's heard, NOW 60 at the top right](img/screen-noise-glide.png "The Noise glide page")

A **glide** moves one knob one way across a song (1.6.0, the user's): the chord's stabs shorter and fainter as
the piece goes on, the noise rising under them and spreading from the middle out to the sides, as in Basic
Channel's *Quadrant Dub I*, where the chord ends as ghostly noises. The LFO pages swing and wander around a knob
and come back; a glide goes from the piece's own value to another, once, and stays there. Or, with Direction on
**Wander**, it drifts slowly around the piece's value, on a knob of its own choosing (below). The two can work together: the LFO on one knob, the glide on another, or
both on the same one. Each has its page: ENV a sixth time (Chord, Chord voice, Chord filter, Chord FM, Chord LFO,
**Chord glide**, then back to Chord), and SAVE a fourth time (Noise, Noise voice, Noise LFO, **Noise glide**, then
back to Noise). The button blinks while you're there.

**Fall and Rise only in Song and Set** (the Set page's Mode, GLO): they cross the song's main (the Song
page's Main, in bars), and Endless has no main, so there they don't play. In Endless the page then says ONLY IN
SONG AND SET over its picture, its knobs are grey and keep their values, and a turn says the same in the big ring;
only Direction stays live, so you can choose Wander, which needs no song and plays in Endless too.

Its knobs:

- **Target** (KNOB 1, or ALGORITHM, round): the knob it moves. The chord's: **Cutoff**, **Reso**, **Colour** (as
  the Chord LFO's), **Decay** (how long each stab rings, the Chord voice page's Decay: falling, the stabs get
  shorter, down to stubs) and **Level** (the chord's level, as OCT and its strip have it). The noise's: **Filter**
  (the Noise strip's Filter: falling, its low-pass closes, darker and further away; rising, its high-pass thins it),
  **Tone**, **Air** (as the Noise LFO's), **Level** (the noise's level: rising, louder, with more hits, as when
  you turn it up) and **Width** (how wide the noise is, below). There is no one-way Pan glide: a drift to one side
  would leave the mix lopsided at the end; Width spreads it evenly instead.
- **Amount** (KNOB 2): how much of the way from the piece's value to the knob's end it goes by the Span's end
  (the end on the left when it falls, on the right when it rises). **0**: none (the page does nothing); **100**: all
  the way, landing on the knob's end exactly as the Span ends; **50**: half way there. For example, Decay at 25,
  falling: Amount 100 ends at 0, the shortest; Amount 50 ends at about 12 (half way from 25 to 0). Rising, Decay at
  25 with Amount 50 ends at about 62 (half way from 25 to 100). So a glide always takes its whole Span, whatever
  the piece's value, and never goes past the knob's ends. (With Wander, Amount means something else: below.)
- **Direction** (KNOB 3): **Fall** (the knob turned down, to the left), **Rise** (up, to the right) or **Wander**
  (around the piece's value, slowly, at random; below).
- **Span** (KNOB 4, with Fall and Rise): over which part of the song. **Main**: from the main's first bar to its last, the outro then
  holding the end value. **To end**: over the main and the outro, the end value on the song's last bar.
  **1st half**: the main's first half, then held, so the piece lives in its end state for a while. **2nd half**:
  the piece's own through the first half, then the move, so the piece settles first and then dissolves.

How it moves: in a straight line from the main's first bar (the intro plays the piece's own), a little every
semicorchea (16th), smoothed, so no step is ever heard. If you turn Main while the song plays, or call the outro
early (HOME held + PLAY), it bends to land on its end value at the new end, without a jump. It starts again from
the piece's own value at each PLAY from the top and with each new piece (PRESETS, a set's next piece), and going to
Endless brings it back: in about a tenth of a second each time, as the DJ filter glides, so there's no click. A new
Target first brings the old one home, then moves the new one.

![The Noise glide page on Width, Rise, Amount 100, half way through a song's main: the noise's Width from 50 at the main's start to 100 at its end, NOW 86](img/screen-noise-glide-width.png "The Noise glide on Width")

**Width, the noise from the middle out** (the user's: "from mid to sides, the soundscape's amplitude changing
gradually"). The glide turns the Noise voice page's Width knob for you: the noise sounds exactly as it would with
the knob at that value (see [the Noise voice](#save-noise)'s Width: its spread, and, when the Noise LFO's
Target is Pan, how far its ping-pong reaches). So a Rise from Width 0 starts with the noise in one point in the
middle, dry, and opens it out to two separate noises left and right at 100, the ping-pong reaching the sides on
every round; a Fall from 100 gathers it back into the middle. Amount and Span set how far and how fast, as for every
glide (a Rise from the piece's own Width, say 66, goes from 66 to 100: start lower for the whole way). The noise's
place stays balanced, never on one side only, and about as loud throughout (within 2 dB; in mono the hiss is about
3 dB lower at Width 100, as two separate noises are). The ping-pong's middle drift (the wander, Wave below 100) is
never widened. (1.6.0's glide moved the noise only around the piece's own Width, so from a Width 0 it started
already spread; 1.6.1 fixed it.)

![The Noise glide page on Wander: TO TONE, TARGET Tone, AMOUNT 40, DIRECTION Wander, PERIOD 16 bars; the picture: three Periods across, the band from -40 to +40, the way it went bright, where it's going dim, NOW +20](img/screen-noise-glide-wander.png "The Noise glide on Wander")

**Wander** (Direction's third): instead of one way across the song, the knob drifts slowly around the piece's
value, as the LFO's wander does, but on the glide's own Target, so it can be another knob than the LFO's (the
Chord LFO on the Cutoff, the glide wandering the Decay; the Noise LFO's ping-pong on Pan, the glide wandering
its Width). **Amount** is then how far it may go either way, never past the knob's nearer end (so it stays
balanced: Decay at 20 wanders at most 20 either way, whatever the Amount). KNOB 4 becomes **Period**: 8, 16, 32
or 64 bars, the time from one place to the next (a new one at random every Period, the way to it a smooth S). A
Wander needs no song: it plays in Endless too. Turning the Period or the Amount while it wanders never jumps; it
starts again from the piece's own value at PLAY, with a new piece and with a new Target. The page's picture then
shows three Periods across: the places it went through, where it's going (dim), the band it wanders in (two dim
lines, its ends written), and WANDER 16 BARS under it.

**The piece's value is never changed.** The knob on its own page shows the piece's value, the one a save keeps;
the glide is what plays over it. With the LFO on the same knob they add: the LFO swings and wanders around the
gliding value (the chord's Cutoff closing across the piece, its wander around it as ever).

![The Chord voice page on Ufer while a Decay glide rises, half way through the main: DECAY's ring, a pale band from the piece's value round to 100 just outside and just inside it, a white dot about half way along](img/screen-chord-voice-glide.png "The target knob showing its glide")

**The target knob shows it**, as a knob the LFO moves does (below, *The moving knob*): on its own page (the Chord
voice page's Decay, the Chord filter page's Cutoff, the Noise voice page's Width, a strip's Level), two pale lines
just outside and just inside its ring span where the glide takes it, and a dot on the ring is where it is now,
white while it plays, moving as you hear it. With **Fall** and **Rise** the lines run from the piece's value to the
end value (Decay 25 rising with Amount 100: from 25 round to 100), and the dot travels along them as the song goes,
held at the end in the outro; they show in Song and Set (in Endless these don't move, so the ring is plain). With
**Wander** they span how far it may go either way (Decay 25, Amount 40: 0 to 50), in Endless too. The ring's teal
still ends at the piece's value, the one you turn; turn it and the lines move with it. Amount 0: the ring is plain.
With the LFO on the same knob, the glide's lines turn a deeper teal and the LFO's pale ones ride on them, around
where the glide has the knob now; the one dot is the two together, what's heard. On a strip, the dub mixer's ride
on a Level that glides starts from where the glide has it, the same way. The big ring, while you turn the knob,
shows your value alone, as it does with an LFO.

The picture, across the screen as the LFO page's: the song (the intro and the outro a band in the accent at the
top, the main in grey, MAIN under it), the Target's knob from its left end at the bottom to its right end at the
top, the piece's own value dotted across, and the glide's path: flat at the piece's value until the Span begins,
a straight line to the end value, flat after it. The part already played is bright, the rest dim; a white line
down where the song is, a dot on what's heard and its value at the top right (NOW 60). The start and the end
values are written at the path's ends. AMOUNT 0: NO GLIDE when there's nothing to move.

Each piece keeps its own glides; every recipe's Amount is 0 (no glide). A piece with any glide knob turned is
saved in format 41 (see [Older saves](#older-saves)).

**A dissolve like *Quadrant Dub I*'s.** The Set page (GLO): Mode Song. The Song page (HOME twice): a short
intro, a long main (160 bars or more), a short outro. ENV six times, the Chord glide: Target **Decay**, Amount
100 (to the shortest exactly at the main's end; 70 to 80 keeps a little ring), **Fall**, Span **Main**: the stabs
shorten bar by bar until they are clicks in the echo. (Level as the Target instead, Fall, Amount 50 (half way to
silence), makes them fainter; with the Chord LFO on the Cutoff they keep their slow sweep
as they go.) SAVE four times, the Noise glide: Target **Level**, **Rise**, Amount 40 to 60 (from a quiet noise,
Level 15 to 25: it ends about half way up), Span **Main**. PLAY. For the noise's ping-pong growing wider as the chords vanish: the Noise LFO
(SAVE three times) on **Pan** at **1/4** with a small reach (Form's Drift 10, the page's Drift 0), the Noise voice's
Width low (10), and the Noise glide on **Width**, **Rise**, Amount 100 (to Width 100, the sides, at the main's end; one glide a page: Width instead of Level; keep
the noise's level where you want it on the Noise page).

### The voice pages

Press a layer's button again (ENV on the Chord page, ARP on Pings, LFO on Bass, SEQ on Drums, SAVE
on Noise) for its **voice page**: four more knobs that shape its sound. The button blinks while
you're there; press it again for the next page, or go anywhere else as usual. ALGORITHM still changes
the voice.

Most knobs are **relative to the voice as it is**: 0, the middle, is the preset; turning moves
away from it, to −50 or +50 (with the notch at 0). Two are **one-sided**, 0 to 100 from the voice's
own, since the voice can't go the other way: the chord's **Attack** (0 the voice's strike, slower
from there) and the pings' **Bend** (0 the voice's own fall, more from there). The chord's
**Cutoff** (on the Chord filter page) is around the piece's own, −50 to +50 (0 the piece's); its
**Env** and **Env decay** are the piece's own, −50 to +50 (0 the voice's); its Decay is its own, 0–100. The
registers (the pings' and the bass's Octave) come first. Your turns stay when you change the voice,
so a chord made slower and brighter stays slower and brighter on the next voice. Holding GLO 1.5 s
(the piece back to its recipe) puts them back to 0. Each piece keeps its own.

The middle of the screen shows the layer live, as its page does: the spectrum of its sound, with the chord's name,
and its lane under it.

| Voice page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|---|
| Chord voice | **Attack**: 0 the voice's strike, up to a slow swell | **Decay**: how long a stab rings, 0–100, from 60 ms to 1.5 s (times the voice's own length) | **Colour**: the voice's own colour (also on Chord FM) | — |
| Chord filter (ENV a third time) | **Cutoff**: the low-pass, darker or brighter than the piece's own (see [ENV a third time: Chord filter](#env-a-third-time-chord-filter)) | **Reso**: the filter's resonance | **Env**: how far each stab opens the filter | **Env decay**: how quickly it closes again |
| Pings voice | **Octave**: two octaves down to two up | **Tone**: round to metallic (moves the piece's Ping tone) | **Length** | **Bend**: the pitch falling at the strike, 0 the voice's own, up to from four times its note |
| Bass voice | **Octave**: −1, 0, +1 | **Shape**: up, towards a square; down, towards a pure sine | **Gate**: how long each note holds, against its groove's (Drone's to the whole bar at +50) | **Glide**: how long it slides to the next note, ~1 ms to ~250 ms |
| Kick | **Tune**: semitones from the key's note, −12 to +12 | **Length**: how long it booms | **Punch**: the kick's start pitch and its click; left of −50, **Soft**: the kick swells in over 1 to 40 ms, no click | **Rumble**: a dark roar under the kick, none at 0 |
| Hats (SEQ a third time) | **Level**: against the kick | **Tone**: dark to bright | **Length**: how long they ring | — |
| Noise voice | **Air**: the hiss under it | **Tone**: the rings darker or brighter | **Decay**: how long each hit rings | **Width**: the whole noise, mono and dry (0) to two noises, left and right (100); the Pan ping-pong's reach |

The chord's Decay is the voice's length times its own: an Organ or a Pad rings longer than Saws at
the same Decay. Each stab opens the filter and closes it again, bright at the strike and darker
within about 50 ms, as the classic dub techno stab does; how far it opens (Env) and how quickly it
closes (Env decay) come with the voice and the piece, and are on the Chord filter page. Decay still
makes the whole stab, its filter too, longer or shorter. The bass's Bite and the pings' Ratio are on their FM pages (see
[The FM pages](#the-fm-pages)).

### HOME: Form

![The Form page: ENERGY 0, VARY 50, MOTION 12 (its ring in segments, a zone each), DRIFT 50](img/screen-main.png "The Form page")

How the piece unfolds (the Dub page until 1.4.0). The middle of the screen is the spectrum (see
[The screen](#4-the-screen)); **ALGORITHM** here (and on any page without a voice, a walk or a target of its own): **Drive**. **HOME** again: the Song page (below), then the Key page.

- **Drive** (ALGORITHM, BLN-1): 0 to 100, the set's crescendo, the tempo kept: turn it up slowly to build to a
  climax, down to come back. Each step adds groove on top of what the piece plays (never less), from the next bar:
  the pump deeper (the Duck towards its top, a full duck on every beat past 50), the swing a little nearer a shuffle,
  the kick's rumble up; the bass fuller (every note of its groove by 80) and rolling on the offbeats against the kick
  (from 30; the 16ths after them too from 70); the shaker on every eighth (40), the open hat on the offbeats (50), the
  rim on two and four (60), the shaker on every 16th (70), the clap on two and four (76); the climax at 90: a
  syncopated ghost rim, and on each phrase's last bar a clap roll and a ghost kick into the next. Parts the song has
  out stay out. A bass on Drone stays a drone; a riff stays as written. For playing: not saved, it
  stays where it is when you change piece; MIDI CC 36.
- **Energy:** busier or sparser, now: 0 in the middle, the notch there. Down, sparser and drier:
  fewer and quieter pings, fewer and quieter hats, fewer and shorter stabs, a thinner bass line, a
  sparser kick. Up, busier and brighter: more of each, louder hats, longer stabs, a thin bass filled
  back in, the kick nearer four on the floor (on Kick Four it stays four on the floor whatever Energy does).
  It leans the arrangement, never locks it (1.4.0, after
  the variety study: past halfway it used to fix the phrases Thin or Full, and Motion stopped
  working): past halfway down a Groove Motion picks comes as a Thin; past halfway up a Break comes as
  a Groove, the kick staying. Motion's sections go on at any Energy. For playing: not saved, and it
  stays where it is when you change piece. (The Arrangement page's KNOB 1 too until 1.4.0's space
  pages, now there the Width; the DJ filter, KNOB 1 here until 1.4.0's Chord pages, is on SELECT, on
  every page.)
- **Vary** (1.4.0, Evolve's place): how much the loop changes, from held to restless: the stab
  pattern turning and gaining or losing stabs, stabs and whole bars dropping out, the shaker's
  pattern, the pings' notes, loops sitting out, octave jumps in the bass, how far the kick's shape
  wanders (see [The layers](#5-the-layers)). Each layer's own Vary (its part page) trims it for that
  layer, or holds it. A continuous knob, every step heard, no thresholds. Its scale follows the records
  (1.4.0, format 35): **50 is the classic records' middle**; 0 to 50 the held loops up to it, in even steps; 50 to 100 on to the most restless and past,
  each step a little more than the last (about 5%), so the knob's top half is where the change grows
  fast. The Berlin presets sit between 30 (Floss, Tresor) and 70 (Raster). At 0, with Motion at 0 and the
  Drums page's Kick on Four too, it's a strict loop: every stab every bar, the kick four on the floor,
  no fills, the phrase plan as it was drawn when the music started (good for playing along with other
  gear), and no throws. To keep the groove now, at any Vary, hold
  SEL: Lock. Vary also moves the **bass's groove**, rarely, to a neighbour (Offbeat to Dotted, say),
  and back towards the piece's own later, as the square of the bass's amount: at 100, every few
  minutes; at 86, a quarter as often; at 50, hardly ever (the classics' bass keeps its groove); at 0
  (or the bass on Hold), never. It no longer nudges the
  sound by itself (Evolve did, above 40): the sound moves with Drift.
- **Motion:** the arrangement, in three zones, each adding a new kind of event (the ring in segments;
  turning it, the big ring names the zone and says what it adds): **Breathes** (0–39), parts ridden out
  and back by the dub mixer and the kick out a bar or two (not on Four), off the phrase lines (at 0 nothing ever
  leaves); **Sections** (40–69), Thin and Groove phrases join, rarely at first, then often; **Breaks**
  (70–100), Breaks join, the kick and the bass out for a phrase (see [The arrangement](#6-the-arrangement)).
  Every step changes how often. Only the arrangement (1.4.0, after the variety study): how far the sound
  moves is Drift's, so a still arrangement can still breathe, and a busy one can be dry. (The Mixer knob's
  moves are here since 1.4.0's last builds: an older project's Motion and Mixer become Motion, as near as
  they sounded.)
- **Drift** (1.4.0, the variety plan): how much the sound moves, from still to restless, one amount for
  all of it: the chord's and the noise's LFOs (their wave and their random wander; see
  [The LFO pages](#the-lfo-pages): each LFO page's Drift more or less of it), how far the filter's long
  sweeps go (about 1.6 octaves either way at 50, a little more above, a new place every 6 to 20 bars, off the
  phrase's line, glided to over 3 to 7.5; a piece you changed in an older project keeps the old pace, 4 to 14), how much the stabs' filter, the echo's heads, its band-pass and its feedback wander
  (Motion's until now), and the dub mixer's slow rides of the parts' levels and sends (the Arrangement
  page's Mixer until now). A continuous knob, every step heard. At 0 the piece's sound holds still (a
  Break still goes dark, a Thin a little); at 50 the classic records' middle (about an octave of the
  chord's filter, the levels a few dB); at 100 the most restless of them. Turning it leaves the music's
  choices as they were: the notes, the patterns and the arrangement go on the same. (The Drift that
  was here until 1.4.0's Chord pages, how long a chord lasts, is the Chord page's Change.)

### HOME again: Song

![The Song page: INTRO 32 bars, MAIN 160 bars, OUTRO 32 bars, KIND Pulse; the song's shape in the middle, a row a part from where it comes in to where it leaves](img/screen-song.png "The Song page")

The piece's song (1.4.0): how long its intro, its main and its outro are, and which parts come first
(see [Songs](#songs-an-intro-the-main-an-outro)). It plays when the Mode (the Set page, GLO) is Song or
Set; in Endless the page shows the song it would be, dimmed. HOME again goes to the Key page.

- **Intro:** 0 to 128 bars, a phrase (8 bars) a click; None: the song starts full.
- **Main:** 32 to 512 bars, a phrase a click: the piece as Endless plays it.
- **Outro:** 0 to 128 bars; None: it stops at the main's end.
- **Kind:** Ambient (the noise and the chord's wash first) or Pulse (the kick and the bass first).

In the middle, the song's shape: a band over the rows, the intro and the outro in teal at its ends,
the main between; under it a row a part (the lanes' rows, in their colours), each from where it
comes in to where it leaves, dimmer as it fades in and out; while a song plays, a white line where it is.

### HOME a third time: Key

![The Key page: TEMPO 122, ROOT F, MODE Dorian, SWING 51%](img/screen-key.png "The Key page")

The piece's key and time, which a dub track seldom changes. HOME blinks while you're here; HOME
again goes to the Drop page.

- **Tempo:** (BLN-1) turned while playing, the tempo glides to the new value at about 2 BPM a second, the
  echo's time with it, so you can move a set's tempo on the go without a jump; stopped, it is there at once.
  Following a MIDI clock, it shows the clock's tempo (**128.4 EXT**) and the knob waits (see
  [Sync with a DJ mixer or a laptop](#sync-with-a-dj-mixer-or-a-laptop)). 40 to 160 (from 1.6.0; it was 40 to 140, and 90 to 140 before 1.4.0). Over 140 is for music written
  at its own fast pulse (up to 160, as Hart's 142 and hard techno's faster); a piece over 140 is saved in format 43 (see
  [Older saves](#older-saves)). Under about 43 BPM the
  echo's longest time (a bar) no longer fits its tape (5.6 s): it stays at 5.6 s, and the Dub page shows its time as
  it is ("5.6 s" in place of "1 bar"); the other times fit at any tempo.
- **Root:** the key's root note. The scale moves with it, and the chord at once.
- **Mode:** **Minor** (Aeolian), **Major** (Ionian), Dorian, Mixolydian, pentatonic minor and major, Phrygian, Lydian (the most common first; the screen shows Aeolian as Minor and Ionian as Major), and five
  Japanese scales, five notes each (1.4.0): **Hirajoshi** (1 2 ♭3 5 ♭6, shown "Hirajosh"), **In** or Miyako-bushi
  (1 ♭2 4 5 ♭6), **Iwato** (1 ♭2 4 ♭5 ♭7), **Yo** (1 2 4 5 6) and **Insen** (1 ♭2 4 5 ♭7). Their chords are built
  as the pentatonics' are (stacked in fourths, three tones a chord); where a scale has a half-step, the stabs never
  sound its two notes side by side: the upper one goes up an octave, a minor ninth (the koto's colour, not a
  cluster). It
  loads the mode's scale. Editing the scale with the keys
  makes it Custom.
- **Swing:** the off sixteenths late, from straight (50%) to a heavy lilt (70%): everything on them, the stabs, the bass, the pings and the drums, together. Each preset sets its own: Hart straight, the hard ones (Tresor, Rost, Glas, Stahl) a touch at 52–53%, the rolling ones 54–56%, Spaeti the bounciest at 57%.

### HOME a fourth time: Drop (BLN-1)

How the energy comes down after a **Drop** that lands (the Arrangement page's black 6, S1: Impact, Fermata,
Fake-Out), the piece's own and saved
with it. Each knob is a stage's length, in phrases of 8 bars, from Off (the stage skipped) to 56 bars;
HOME again goes back to the Form page.

- **Peak** (KNOB 1, 16 bars): full power after the landing.
- **Release** (KNOB 2, 8 bars): easing back from the peak.
- **Bridge** (KNOB 3, 8 bars): held and hypnotic, the echo and the space up.
- **Settle** (KNOB 4, 8 bars): a steady groove, less drama.
- **Lock in** (ALGORITHM, 32 bars): the groove held at the piece's own energy.

A piece whose descent is changed is saved in format 44; one at the defaults is saved as before (format 43
or older), so older BLN-1 releases and DUB-1 still read it.

### ENV: Chord

![The Chord page: SAWS, DENSITY 3, THROWS 70, CHANGE 64 bars, VARY 0](img/screen-chord.png "The Chord page")

The chord has five pages, ENV pressed in turn: **Chord**, its part (what it plays and how that
changes); **Chord voice**, its strike and length; **Chord filter**, its filter and the sweep each stab
makes; **Chord FM**, the FM voice and its Colour (for every voice; see
[The FM pages](#the-fm-pages)); **Chord LFO**, its slow movement (see [The LFO pages](#the-lfo-pages));
then back to Chord.

- **Density:** how many stabs a bar, one to six, a click each (1.4.0: a count; it was 0–100, the steps
  between two counts alike), on a Euclidean pattern off the beat. Vary may add or take one now and then, leave one out, or rest a whole bar.
  Past six, three **figures**, written out as the bass's grooves are (1.6.0): **Quadrant** (Basic Channel's *Quadrant
  Dub I*), two bars in turn from the phrase's first, A `..x.|..x.|x...|x...` then B `..x.|..x.|x...|..x.`;
  **Loop** (*Q-Loop*), `xxxx|xxxx|xxxx|x...`, thirteen semicorcheas a bar; and **Skank**, `....|x...|....|x...`,
  the chord on beats 2 and 4, reggae's chop (the first, on 2, the stronger). For a skank, give it a short Decay
  (8 to 12), the Keys, Organ or Tonewheel voice and plain triads on the Chords page; a piece with Skank is saved
  in format 43. A figure doesn't turn: Vary changes it
  slightly, a stab left out or moved a semicorchea, always from the figure as written (never further), and leaves
  out a stab or a whole bar as for the counts; at Hold it plays exactly. The bar's first stab is the strongest, as
  ever. Energy (the Form page) moves the counts, not the figures. (Loop keeps the four voices striking: the busiest
  setting of the chord, about as heavy for the FM-1 as Density 6.)
- **Throws:** how often a stab is thrown into the echo: at 0, never (but the last stab of a fill);
  at 50, about one stab in eight; at 100, about one in three. More in a Break; fewer in the tighter pieces (their looseness). A
  thrown stab's dry is 6 dB down. The chord's throw (the Arrangement page's F♯3 held) throws every stab, whatever it is.
- **Change:** how long a chord lasts before it moves on: 2, 4, 8, 16, 32 or 64 bars, or Hold (it
  moves only when you press EDIT); a switch, its seven positions as dots. The chord moves at the
  start of a bar. (The Form page's Drift until 1.4.0's Chord pages: the same value, kept.)
- **Vary:** the chord's trim on the Form page's Vary: how often the stabs' pattern turns (a step
  round, or a stab gained or lost, within one of Density's), more or less than Form's Vary has it
  (0: as Form's). At Hold (the far left) never, at any Vary: the pattern still, every stab of it played
  (no stab left out, no bar without one; the arrangement's Groove and Break still thin it). At Vary 82,
  about every seventh bar at 0, more than twice as often at +50.

The chord's **Wet** (the stabs dry against their echo) left this page in 1.4.0's Chord pages. Its
sends are now the chord's **channel strip** on the Arrangement page (white 1 held: Level, Echo,
Plate, Filter); the dry against them stays each piece's own, on no knob, and the Arrangement page's
Wet moves it on top. The stab's sound, the voice, comes with the piece (ALGORITHM changes it).

### ENV again: Chord voice

![The Chord voice page: SAWS, ATTACK 0, DECAY 25, COLOUR 0, KNOB 4 empty; the chord's spectrum in the middle](img/screen-chord-voice.png "The Chord voice page")

The chord's strike and length (the Chord sound page until 1.4.0's Chord pages; its filter has its own
page since format 36, the next, ENV again). ALGORITHM still changes the voice. KNOB 4 is empty.

- **Attack:** 0 the voice's strike, up to a slow swell.
- **Decay:** how long a stab rings, 0–100, from 60 ms to 1.5 s (times the voice's own length). The filter's
  envelope follows it, at the pace the piece gives it (Env decay, on the Chord filter page).
- **Colour:** the voice's own colour, the same knob as on the Chord FM page (on every voice, FM or not).

### ENV a third time: Chord filter

![The Chord filter page: SAWS, CUTOFF 0, RESO (the LFO on it: its reach two pale lines, a white dot where it is now), ENV, ENV DECAY; the picture: the cutoff falling from 580 Hz to 420 Hz between 10 ms and 1 s, 0.5 oct, half 40 ms](img/screen-chord-filter.png "The Chord filter page")

The chord's filter, a low-pass, and the sweep each stab makes on it (Cutoff and Reso were the Chord
voice page's; Env and Env decay were on no page, each piece's own). ALGORITHM still changes the voice.

- **Cutoff:** where the low-pass sits, around the piece's own: 0, the middle (the notch there), is
  the piece's brightness; −50 darker, +50 brighter, each step about an 18th of an octave (±2.75
  octaves at the ends), as the main filter turns around its middle. (The piece's own, its recipe's,
  is 110 Hz to about 5 kHz; the filter goes from 90 Hz to 12 kHz.) Each stab opens it further for a
  moment (Env), the arrangement's sweep moves it (with Drift), and with the piece's looseness each stab sits a little
  higher or lower (up to about half an octave). (A 0–100 knob until 1.4.0's layers' pages: what you
  had set is kept, as its offset from the piece's own.)
- **Reso:** the filter's resonance, −50 to +50 around the voice's own.
- **Env:** how far each stab opens the filter, −50 to +50 around the voice's own (0: Saws about 2.5
  octaves, an Organ 0.7): at −50 not at all, at +50 twice as far. Each preset has its own.
- **Env decay:** how quickly it closes again, −50 to +50 around the tie to Decay (0: a quarter of the
  stab's length and 20 ms), each 12 or 13 steps about twice as slow (±50: 16 times quicker or slower).
  Each piece has its own (Basic and Steppers +31: the sweep heard, a "wow" rather than a click).

**The picture.** The middle of the screen draws the stab's filter as it plays: the cutoff over time,
in the chord's teal, up the screen in octaves over the Cutoff (4 octaves the whole height; more, along the top), on a
time line in decades, 10 ms, 100 ms and 1 s marked under it; the stab's level faint behind it.
Env moves where the curve starts, Env decay moves its fall left (quicker) or right (slower), and
Decay moves both the fall and the ring behind it. At the left, the cutoff at the strike and at rest,
in Hz; at the right, how far it opens (Ufer: 0.5 oct) and its half-time (half 40 ms), a white dot on the
curve where it is half closed. At Env −50, NO SWEEP.

**The moving knob.** The Chord LFO (its wave and its drift) moves the knob its Destination names:
the Cutoff (every recipe's) or Reso, here, or Colour, on the Chord FM page. That knob shows it: two
pale lines, just outside and just inside its ring, span how far they reach either way, and a white
dot on the ring is where it is now, moving as you hear it. The knob's own place, the middle they
swing around, is where its teal ends (its own dot left out while the LFO moves it). A glide on a knob
shows the same way (see *The glide pages*).

### ARP: Pings

![The Pings page: BLIP, DENSITY 30, VARY 0, the third and fourth knobs empty](img/screen-pings.png "The Pings page")

The pings' part. ARP again: the **Pings voice** (below); again, the **Pings FM** page (see
[The FM pages](#the-fm-pages)); again, back.

- **Density:** how many notes each loop holds, none at 0 to five at the top, a little fewer while
  the sweep is dark. A change shows up as each loop comes round.
- **Vary:** the pings' trim on Form's Vary: how often the loops change (a note moved, or one sat out
  for a pass), 0 as Form's, Hold never (see [The pages](#8-the-pages)).
- **Octave** and **Tone** (KNOB 3 and 4, BLN-1): the Pings voice page's (below), here too, so the first press has
  what you reach for while playing. Their sends are their **channel strip** on the Arrangement page (white 2 held).

**ARP again: Pings voice**

![The Pings voice page: BLIP, OCTAVE 0, TONE 0, LENGTH 0, BEND 0](img/screen-pings-voice.png "The Pings voice page")

- **Octave:** the pings two octaves down to two up (KNOB 1, as on the Bass voice page). While
  playing, a ping sounds at once in the new octave.
- **Tone:** round to metallic (it moves the piece's Ping tone), −50 to +50.
- **Length:** how long each ping rings, −50 to +50 around the voice's.
- **Bend:** the pitch falling at the strike, 0 the voice's own, up to from four times its note.

### SAVE: Noise

![The Noise page: VINYL, DENSITY 56, VARY 0, the noise's groove under the chord](img/screen-noise.png "The Noise page")

SAVE, a tap: the Noise page, its part (Density, Vary, and the Noise voice's Air and Tone, BLN-1: the first press what
you reach for); again, the **Noise voice** (Air, Tone, Decay,
Width); again, the **Noise LFO**; and again back. Its sends, the plate and the echo, are its
**channel strip** on the Arrangement page (white 7 held).
The noise isn't a bed of hiss but a voice of its own, played like the drums:

- **The crackle groove:** hits on a two-bar pattern of sixteenths, spread evenly (a Euclidean
  pattern), turned and with a hit or two nudged a step off, now and then one a quiet ghost. When a
  phrase starts the pattern is drawn again, or now and then kept, so a motif comes back (kept more
  often as Vary falls). Break and Thin phrases have fewer hits.
- **Rung on the chord:** each hit is a short burst of noise that strikes three resonators tuned to
  the chord's root, third and fifth, low (E1 to Eb2), the root in the middle, the third left, the
  fifth right. They're retuned at each hit, so the crackle follows the chord. Then a band-pass
  (Tone) takes the top off: almost nothing above 2 kHz. It goes into the plate, a little into the
  echo, more while a stab is thrown. In a Break or Thin phrase it rings longer, to carry the music.
- **The Air:** a quiet hiss under it, and now and then a dry vinyl click.
- **Under the duck:** the noise dips on every beat, deeper than the music, and swells between.

The Noise page, its part:

- **Density:** how many hits ring in the two bars, from none at 0 to 16 at 100 (8 at 50), every step
  heard (between two counts the last hit comes in faded); the dry clicks come with it, and at 0 they're gone too (the hiss stays: Air). A turn is heard from the
  next bar.
- **Vary:** the noise's trim on Form's Vary: how often its groove is drawn anew at a phrase's start,
  rather than kept (each piece's own pace under it): 0 as Form's, Hold never (the groove kept) (see
  [The pages](#8-the-pages)).

![The Noise voice page: VINYL, AIR 66, TONE 0, DECAY 50, WIDTH 50](img/screen-noise-voice.png "The Noise voice page")

SAVE again, the **Noise voice**: Air runs from nothing at 0; Tone is around the piece's own noise,
0 in the middle; Decay 50 is the middle:

- **Air:** the hiss under it, from none at 0 to the loudest at 100.
- **Tone:** the band-pass, the rings darker (about 250 Hz) or brighter (up to about 2 kHz). The
  arrangement's sweep moves it too.
- **Decay:** how long each hit rings on the chord, from a knock (about 70 ms) to a hum (over a second).
- **Width:** the whole noise, from one point in the middle (0) to two separate noises, left and right (100); 50
  as the pieces have it, and as every Width sounded before 1.6.1. Below 50 the rings, the hiss and the clicks
  gather into the middle and the noise's share of the plate and the echo gets smaller (at 0 about a quarter: the
  plate itself is always wide, so a mono noise has to be a drier one); at 0 the noise is mono and dry. Above 50
  the rings spread (the third left, the fifth right, and the root on each side rung apart), the hiss splits into a
  left one and a right one that aren't alike, the clicks and Dust's bursts land further out; at 100 the two sides
  have almost nothing in common. Every character answers, Dust too (it has no rings). With the Noise LFO on Pan,
  Width also sets how far the ping-pong swings: none at 0, the LFO page's own at 50, the sides at 100. (Until
  1.6.0 the knob only spread the rings, so Dust didn't change and Width 0 wasn't mono. From the Noise space page,
  gone in 1.4.0's channel strips.)
- The **level** is on OCT− / OCT+, as the layers' are, 5 a press; both together mute the noise, its
  level kept.
- **ALGORITHM:** (here and on the Noise page; on the Noise LFO page it is the LFO's Destination) the noise's character, the same machine set otherwise: **Vinyl** (the default: the
  crackle groove rung on the chord), **Tape** (the hiss through the resonators too, a pad that swells
  between the beats; fewer hits, longer, darker), **Dust** (dry clicks and bursts, no ringing; more
  of them, brighter), **Room** (on the key's tonic triad instead of the chord, long, more air),
  **Machine** (inharmonic, metallic). Its name shows at the left of the knob strip, and a message says it
  ("NOISE Tape").

The middle of the screen shows the noise alone, its spectrum, so you can see its colour as it moves. Each preset has its own: Ufer on Vinyl; Klettern and Floss on Tape; Glas and Raster on Dust; Frost and Dunkel on
Room; Tresor, Stahl, Hart, Spaeti and Rost on Machine.

**Where the noise sits.** Its Width is on the Noise voice (above). How much of it rings in the
plate and how much goes into the echo are its **channel strip**'s (the Arrangement page, white 7
held: Plate and Echo, 50 as the pieces have it, none at 0, twice at 100; a thrown stab still sends
more), with its Level and a Filter: its high-pass on its rings and its clicks (the hiss is above it), its
low-pass on all of it, the hiss too, in the noise's own filters (as its LFO's Filter), at no cost. The Noise space
page that held them (SAVE a third time, until 1.4.0's channel strips) is gone.

How fast its levels, tone and decay drift is each piece's own (its recipe), and so is the pace its
groove changes at, under the Noise page's Vary; the groove is drawn anew at a phrase's start now and
then, more often as Vary rises, and Lock keeps it. Its drifts move on the barlines.

The Arrangement page's Wet moves the noise too: its dry down and its plate and echo up, or the other way.

### LFO: Bass

![The Bass page: SUB, GROOVE Offbeat, VARY 0, DENSITY 100 (its ring in segments, Sparse and Pickups), FIFTH 20](img/screen-bass.png "The Bass page")

The bass's part (its structure all here: the groove first). LFO again: the **Bass voice** (Octave,
Shape, Gate, Glide: see [The voice pages](#the-voice-pages)); again, the **Bass FM** page, its Bite
there (see [The FM pages](#the-fm-pages)); again, back.

- **Groove:** the pattern, from sparse to busy: Drone (one note a bar, held almost to the next),
  Offbeat (the four off-beat eighths), Dotted (two notes a dotted eighth apart, twice a bar), Sync
  (three notes, syncopated) and Roller (six notes a bar, rolling); then, past Roller, **Quadrant**
  (`x...|..x.|x...|..x.`, Basic Channel's *Quadrant Dub I* bass: long-short, long-short, a negra con
  puntillo (dotted quarter) and a corchea (8th) twice, the long notes on the beats, the short ones on the
  "ands"). Past Quadrant, the reggae grooves (1.6.0, format 43): **Steppers** (`x...|x...|x...|x...`, a note on every
  negra (quarter), as Jah Shaka's steppers), then three **riffs**, bass lines written after the records, short
  notes (about a semicorchea (16th) and a half) that play the key's scale over the chord's root, so they fit any
  root and mode and follow the chord as it moves:
  - **Nile** (Augustus Pablo, *East of the River Nile*), two bars, resting on the one:
    `....|x...|x.x.|....` the root, a third up, the third again; then `....|x...|x.x.|....` the root, a fifth down
    twice (F Ab Ab, F C C in F minor; the record sits an octave higher: Octave +1).
  - **Zion** (Mad Professor, *Zion*), four bars round the fifth under the root: `....|....|x.x.|x.x.`,
    `x...|x.x.|x...|....`, `....|....|x.x.|xxx.`, `x...|x.x.|x...|....` (in D minor, as the record: A A C C,
    A A C D, D C Bb Bb A, G G A D).
  - **Satta** (Augustus Pablo, *Satta*), four bars, resting on the one, the line in the bar's second half:
    `....|...x|.x.x|.x..`, `.x..|...x|.x.x|.x..`, `....|..xx|xx.x|.x..`, `....|...x|.x.x|.x..` (on A: E A A A,
    G C♯ E E E, E E A A A A, E A A A; Mixolydian gives the record's C♯ and G).

  A riff's bars come in turn from the phrase's first, as the chord's figures do. Density thins any of them (a
  riff's first note is always kept); a riff's B bars (4 and 8) play it as written, its own last bar being its
  turn. Vary now and then moves a reggae groove to its neighbour among the four (Steppers, Nile, Zion, Satta),
  never out of them, as it moves Quadrant to Roller. A piece with one is saved in format 43.
- **Vary:** the bass's trim on Form's Vary: how often the phrase plan is drawn anew (which notes
  play, its octave note: below), and the borrowed groove (Form's Vary, above): 0 as Form's, Hold never
  (the plan kept as it was first drawn) (see [The pages](#8-the-pages)).
- **Density:** how many of the groove's notes play, in two zones. At 0 the bar's first note alone,
  at 100 every one; between, the groove's notes join one by one, each step fading the next one in
  (1 + (n − 1) × Density of a groove's n notes: Offbeat at 50, two and a half). **Sparse** (0–29): the
  B bars all sparse. **Pickups** (30–100): a busy B bar plays the whole groove and a pickup into the
  next bar. The bar's first note is always kept; Drone, one note, changes only at 30, its pickup.
  Which ones play is drawn once a phrase (the phrase plan): the same every A bar, every other one in a
  sparse B bar. **Energy** (the Form page) thins it further, or fills it back towards every note.
- **Fifth:** how often a note is the chord's fifth instead of its root. A note on the bar's first
  sixteenth is the root, except with Drone: there Fifth sets how often a whole bar is the fifth. With
  Quadrant the fifths are placed, not drawn: Fifth at 0, every note the root; Fifth anywhere above 0, the
  root on the beats and the fifth on the "ands", every bar (on a chord of E: E B E B, as the record). A riff
  plays its notes as written: Fifth leaves it be. On Steppers, Fifth works as on the first five.

On the Bass voice page, **Octave** is −1, 0 or +1. At 0 the bass sits between E1 and Eb2 (41 to
78 Hz); at +1 an octave higher; at −1 an octave lower, E0 to Eb1 (21 to 39 Hz): felt more than
heard, and lost on small speakers.

![The Bass FM page on Sub: SUB IS NOT FM: ITS BITE ALONE; ALGO, RATIO and FEEDBACK grey, BITE 0](img/screen-bass-fm.png "The Bass FM page, a voice not FM")

### SEQ: Drums

![The Drums page: DRUMS 1/4, KICK Four, HITS (its ring in segments, a zone each), VARY, PICKUP Ghost](img/screen-drums.png "The Drums page")

The drums' part. SEQ again: the **Kick** page (its sound); again, the **Hats** page; again, the
**Pattern** page (below); again, back.

- **Kick:** the kick's shape, a switch, from the fullest to the sparest: **Four** (four on the floor),
  **Ghost** (four, with two and four ghosted, about 10 dB softer), **Half** (one and three), **Drop**
  (1.6.0: three alone, `....|....|X...|....`, the reggae one drop), **One** (the downbeat alone). One click is
  one position. Drop wanders to its neighbours, One and Half (Half with the rim on 3 is rockers); a Thin phrase
  takes it to One or none; a fill keeps its kick on 3 and stops after it; a song's intro builds Drop, Half,
  Four, and its outro thins back to Drop. On **Four** none of that: four on the floor in every bar of a song,
  intro and outro included, and Energy doesn't move it. A piece on Drop is saved in format 43. It takes effect from the next bar, even at a
  piece's opening, and holds for a few phrases; with Vary up it wanders now and then to a
  neighbouring shape (on Four, a Thin phrase ghosted or half). Vary lets it wander
  further, a Thin phrase takes it a step sparser, and Energy (the Form page) moves it. The kick is out in
  a Break and the second half of a fill; with the Pattern page's Play on your own bars, your kick lane plays
  instead.
- **Hits:** how busy the hats are, in four zones (its ring in segments, the zone's name on the big ring
  as it turns). **Shaker** (0–14): the shaker alone, from none to all twelve sixteenths that aren't the
  open hat's, the ones before the beats first, a step more as it turns (between two counts the next
  step comes in faded); at 0 no hats at all, the kick only. **Open hat** (15–39): the open hat joins,
  on the off-beat of beats 1 and 3. **Offbeats** (40–69): the open hat on all four off-beats.
  **Rim** (70–100): the rim joins, on two and four, the dub snare; with Kick on **Drop**, on three, with the
  kick: the one drop (it stays there while the kick wanders to One or Half). The shaker keeps growing through
  them all. Which of them rest
  (with the piece's looseness) and their feel are drawn once a phrase: the phrase plan (see
  [The arrangement](#6-the-arrangement)).
- **Vary:** the drums' trim on Form's Vary: how long the kick holds its shape and how far it wanders,
  the shaker's steps trading places, the clap now and then. 0 as Form's; Hold the kick kept (a section
  still brings its own) and the shaker's pattern kept (see [The pages](#8-the-pages)).
- **Pickup** (BLN-1): extra kicks at the ends of phrases, the push into the next downbeat, a switch. The four on
  the floor is never broken: these only add. **Off**; **Ghost**, a soft 16th kick (about 10 dB down) just before
  the downbeat after bars 4 and 8 of each 8-bar phrase; **Double**, the same plus an eighth-note double kick on the
  "and" of four in bar 8; **Rolling**, Double plus ghosts after bars 2 and 6 too. The ghosts barely duck the
  music, so the bass doesn't pump on them. None into a Break or in the Drop's build, none with Kick off Four, and
  the Pattern page's own kick lane plays as you wrote it. Saved with the piece.

Duck, how far each beat pushes the rest down, is the Arrangement page's KNOB 4 now (see [Controls](#3-controls)).
Swing is on the Key page (HOME, then HOME again).

**SEQ again: Kick**

![The Kick page: TIGHT, TUNE 0, LENGTH 0, PUNCH 0, RUMBLE 21](img/screen-kick.png "The Kick page")

- **Tune:** semitones from the key's note, −12 to +12.
- **Length:** how long the kick booms, −50 to +50 around the kit's.
- **Punch:** the kick's start pitch and its click, −50 to +50. Left of −50 is its **Soft** zone (the ring marks it,
  SOFT under the value): the kick doesn't hit at once any more, it swells in. The value is how long it takes, from
  1 ms (−51) to 40 ms (−90, the far left); the click is gone, and the pitch starts higher and falls more slowly as
  you go further left. This is the dub kick of Basic Channel's and Maurizio's records, round and "not snappy": their
  kick takes about 30 ms to reach its full level, BLN-1's otherwise about 4 ms. Try 20 ms (still a kick, the snap gone)
  to 30–40 ms (nearest the records), and Length a little down (−7 to −10) for the short, rounded "doom" of
  *Quadrant Dub*. A piece with Punch in its Soft zone is saved in
  format 42 (see [Older saves](#older-saves)).
- **Rumble:** dub techno's rumble: a dark, unpitched bed under the kick (around 30–80 Hz, mono), the
  kick's tail held over the beat, ducked by each kick and swelling before the next; none at 0, deeper
  and longer as it rises (Klettern's 40, Hart's 50, Frost's 70). The Berlin presets that use it sit between 40 and 70; 100
  is heavy, for when you want it.

**SEQ a third time: Hats**

![The Hats page: HATS 3/4, LEVEL, TONE, LENGTH, ROLL Rolling](img/screen-hats.png "The Hats page")

- **Level:** the shaker and the open hat against the kick: at 50, as the pieces have them; about
  12 dB down at 0 and 12 dB up at 100. The same as the Hats strip's Level (white 5 held on the
  Arrangement page); the kick's is the Kick strip's (white 4). The drums' level (OCT− / OCT+ on the
  Drums pages) moves the kick, the hats, the rim and the clap together.
- **Tone:** how dark or bright the hats are, around the piece's own colour (−50 to +50).
- **Length:** how long the shaker and the open hat ring, from about half the kit's to twice.
- **Roll** (BLN-1): a low tom rolling under the kick, a switch. It's the rim's voice playing the Deep kit's tok,
  tuned to the key two octaves above the kick's note (about 150 to 220 Hz), so the sub stays the kick's and the
  bass's while the tom gives the groove a rolling, bassline feel. **Off** (the rim alone, on two and four);
  **Sparse**, the 16th before each beat; **Rolling**, the "and" and the "a" of every beat (the "a" a tone lower),
  galloping; **Poly**, every third 16th from the phrase's start (3 against 4), skipping the beats, every other one
  a fourth lower. It plays while the kick plays (a Break takes it out with it), through the
  Hats strip (its Filter and sends shape it too). The rim keeps its two and four. Not when the Pattern page's
  Play is on your own bars: there your lanes play. Saved with the piece.

**The Pattern page** (SEQ a fourth time, after the Hats page): the drums' five lanes,
sixteen steps each, to write yourself, in up to four bars.

| | |
|---|---|
| KNOB 1 · Lane | Kick, Shaker, Open (hat), Rim, Clap |
| White keys 1–16 | the lane's sixteen steps: a short tap turns its step on or off, when the key is let go (lit when on) |
| A white key **held** | the four knobs are that step's own (below), until it's let go; a hold never turns the step on or off |
| A black key held + a white key | that step accented (on, and drawn taller) |
| KNOB 2 · Accent | how much quieter the unaccented steps are, 0 to 100 |
| KNOB 3 · Chance | how likely the lane's steps are to play, 0 to 100%: loose, breathing hats (the clap starts at 5%: rare, as it shines) |
| KNOB 4 · Play | Auto (the patterns generated from Density and Hits), or yours: **1 bar**, **2 bars** or **4 bars** |
| OCT− / OCT+ | (2 or 4 bars) the **bar** shown and edited, the one before or after: "BAR 2/4" in the header |
| OCT− and OCT+ together | the bar shown **copied** into the next one, which then shows |
| ALGORITHM | the lane's **sound**: any of the five kits' (Tight, Deep, Punch, Soft, Dusty) |

The first step you change takes the pattern over from what Auto was playing, and switches Play to
1 bar. The arrangement still takes lanes out over yours (a Break, the second half of a fill,
the Arrangement page's mutes), and Swing still delays the off sixteenths. Your patterns play as written, each
step by its lane's Chance: the kick's shapes, the phrase plan's B bars and the hats' feel are
Auto's (the bass still plays its plan). The patterns are kept with the piece.

**Bars.** (BLN-1) Turn Play to 2 or 4 bars for a longer pattern. A new bar starts as a copy of the
ones before it (bar 2 of bar 1; going from 2 to 4 bars, bars 3 and 4 of bars 1 and 2), so the
drums play on as they were until you change it; a bar that already has steps is kept. OCT− and
OCT+ page through the bars: the header shows **BAR 2/4**, the white keys light that bar's steps,
and the playing column shows only while the bar you see is the one playing. Both OCTs together copy
the bar you see into the next one, a quick way to write a variation: copy, then change a step or
two. The bars follow the phrase: 2 bars play 1-2-1-2, and 4 bars play 1-2-3-4 twice in each
8-bar phrase, so your bar 4 lands on the phrase's B bars (4 and 8), where Auto puts its variations.
Each step's own knobs (Accent, Pitch, Chance, Sound) are shared by all the bars: only the steps'
on and off are per bar. Turning Play back to fewer bars keeps the others for later. On the
Pattern page OCT no longer sets the drums' level (the Drums, Kick and Hats pages still do); with
1 bar or Auto it says "1 BAR: turn Play to 2 or 4 bars".

**A step's own knobs.** Hold a step's white key: after a moment (or at once, if you turn a knob),
the page frames that step and the four knobs become its own, as a part's white key held on the
Arrangement page gives that part's strip. Let go, and they are the lane's again. While it's held:

| | |
|---|---|
| KNOB 1 · Accent | this step accented, or not (the same as a black key held + its white key) |
| KNOB 2 · Pitch | this step's pitch, −12 to +12 semitones (0 in the middle, with a notch) |
| KNOB 3 · Chance | how likely this step is to play: **Lane** (the lane's Chance), or 10, 25, 33, 50, 66, 75 or 100% |
| KNOB 4 · Sound | this hit's sound: **Lane** (the lane's sound), or a kit's: Tight, Deep, Punch, Soft, Dusty |

A key held isn't a tap: once its knobs are the step's own (a third of a second, or a knob
turned), letting go leaves the step as it is, on or off, as a part's strip on the Arrangement
page never mutes it. A knob turned on a step that is off turns it on. Only a short tap (let go
before the step's knobs show, no knob turned) turns a step on or off, on its key's release.

The pitch moves the whole hit: the kick's note (its Tune on the Kick page still moves them all),
the hats' metal and their filter together, the rim's tones and its noise, the clap's band. A step with its
own pitch is drawn a little higher or lower (higher for up), so the walk shows; one with its own
sound has a tick under it; one that plays only sometimes (under 50%) is drawn as a ring. For
example, a tuned kick that walks down a tone and back, `x.x.|x...|x.x.|x...`: steps 1, 3, 9 and
11 at 0, steps 5 and 13 held and taken to −2 on KNOB 2 (Pitch). The per-step pitch, chance and
sound play when Play is 1, 2 or 4 bars; Auto plays its own patterns, plain.

**The lane's sound.** On this page, ALGORITHM changes the lane on KNOB 1 alone: the shaker
Dusty while the kick stays Deep, say (the big ring shows it, "Shaker: Dusty"; the knobs' title
bar shows the lane's). It plays in Auto too. On the Drums pages, ALGORITHM still picks the whole
kit, and every lane takes it again. Each kit has its own kick, hats, rim and clap (see [The
voices](#the-voices)): on the rim lane, Tight is a dry wood crack and Dusty a noisy crack like a
shaker's; Deep and Soft are lower, rounder toks.

### FX: Dub

![The Dub page: ECHO 55, ECHO TIME 1/8., FEEDBACK 6.3 s, REVERB 35](img/screen-space.png "The Dub page")

The echo and the plate, dub's own instrument (the Space page until 1.4.0).

- **Echo:** how much goes to the echo.
- **Echo time:** the tape loop's length: an eighth, a dotted eighth, a quarter, a dotted quarter, a
  half or one bar. The second head, heard while a throw rings, repeats at three quarters of it, or
  with Drift up, wherever it has slid to.
- **Feedback:** how long the repeats go on, shown as the time they take to die away (to −60 dB):
  1.5 s to 15 s. The loop's gain follows the echo time, so a long echo fades as soon as a short
  one. Throws, the Arrangement page's Echo key still push it further; past 100% the soft clip
  holds it, and the echo swells and smears on itself. While resting it's kept under 90%, so the
  tails always die out.
- **Reverb:** how much goes to the plate.

### FX again: Echo

![The Echo page: BLUR 25, TONE 50, SIZE 55, CLOUD 30](img/screen-echo.png "The Echo page")

FX on the Dub page opens the Echo page (FX blinks while you're here); FX again goes back. The
space's colour, the echo's and the plate's, together. The four are 0 to 100; 50 is the echo as the
pieces have it.

- **Blur:** how much each repeat dissolves: at 0, clean copies; at 50, each a little softer and
  more smeared than the last; at 100, a wash.
- **Tone:** what goes into the echo, darker or brighter: a low-pass at about 2 kHz at 50, an octave
  down for every 25 under it (about 500 Hz at 0), and up to about 5 kHz at 100 (an octave and a third
  over the top half, every step heard).
- **Size:** how long the plate rings.
- **Cloud:** how much of the reverb goes through the granular cloud: at 0 the plate alone, at the
  top a thick wash of grains. (On the Pings page until 1.4.0's space pages.)

The echo's **Width**, how far the repeats spread to the sides, is the Arrangement page's KNOB 1 since 1.4.0's
space pages (SEL).

### GLO: Set

![The Set page: HAUPTRAUM at the top; a row a song with its number, name, chord, mode and BPM, Klettern Am Set 128 to Hart Am Set 142; Raster lit (playing), an arrow at Stahl (next), 7 and 8 dimmed (past the set's end); SET 2/2; MODE Set, TRANSITION Mix 16, STORE Set 1, LOAD 2 sets (both grey: it is playing)](img/screen-set.png "The Set page")

The set you're playing, its songs, and what each one does at its end (see
[Songs](#songs-an-intro-the-main-an-outro)). GLO again: the Setup page (below).

**PRESETS** picks the song here, **ALGORITHM** sets the lit song's tempo. While playing, the arrow moves to the song
picked and its name turns orange; it comes in 3 seconds after your last click, with no mix ([Changing piece while playing](#changing-piece-while-playing-bln-1)).

At the top, the loaded set's name ([Sets](#sets)), **HAUPTRAUM**; before any set was loaded, **THE PIECES**. Under it,
one row a song, all you need of it at a glance:

- its number and its **name** (a long one is cut at the edge of its column);
- its **chord**, as on HOME: the first one, or the scale's home chord if the song walks through chords;
- its **Mode**: Endless, Song or Set;
- its **tempo**, in BPM. While a faster tempo is carried on into a slower song, both: its own, then the one heard.

The song playing (or chosen, resting) is lit, with an arrow at the one that comes next, if this one goes on to another.
The pieces after a set's last (a set of five: 6 to 8, which the set doesn't reach) are dimmed. The song's shape is on
the [Song page](#home-again-song) (HOME again). The screen reader says the page so: "Set page, Hauptraum, playing 2 of
6, Raster, next Stahl", then the knobs.

- **Mode** (KNOB 1): the lit song's own, the others keep theirs. **Endless** (it starts full and plays until you call
  its outro with HOME held + PLAY, then the next piece), **Song** (PLAY: an intro, the main,
  an outro, then silence, PLAY off), **Set** (the same, then the next piece from its intro, to the
  last). Turned to Song or Set while playing, the song starts at once from its main (the section word
  as ever, the song's line along the header, the outro after Main's bars); PLAY again starts it from
  its intro. Turned to Endless, at once (the song let go, playing on).
- **Transition** (KNOB 2): how a set goes from one piece to the next: **LP** (each song ends, a
  pause, then the next), **Segue** (the next song from the bar after the outro, as from its intro's
  second phrase, the echo held under it) or **Mix** (the tempo glides to the next piece's over the last phrase; its pulse on the
  downbeat under the old echo). See [Songs](#songs-an-intro-the-main-an-outro). The same for every
  piece, and live in every Mode: a song on Song has no use for it, the next may.
- **Store** (KNOB 3, 1.5.0): your pieces as they are now kept as a stored set ([Sets](#sets)), from the FM-1 itself,
  no computer needed. At rest it shows the set it would store into, **Set 3**, and the eight set numbers as dots (the
  stored ones lit, that one marked): the set you loaded, if it is still stored (load a set, change it, and Store keeps
  your changes in it), else the first empty set. Turn it: the first click shows that set, each click after it the next
  number, used or empty (1 to 8; it stops at the ends), the big ring showing the number and what is there (*empty*, or
  *replaces Night Set*). Let it rest on one for a little over a second, as Load, and the FM-1 saves your pieces (as GLO
  held does), writes them as a set and asks **STORE SET 3?** with the set's name and how many pieces (and *replaces
  Night Set* when that set is used): **GLO** yes, any other button, key or knob no, 30 seconds no. Then **STORED**, or
  **NOT STORED**, on the whole screen, as for a set sent from the computer.
  - **What is stored:** with a set loaded, its pieces (a set of five: pieces 1 to 5) under its name; with none loaded,
    all eight pieces, named **SET 3** (after its number). The pieces keep their names and their Modes. The set takes your
    Transition, sirens' knobs and Tune as they are now; MIDI, Lights and Values stay yours, as with any set.
  - Once stored, that set is the loaded set: its name is on the page's line, and Store offers it next time. It isn't
    loaded again (the pieces already are that set), so the FM-1 doesn't ask **LOAD IT NOW?**.
  - Only while **stopped** (writing to the memory interrupts the sound): while the music plays Store is grey, and a turn
    says **STOP FIRST** and asks nothing. If the memory fails, it says **FLASH ERROR** and nothing is stored (the set
    there stays as it was). The screen reader says the set as it turns ("Store, set 3, replaces Night Set"), then the
    question.
- **Load** (KNOB 4, 1.5.0): a set stored on the FM-1 ([Sets](#sets)) loaded from the FM-1 itself, no computer
  needed. At rest it shows how many sets are stored (**3 sets**, or **None**) and the eight set numbers as dots, the
  stored ones lit. Turn it: a click a stored set (the empty numbers skipped; it stops at the first and the last), the
  big ring showing the set's number, with its name and pieces under it ("Echospace 12, 5 pieces"). Let it rest on one
  for a little over a second (1.2 s, the ring's own time) and the FM-1 asks **LOAD SET 3?** with its name, the same
  question as a load from the Sets page: **GLO** yes, any other button, key or knob no, 30 seconds no. Yes loads it as
  the Sets page's Load does (its pieces into your pieces, its first playing, saved), and the list above shows them.
  Only while **stopped**, as from the computer: while the music plays Load is grey, and a turn says **STOP FIRST** and
  asks nothing. With no set stored, a turn says **NO SETS STORED**. The screen reader says the set as it turns ("Load,
  set 3, Echospace 12"), then the question. (Values, KNOB 4 here until 1.5.0, is on Setup now.)

### GLO again: Setup

![The Setup page: CLOCK, the clock's registers, BUILD, PEAK and MEAN over the picture; CPU at the header's right; TUNE 0, MIDI OUT On, LIGHTS On, VALUES Peek](img/screen-setup.png "The Setup page")

What holds for every piece and the whole machine (the root is the piece's: on the Key page). GLO
again goes back to the Set page (above).

- **Tune:** fine tuning, ±50 cents.
- **MIDI** (KNOB 2; BLN-1, it was MIDI out): **Sync** follows a MIDI clock coming in, **Sync+Out** (the
  default) follows one and sends notes and clock out over USB, **Off** does neither, **Out** sends but ignores a
  clock coming in. See [Sync with a DJ mixer or a laptop](#sync-with-a-dj-mixer-or-a-laptop).
- **Pages** (KNOB 3, BLN-1): **Basic** (the default) or **All**: which pages the buttons step through (see
  [Pages: Basic and All](#pages-basic-and-all)). The same for every piece, saved.
- **Lights** (ALGORITHM on this page, BLN-1; KNOB 3 until then): On: the keys light the scale, and the unlit
  buttons glow dimly so they can be read on the black FM-1. Keys: the key lights only. Off.
- **Values** (KNOB 4, 1.4.0; the Set page's until 1.5.0): **Peek** (a knob's number shown a moment as its page opens,
  then only its ring; the number in the big ring while it turns) or **Always** (the numbers inside the rings). The same
  for every piece, saved.

To save all eight pieces now, hold GLO for half a second (Setup's KNOB 4 was **Save** until 1.5.0); the small disk at
the header's right shows there are unsaved changes.

On this page the header's right shows the machine. **CPU 35/61** is how much of
the FM-1's time the sound takes: 35% now (smoothed), and 61% at the heaviest moment of the last
two seconds. Under 100% the sound never breaks up; if it ever did, a **!** and a count of the
dropouts would follow. When a moment runs heavy (past 75%), BLN-1 sheds for half a second what is
least heard: the quietest tails of the stabs and the pings, the cloud's new grains, the noise's new
hits and the width, eased back as the load falls, so a crowded moment doesn't break
up. Then, next to the battery icon, a rough charge in % (**67%**), or **USB**
when a computer powers (and charges) the FM-1.

Over the middle of the screen, on a dark panel, the machine in figures (1.4.0, for reporting a problem):

- **CLOCK:** the CPU's clock, in MHz when the chip can measure it; else read from its registers,
  **360 MHz (stock)** if they are M-VAVE's, **OTHER** if not. Under it, the three registers in hex.
- **BUILD:** which build is running.
- **PEAK** and **MEAN:** the sound's time a block, in milliseconds (a block is about 5.8 ms): the
  heaviest block of the last two seconds and the window's mean, each its total and then its four
  biggest stages (STB the stabs, BAS the bass, PNG the pings, DRM the drums, NOI the noise, RMB the
  rumble, WID the widening, FX the effects, MIX the echo, the cloud, the plate and the master; DRN,
  CTL, FAD and EVT the engine's own work: its commands, its slow controls, the faders and LFOs, the
  steps' events).

---

### SEL again: Play (BLN-1)

On the Arrangement page, press **SEL** again: the **Play page**. The FM-1's keys become a **synth**: they
play the chord's four voices, F3 to G5, with your own sound. Up to four notes sound at once, sharing one envelope
and one filter (a **paraphonic** synth, as the classic polysynths' cheaper cousins); a single key gets all four
voices in unison, a fat lead; two keys, two voices each. Each new key strikes again, and its **envelope** (Play 3)
shapes it: it rises for the Attack, falls for the Decay to the Sustain level, stays there while held, and rings out
for the Release once you let go.

![The Play page on Raster, three keys held: PLAY and "the keys play the synth" at the top, the chord Gm over the spectrum; VOICE Saws, CUTOFF 60, DRIVE Off, CRUSH Off](img/screen-play.png "The Play page")

**The chord.** As the Play page opens the synth, the piece's own chord is **muted**, so you play alone over the
pings, the bass, the drums and the noise. The synth has its own set of voices, so the chord can play too: on the
Arrangement page tap **white 1** (the chord's key) and it comes back, both playing (the synth keeps going there
while its loop plays). When the synth turns off, the chord is unmuted again, as it was.

| Knob | | Play page |
|---|---|---|
| 1 | **Voice** | the chord's voices: Saws, Keys, Organ, Pad, Bell, Tonewheel, Noise |
| 2 | **Cutoff** | the filter, dark (110 Hz) to bright (5 kHz); each strike opens it a little (the piece's Env) |
| 3 | **Drive** | clean, to an overdriven growl (the chord's soft clip, pushed up to 16 times harder) |
| 4 | **Crush** | clean, to a bitcrushed lo-fi (the rate down to 690 Hz, the levels to eight) |
| ALGORITHM | **Reso** | the filter's resonance (30 to start) |
| PRESETS | **Level** | the synth against the rest of the music (60 to start; 0 silent, 100 about 9 dB louder). |

Press **SEL** once more: **Play 2**. The keys still play the synth.

![Play 2 on Raster with a loop going: the row of steps under the header, the notes recorded lit, the step playing marked; FILTER Low-pass, ENV, SYNC Off, LOOP 2 bars](img/screen-play2.png "Play 2, a loop playing")

| Knob | | Play 2 |
|---|---|---|
| 1 | **Filter** | the filter's kind: **Low-pass** (as the chord's), **Band-pass** (thin, nasal), **High-pass** (the lows gone), **Notch** (a hollow at Cutoff) |
| 2 | **Env** | how far each strike opens the filter, 0 to 5 octaves (50 to start: 2.5); the filter closes again with the Decay |
| 3 | **Sync** | **Off**: a note sounds the moment you press it. **1/16**, **8th**, **Beat**: it waits for the groove's next step of that size, so it always lands in time; let go before then and it still sounds, a short note on that step |
| 4 | **Loop** | the loop's length: 1, 2 or 4 bars |
| ALGORITHM, PRESETS | **Reso**, **Level** | as on the Play page |

Press **SEL** once more: **Play 3**, the envelope.

![Play 3 on Raster: ATTACK 5 ms, DECAY 0.30, SUSTAIN 70, RELEASE 0.41](img/screen-play3.png "Play 3, the envelope")

| Knob | | Play 3 |
|---|---|---|
| 1 | **Attack** | how fast a note rises: 1 ms (a click-free snap) to 2 s (a slow swell); 5 ms to start |
| 2 | **Decay** | how fast it then falls to the Sustain level: 10 ms to 4 s; 0.3 s to start |
| 3 | **Sustain** | the level a held note keeps, 0 (a pluck: it dies away while held) to 100 (as struck); 70 to start |
| 4 | **Release** | how long it rings once all keys are let go: 10 ms to 4 s; 0.4 s to start |
| ALGORITHM, PRESETS | **Reso**, **Level** | as on the Play page |

**The loop (REC on a Play page).** Tap **REC**: the loop is armed (REC blinking fast) and records what you
play from the next bar, for the loop's length (REC lit, the screen's row of steps red). Then it plays it back,
round and round (REC blinking slowly, the step playing lit on the screen), while you play on top. Tap REC while
it loops: one more pass is recorded on top. Tap REC while it records: it stops there and loops. **Hold REC for a
second: the loop is cleared** and its notes stop. The loop keeps playing when you leave the Play pages (the
chord still muted until you bring it back with white 1); come back to clear it. Up to 96 notes and releases; MIDI
channel 2's notes record too. Off the Play pages REC is dub hold, as ever.

**Tidied as it loops.** When a pass has been recorded, before it plays back, its notes are put in time: each one
moves to the nearest step of the groove (Sync's size: 1/16 with Sync Off or 1/16, else the 8th or the beat), its
length is rounded to that step too (at least one), the same note struck twice on one step is kept once, and a
note is cut where the same note starts again. So a loop played a little early or late still sounds tight.

- **OCT− / OCT+**: the keyboard an octave down or up (two each way; a key held keeps its note). **Both
  together**, let go within a second: the synth muted, or back (its Level kept). The Arrangement page's
  **SYN** row shows the synth's level as it plays, dark while it's muted; there **white 2** mutes it, and held has its
  Level, Cutoff, Drive and Crush; the chord's black key **twice**, quickly, throws it into the echo.
- The keys of the chord playing now are lit (Cm7: every C, Eb, G and Bb), and the lights follow the chord as it
  changes: play those and it always fits. A key you hold goes dark.
- **SEL** on Play 3: back to the Arrangement page. Any page's button leaves them too.
- **MIDI channel 2** plays the same synth on any page (see [MIDI](#9-midi)).
- Its settings and the loop are for playing: kept as the pieces change, not saved (they start as Saws, Cutoff 60,
  Reso 30, no Drive or Crush, Level 60, Low-pass, Env 50, Sync Off, Loop 2 bars, Attack 5 ms, Decay 0.3 s,
  Sustain 70, Release 0.4 s, octave 0 at each power-on; the loop empty).

## 9. MIDI

MIDI comes in over USB and the TRS jack, and goes out over USB.

- **In, any channel: clock, Start, Stop, Continue, Song Position:** BLN-1 follows them (Setup's MIDI on Sync or
  Sync+Out): see [Sync with a DJ mixer or a laptop](#sync-with-a-dj-mixer-or-a-laptop).

- **In, channel 1:** a note adds or removes its note from the scale, like a key.
- **In, channel 2:** notes play the synth, the [Play page](#sel-again-play-bln-1)'s, on any page: a keyboard or a
  laptop plays it over the groove, beside the piece's own chord (only a Play page mutes the chord). Four seconds
  after the last note is let go, it turns off.
- **In, channel 1, CC:** a controller's knobs and faders turn BLN-1's (the table below), the
  whole 0–127 over the knob's range: a centred knob (the Filter, Reso, Cutoff, Wet, Energy) is at its
  middle at 64. The knob shows large, as when you turn it. The FM-1's USB is a device, like the
  controller's, so a USB controller reaches it through a computer (or a USB MIDI host box), or by
  the TRS jack.

| CC | Knob |
|---|---|
| 1 | Filter (SELECT's DJ filter) |
| 20–23 | The layers' levels: Chord, Pings, Bass, Drums |
| 24 | Kick level (its channel strip) |
| 25 | Hats Level (the Hats page) |
| 26 | Noise level (its channel strip) |
| 27, 28 | Wet (the Arrangement page), Energy (the Form page) |
| 29 | Duck (the Arrangement page) |
| 30–32 | The master EQ: Low, Mid, High (white 8 held; 0 Kill, 64 flat) |
| 33–35 | The kick's moves: Pickup (the Drums page), Roll (the Hats page), Shape (the Arrangement page) |
| 71–74 | The chord: Reso, Decay, Attack, Cutoff (Reso and Cutoff on the Chord filter page, Decay and Attack on the Chord voice page) |
| 91–94 | The Dub page: Reverb, Echo, Feedback, Echo time |
| 95 | Cloud (the Echo page) |
| 102 | Density (the Pings page) |
| 103 | Vary (the Form page) |
| 104 | Hits (the Drums page) |
| 105 | Swing (the Key page) |
| 106 | Size (the Echo page) |

Wet, Energy and the master EQ are for playing, as on the panel: they are not saved. The others, the Filter
among them (since 1.6.0), are the piece's, saved with SAVE.

### Sync with a DJ mixer or a laptop

BLN-1 plays in time with whatever sends it a MIDI clock: a DJ mixer with a MIDI OUT that sends clock (on many, a
MIDI START/STOP button or a setting turns it on: see the mixer's manual), DJ software or a DAW on a laptop
(Traktor, Ableton Live and the like), a drum machine. Setup's **MIDI** has to be on Sync or Sync+Out (the default).

- **Connect it:** a mixer's 5-pin MIDI OUT goes to the FM-1's TRS jack through a 5-pin-to-TRS adapter. Adapters
  come in two kinds, Type A and Type B: if the header never shows EXT, try the other kind. A laptop connects by USB.
  A mixer's own USB port is for a computer, so it can't drive the FM-1 directly.
- **The tempo:** BLN-1 measures the clock's tempo to a tenth of a BPM (the Key page shows it, as **128.4 EXT**;
  the header shows **EXT**) and follows the DJ's pitch fader as it moves. The echo's time, Swing and the rest
  follow it too.
- **The beat:** BLN-1's own clock is locked to the incoming one, so the kick sits on the other track's beat, not
  just at its tempo. Over the TRS jack and USB each clock tick is timed as it arrives, so a busy screen or a
  jittery USB clock doesn't push the kick around.
- **Start, Stop, Continue:** a Start plays the piece from the top on the clock's next tick (so press the mixer's
  MIDI START on a downbeat). A Stop stops it. When the sender says where it is (Song Position, as a DAW does when
  you start mid-song), BLN-1 waits for its next bar line, so the bars line up.
- **PLAY on the FM-1 while the clock runs:** once a Start or a Song Position has said where the bar begins, PLAY
  waits for the clock's next bar line (**PLAY · on the clock's bar**; PLAY again calls it off). With a clock that
  never said, it starts on the next tick.
- **The clock gone** (the cable out, the mixer's MIDI off): after about half a second BLN-1 plays on by itself at
  the tempo it had, which becomes the Tempo.
- **Not wanted?** Setup's MIDI on **Off** or **Out**: a clock coming in is ignored.

### Screen reader

BLN-1 can tell a screen reader what its screen shows. Connect the FM-1 by USB, open the
[FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/) in Chrome or Edge, and click
Connect. It reads out the page you're on and its knobs, a knob's value as you turn it, the piece
and its key, the notes you add or take out, every message, and the chord each time it
moves. Press W to hear the whole screen again: the page, the piece, the chord, the section and its
bar, and the scale. The FM-1 says nothing until the page connects, so a DAW on the same cable
never sees it.

The word list (how the reader says what's written on the screen) is published with the
site, and the FM-1 tells the reader where to find it.

---

## 10. Saving

BLN-1 keeps all eight pieces in the FM-1's memory, each as you left it: the knobs, the scale, the
mode, the root, the tempo and the pings' octave, each piece's song and its Mode (Endless, Song, Set), plus Tune, MIDI,
Lights, a set's Transition, Values and the dub sirens' knobs.

- **By itself:** a few seconds after a change, but only while resting and once the stabs have
  died away. Writing to the memory interrupts the sound for a moment, so it never happens while
  the music plays. A small disk at the top right of the screen means there are unsaved changes.
- **GLO held** for half a second, then let go: saves now, playing or not ("SAVED"). (Setup's KNOB 4, **Save**, did
  the same until 1.5.0: it's Values now.)
- **Hold GLO** on for 3 s: the piece goes back to its recipe ("RESET"); from 1.2 s a card says KEEP HOLDING, and letting
  go before 3 s only saves. That isn't saved until the
  next save, so switching off before then brings your version back.

Lock, the Filter, Energy (the Form page's) and the Arrangement page's Wet aren't saved; its Spread and its Duck are the piece's, and are.

### Sets

(1.5.0) A **set** is a file of pieces to play together: one to eight of them, each whole (its sound as its author
left it, its name and its own Mode: Endless, Song or Set), with the set's name and its Transition, the sirens' knobs and Tune. MIDI,
Lights and Values stay yours. The FM-1 keeps **eight sets** besides your pieces, and a set's file (`.bln1`) can be kept
on a computer, sent to a friend or downloaded. Older files end in `.bln1`: they are the same files, and the
Sets page, the emulator and the tools still open them (rename one to `.bln1` if you like).

The FM-1 comes with two sets: the first time BLN-1 starts, it stores **Hauptraum** and **Morgengrauen** (two
of the Sets page's ready-made sets) into the first empty set numbers, usually sets 1 and 2 (the header says **2 SETS
ADDED**), so you can load one at once from the Set page's **Load**. A set already there is never replaced, and this
happens only once: a set you delete stays deleted (send it again from the Sets page if you want it back).

Sets go to and from the FM-1 on the **Sets page**, <https://ugobriasco.github.io/bln-1/sets/>, from Chrome or Edge
with the FM-1 connected by USB (the same cable as the installer; the browser asks to let the page use MIDI devices:
allow it). Press **Connect**: the page lists the pieces as they are now and the eight sets, with their names.

- **Back up everything:** the pieces as they are and every set, in one file (`bln1-backup-DATE.bln1`). It works while
  the music plays. Do it before installing another firmware: BLN-1's own updates keep the pieces and the sets, others
  may not. **Download** beside a set saves that set alone; beside *The pieces now*, the pieces as they are.
- **Send a set:** choose a `.bln1` file. The page shows what it holds first (its name, its pieces and what each was
  made from); a whole backup lets you pick one of its sets, or its pieces, which go as a set. Give it a name if you like
  (up to 12 letters, numbers and a few marks, as wide as the FM-1's header shows: the page says when one is too wide),
  pick the set it goes into, and **Send**.
- **Make a set:** a new set from the pieces you choose, with new names. Shape your pieces on the FM-1 and hold GLO to
  save them; then, on the page, add pieces from **The pieces now** (read from the FM-1), from any of its sets, from a
  ready-made set or from a `.bln1` file (a set, the pieces of a backup, or one of a whole backup's sets), as many
  sources as you like. Each piece has a row: tick the ones to put in (one to eight), put them in order with the ↑ and ↓
  buttons, and type each one's name; then name the set and choose its **Mode** (*Each song's own*, as the pieces have it,
  or one for them all) and its **Transition** (it starts as the first source's, and so do the sirens' knobs and Tune). The names are checked as you type, as in *Send a set*. Each
  piece goes whole, its sound as it is. Then **Download the set**, **Hear it in the emulator**, or **Send to the FM-1**:
  that fills *Send a set* with it, where you pick **Into** and press **Send**; the FM-1 asks **STORE SET 3?** as for any
  set. Files work without the FM-1 connected. (`tools/bln1_set.py make` does the same from files.)
- **Load** puts a set's pieces into your pieces: a set of five into pieces 1 to 5, the rest
  as they were, its first piece playing, and saves. A stored set can also be loaded from the FM-1 itself, with no
  computer: the Set page's KNOB 4, **Load** ([GLO](#glo-set)). The set ends at its last piece; a piece after it, chosen by hand, plays alone.
  The loaded set's name shows on the [Set page](#glo-set) (GLO), beside the page's name, with its pieces
  listed, and the screen reader says it.
- **Delete** removes a set from the FM-1 (here on the page only: the FM-1 itself has no Delete).
- **Store your pieces as a set from the FM-1:** the Set page's KNOB 3, **Store** ([GLO](#glo-set)), keeps
  the pieces as they are now as a stored set, no computer needed (a loaded set you changed goes back into its own
  number). To name a set or choose which pieces go into it, use the Sets page.
- **Restore everything:** choose a whole backup (the file *Back up everything* made). The page shows what it puts
  back first: each set it holds into its own number (replacing what is there now) and its pieces into your pieces;
  the sets the backup doesn't hold stay as they are. The FM-1 asks **once**, **RESTORE BACKUP?** with how many sets
  and the pieces; after GLO the page sends them one after another and the FM-1 keeps each as it comes, without asking
  again (only those sets, only once, and only while the page keeps sending: 10 seconds of silence, the music starting
  or Cancel ends it). The screen says **RESTORING**, **RESTORED SET 3**, **RESTORED THE PIECES**, then **RESTORE
  DONE** with how many were kept (or **NOT ALL CAME** if the page stopped sending), each for 3 seconds as below.
  If the FM-1's memory fails on one of them, the restore **stops there**: the screen says **RESTORE STOPPED**, which
  one failed and which sets were kept before it, and the page (and `bln1_set.py restore`) says the same and lists what
  was never sent. Nothing after it changes; try again, or restore those later. A restore brings back the backup's
  MIDI, Lights and Values with its pieces (they were the pieces' settings when the backup was made).

**The FM-1 asks first.** Before it keeps, loads or deletes a set, its whole screen asks, in big type: **STORE SET
3?**, **LOAD SET 3?**, **DELETE SET 3?** or **RESTORE BACKUP?**, the set's name and how many pieces (for a restore:
how many sets, and the pieces). **GLO** says yes; any other button, key or knob says no, and so does waiting 30 seconds
or starting the music. A thick bar at the bottom runs down the time left, the seconds beside it. The page shows the
same question while it waits ("Answer on the FM-1: GLO says yes") and what the FM-1 answered. A web page can never
change your pieces without you.

**The answer stays on the screen.** After you answer (or the time runs out), the whole screen shows what happened for 3
seconds: what was asked on top (**STORE SET 3**), the outcome big in the middle, the set's name under it.
**STORED**, **LOADED** and **RESTORING** in the page colour; **DELETED** in red; **NOT STORED**, **NOT LOADED**,
**NOT DELETED**, **NOT RESTORED** and **NOT DONE** (with why: *no answer in 30 s*, or *the music started*) in amber;
**FLASH ERROR** in red if the FM-1's memory failed. A set loaded whose save failed says **LOADED** with **NOT SAVED:
FLASH ERROR** under it (the pieces are loaded but not yet kept: hold GLO to save them). Any button, key or knob takes
the screen away sooner, and does nothing else (after the first moment, so the press or knob turn that answered
doesn't take it away at once). The screen reader says the outcome as before.

**Storing into the set loaded.** Loading a set copies its pieces into the pieces; storing a new version into that
same set changes the stored copy only, so the FM-1 still plays the old one. After its **STORED**, the FM-1 asks
**LOAD IT NOW?** (the same question: **GLO** loads it, anything else leaves the pieces as they were). If the music
started meanwhile, it says **STORED** with *load it to hear it* instead. The page says so too.

Sending, loading and deleting need the FM-1 **stopped** (writing to its memory interrupts the sound): while it plays,
the page says *stop it first*. Listing, backing up and downloading work while it plays. A set made for a newer BLN-1
is refused ("update the FM-1 first"), and so is a damaged file; neither changes anything. While a set is coming in, a
save waits (**NOT SAVED YET**) and happens by itself afterwards.

**Ready-made sets.** The Sets page offers four sets to download or send, all BLN-1's own. **Hauptraum**
(the main room at peak time: Klettern, Raster, Stahl, Rost, Tresor, Hart, climbing from 128 to 142 BPM) and
**Morgengrauen** (the closing hours into the morning: Floss, Spaeti, Frost, Dunkel, Ufer, from 124 up to 130 BPM)
are in Set mode with Transition **Mix 16**: press PLAY and each plays itself, about 40 and 35 minutes, every outro
mixed into the next song over 16 bars while the tempo glides; the FM-1 comes with both (above). **Berlin 1** is the
eight Berlin presets a new FM-1 has in its slots (load it to get them back), and **Berlin 2** the other four (Frost,
Dunkel, Spaeti, Rost; see [The Berlin presets](#the-berlin-presets-bln-1)).

A set can be heard first in the [emulator](https://ugobriasco.github.io/bln-1/emu/): *Hear a set*, under the FM-1,
loads a `.bln1` file, or one of the ready-made sets, into its pieces the same way. For the command line, `tools/bln1_set.py` does the same as the page
(`list`, `backup [--all]`, `read`, `send`, `load`, `delete`, `restore`, `make`): see
the source's `docs/TOOLS.md` for each command, with examples. The Sets page is also in Japanese
(日本語, at its top right), as the installer is.

### Older saves

**From 1.5.0 to 1.6.0.** Everything 1.5.0 saved loads as it was, and so does every set made for it (the ready-made
ones, the two the FM-1 comes with, yours): every drum lane on the piece's kit, no step pitched, the DJ filter Off, no
glide, so each piece sounds as it did (but for what 1.6.0 changed for every piece: each kit's own rim and clap, the
dry in the middle and the echo spreading to the sides). 1.6.0 adds new settings and new choices on old knobs, and
saves a piece that uses one in a newer format, the newest it needs:

| Format | What a piece uses for it |
|---|---|
| 38 | a drum lane's own sound, or a step's own pitch, chance or sound (the Pattern page) |
| 47 | (BLN-1) a drum pattern of 2 or 4 bars (the Pattern page's Play) |
| 39 | the DJ filter set (SELECT), now the piece's own |
| 40 | the Bass page's **Quadrant** groove; the Chord page's figures (Density's **Quadrant** and **Loop**); the Noise LFO's **Pan** or its Rates **1/2** and **1/4** |
| 41 | any glide knob turned (the Chord glide and the Noise glide pages: Target, Amount, Direction, Span or Period off its first value) |
| 42 | the Kick page's Punch in its **Soft** zone (left of −50) |
| 43 | the Chord page's **Skank** figure; the Bass page's **Steppers**, **Nile**, **Zion** or **Satta**; a Tempo over 140; the Drums page's Kick on **Drop** |
| 44 | (BLN-1) the Drop page's descent off its defaults |
| 45 | (BLN-1) a ping voice of BLN-1's: **Metal**, **Thud**, **Bounce** or **Hollow** (the Berlin presets use them) |
| 46 | (BLN-1) the kick's moves: **Pickup**, **Roll**, **Shape**. BLN-1 writes 46 always, since its presets have them on (an older save's piece takes its preset's moves when it is loaded) |

A save, a backup or a set in which no piece uses any of them is written exactly as 1.5.0 writes it (format 37), so
1.5.0 reads it. One in which a piece uses one is written in that format, and 1.5.0 refuses it whole, never
half-read: a file says "made for a newer DUB-1"; the Sets page and `bln1_set.py` say so before sending it to an FM-1
on 1.5.0; on the FM-1 under 1.5.0, such a stored set is listed but doesn't load (LOAD SET n?: NOT LOADED, made by a
newer DUB-1). **Going back to 1.5.0** after saving such a piece: 1.5.0 takes the newest save it can still read (an
older one, if the FM-1's memory still holds it), else it starts with the eight recipes. So back up on the Sets page
before you go back, and keep the backup: 1.6.0 reads it whole. The Sets page's *Make a set* takes pieces of 1.5.0's
files and 1.6.0's together; the set is written in the newest of their formats. Pieces saved by the 1.6.0 test
builds (1.5.1-beta1 to beta9) load with their settings as they were. Format 43 adds values only: nothing a piece
already had moves (the Kick knob's Drop has a value of its own, so the old shapes keep theirs), and a piece saved
in 42 or older plays as it did.

**From 1.4.x to 1.5.0.** 1.5.0 keeps the pieces in a new way, beside the sets (format 37). At its first start it
reads the pieces 1.4.x saved, every one as it was (a 1.4.3 or 1.4.4 save as it is, an older one converted as
below), and keeps them from then on; the FM-1 then stores its two sets (see [Sets](#sets)). It never writes over
1.4.x's own save. **Going back to 1.4.x** (installing its `.fwsc`): it finds the pieces as they were when you
updated, not what you changed under 1.5.0, and it doesn't know the sets: they stay in the FM-1's memory, unseen, and
are there again when you install 1.5.0 again. If you saved under 1.4.x meanwhile, 1.5.0 takes that save at its next
start (your 1.4.x changes win; what you changed under 1.5.0 before going back is replaced); if you didn't, it keeps
its own. A backup from the Sets page keeps everything either way.

Projects saved by an older DUB-1, since 1.0.0 (formats 8 to 36; 1.4.3 and 1.4.4 save format 36), are read and converted. **A piece you never changed takes its
new recipe**, so it sounds as this version tunes it: BLN-1 recognises it by comparing it with that
piece's recipes as they have been since 1.0.0, and with its scale. **A piece you changed keeps what
you set**, and the values that are new (the chord's Wet, the kick's Density, the echo's Blur, Tone
and Width, the noise's Decay, Width, Plate and Echo, the hats' length) come from its recipe. A
value saved past a knob's range as it is now (the chord's Attack, the pings' Bend and the FM
pages' Feedback are 0–100 from the voice's own now; the FM pages' Mod dec is now the LFO) is
brought to that range's nearest end, the rest kept. From 1.4.0, the LFOs' Rates, Waves and
Drifts come from the recipe (a 1.4.0 test build's Rate on Drift becomes the Drift knob, the wave off);
the pings' and the bass's LFO values are kept but do nothing. From 1.4.0's Chord pages (format 21),
the chord's Vary trim is 0 (it followed Evolve alone then) and its LFO's Destination comes from the
recipe (Cutoff: as it played before), and the Form page's Drift is the Chord page's Change, the same value
kept. From 1.4.0's layers' pages (format 22), the pings', the bass's, the drums' and the noise's Vary
trims are 0 (as Evolve alone turned them then), and a chord Cutoff you had set (then a 0–100 knob) is kept as the new knob's offset from
the piece's own (as far as the knob goes, ±50). From 1.4.0's layers' pages (format 22), the channel
strips' sends and Low cuts come from the recipe (the sends 50, as they sent before; the bass's Echo
0; the Low cuts off), and the noise's Width, Plate and Echo (the Noise space page's) are kept, now
on the Noise voice and the noise's strip. From 1.4.0's channel strips (format 23, the drums one strip),
the drums' strip is the Hats strip, its sends and Low cut kept, and the Kick strip comes in at its level
×1 with no sends, its Low cut the drums' (as it sounded: that one cut the kick too). From 1.4.0's six
strips (format 24), the noise LFO's Destination comes from the recipe (Filter, as it played before);
the Cloud and the Width are kept, on their new pages. From 1.4.0's noise LFO Destination (format 25),
each piece's song comes from its recipe (Intro 32, Main 160, Outro 32 bars, its Kind), and the Mode is
Endless, as it played before. From 1.4.0's song structure (format 26), each piece's Mixer comes from its
recipe. From 1.4.0's dub mixer (format 27), each strip's Low cut (0–100, a high-pass) becomes its
Filter's high-pass at the same cutoff, as near as a step goes (a Low cut of 100, about 600 Hz, is +36);
the tempo and the scales keep their values (the new range only reaches further). From the variety plan's step 1 (format 29) and before, each piece's LFOs' Depth and Drift and its
Mixer become the Form page's Drift and the LFO pages' Drifts, and each LFO's Wave the share its Depth and Drift gave
the wave (0 where its wave was off), as near as they sounded, and the throws are set at the chord's Vary as it was.

From the variety plan's step 2 (format 30), Motion becomes the arrangement alone and takes the Mixer's
moves, as near as they played: an old Motion up to 40 (Full only then) becomes 0.4 times its Mixer, at most
39 (the moves as often as the Mixer made them; a Mixer of 0, Motion 0); 41 to 70 becomes 47 to 69 (the
Sections as often); 71 to 100 becomes 76 to 98 (the Breaks as often). The Mixer is kept, but nothing reads
it. From step 3 (format 31), the knobs whose steps did nothing are rescaled as near as they sounded: the
chord's Density becomes its count of stabs (1 to 6); Hits, the bass's Density and the noise's Density keep
the hits and notes they gave (the open hats and the rim too), the last now faded in; Drone's Gate keeps its
length; the hats' and the pings' Tone, the noise's Tone and Decay, the echo's Tone above 50 and the chord's
Attack keep their sound on their new ranges. From step 4 (format 32), a set's Transition is LP, as a set
played before. From the Transition (format 33), the four sirens' knobs start as the sirens sounded before
them (Wail's Rate 4 bars, and so on: the knobs as the sirens
sounded). From the sirens' knobs (format 34), Vary moves to its new scale (50 the classics'
middle: see [HOME: Form](#home-form)): a piece's Vary becomes the knob that gives the amount it had (the old
knob was the amount; its 8 is the new 50, its 40 the new 82), each trim the one that gives its layer the
amount it had (a layer that was still stays still, by Hold where a trim can't reach; a trim reaches ±50
steps, so a layer far from Form's Vary comes as near as that goes), Hold stays Hold; and a piece you changed
keeps the filter's sweep at its old pace (every 4 to 14 bars), on no knob. A piece you never changed takes
its new recipe with the new pace. To get a changed piece's whole new recipe, hold GLO for 1.5 s on it.
From the written notes (format 48), the Mode becomes each piece's own: every piece takes the one Mode the pieces or the
set had, so they play as before.
Projects saved by AMB-1 aren't read by BLN-1: the first start after installing it begins with the
eight recipes.

---

## 11. Troubleshooting

**Update mode:** hold OCT- and OCT+ together for five seconds. A countdown appears; let go
before it ends to cancel. (A quick press of both, let go within a second, is a layer's mute on its
page; holding them longer never mutes anything.)

**Calibration:** if a button or knob does the wrong thing, hold OCT- and OCT+ while you switch
the FM-1 on. The screen then asks you to press each button and turn each knob in turn.

**After a crash:** BLN-1 shows a red CRASH screen and restarts by itself a few seconds later. The
next start shows RESTARTED AFTER A CRASH and an address (PC ...) for a moment. If you report the
problem, include that address and what you were doing.

**Safe mode:** if BLN-1 crashes twice in a row while starting, it starts in SAFE MODE instead.
There's no sound, but USB works, so the installer can reach it: reinstall with
`tools/fm1_install.py`, or put the stock firmware back with M-UPGRADE. Press PLAY to try starting
BLN-1 normally again. If even safe mode fails twice, the FM-1 drops into the chip's own update
mode, and only the rescue below can reach it.


### Recovering an FM-1 that won't start

An FM-1 in the chip's own update mode shows a blank screen, and neither the installer nor M-VAVE's
updater can see it. (On USB it shows up as `WL80UBOOT1.00`, `4C4A:8057`.) An install cut off halfway
can leave it there: the half-written firmware fails to start, and after a few tries BLN-1's start-up
guard hands over to the chip's own update mode. Two ways back:

- **M-Flasher** ([github.com/jvitkauskas/m-flasher](https://github.com/jvitkauskas/m-flasher), Windows,
  macOS and Linux, third-party, at your own risk): its **FLASH FIRMWARE** writes a firmware file and keeps
  the bootloader. Write M-VAVE's FM-1 V15 file with it (linked from the installer page), then install
  BLN-1 again from there.
- **The rescue script**, below, on a Mac.

A script can put M-VAVE's firmware back, on a Mac, with the USB cable you already have.

Open Terminal in a checkout of the BLN-1 source and run:

```
bash tools/fm1_rescue.sh
```

1. If a window asks to install the command line developer tools, click Install. When it has
   finished, run the line again.
2. If it asks for a password, type your Mac password (nothing shows as you type) and press Return.
3. When it says it's waiting, plug the FM-1 in and switch it on. The script catches it, checks the
   chip, saves a backup of the FM-1's memory in the `fm1-rescue` folder in your home folder, and
   asks before it writes anything.
4. Type **yes** and press Return. Don't unplug anything until it says it's restarting the FM-1.
   The FM-1 then starts into its original firmware, and you can install BLN-1 again from there.

The script downloads its rescue tool from X0X's repository, M-VAVE's FM-1 V15 firmware and JieLi's
flash loader, and checks the firmware against a known fingerprint. It writes only the firmware
area of the memory, never the bootloader or the FM-1's own settings, and checks everything it
writes. Running it again is always safe. If the FM-1 never shows up at all, Felucca's
[FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter) (a small RP2040 board wired
to the USB lines) can still reach it.

---

## 12. Parameters

The defaults are the base recipe every preset starts from; each preset has its own values (the
[Presets cheat sheet](https://ugobriasco.github.io/bln-1/cheatsheets/pieces.html) has each one's).

| Page | Value | Range | Default |
|---|---|---|---|
| Form | Energy | −100 – 0 – +100 (for playing, not saved) | 0 |
| Form | Vary | 0–100 (0 the loop held – 50 the classics' – 100 restless; continuous) | 50 |
| Form | Motion | 0–100 in three zones (Breathes 0–39, Sections 40–69, Breaks 70–100) | 12 |
| Form | Drift | 0–100 (0 still – 50 the classics' – 100 restless; continuous): the LFOs, the sweeps, the echo's wander, the dub mixer's rides | 50 |
| Song | Intro | None, 8 – 128 bars, a phrase a click | 32 bars |
| Song | Main | 32 – 512 bars, a phrase a click | 160 bars |
| Song | Outro | None, 8 – 128 bars, a phrase a click | 32 bars |
| Song | Kind | Ambient, Pulse (the piece's own) | Pulse |
| Chord | Density | 1–6 stabs a bar, then the figures Quadrant (two bars, A and B), Loop and Skank | 3 |
| Chord | Throws | 0–100 (none – about 1 stab in 8 at 50 – about 1 in 3) | 70 |
| Chord | Change | 2, 4, 8, 16, 32, 64 bars, Hold | 64 bars |
| Chord | Vary | −50–+50, a trim on Form's Vary (Hold at the far left – 0 as Form's – +50) | 0 |
| (no knob: the piece's own) | the chord's dry against its sends | 0–100 (the dry 0 dB – −6 dB at 50 – −20 dB) | 45 |
| Pings | Density | 0–100 (0 to 5 notes a loop) | 30 |
| Pings | Vary | −50–+50, a trim on Form's Vary (Hold – 0 as Form's – +50) | 0 |
| (no knob: the piece's own) | the pings' dry against their sends | 0–100 (the dry 0 dB – −6 dB at 50 – −20 dB) | 70 |
| Pings voice | Octave | −2 – +2 | 0 |
| Pings voice | Tone, Length | −50 – +50 | 0 |
| Pings voice | Bend | 0–100 (from the voice's own) | 0 |
| Noise | Density | 0–100 (hits in two bars: none – 16) | the piece's |
| Noise | Vary | −50–+50, a trim on Form's Vary (Hold – 0 as Form's – +50) | 0 |
| Noise voice | Air | 0–100 (the hiss: none – the loudest) | the piece's |
| Noise voice | Tone | −50 – +50 | 0 |
| Noise voice | Decay | 0–100 (about 70 ms – over a second) | 50 |
| Noise voice | Width | 0–100 (0 mono and dry, 50 as the pieces have it, 100 two noises; the Pan ping-pong's reach) | 50 |
| Noise pages | Character (ALGORITHM) | Vinyl, Tape, Dust, Room, Machine | Vinyl |
| Noise LFO | Drift | Still, −49 – 0 – +50 (on Drift: none – as Drift – twice) | +5 |
| Noise LFO | Wave | 0–100 (0 the wander alone, 50 half each, 100 the wave alone, a sine) | 56 |
| Noise LFO | Rate | 1/4, 1/2 (a negra's or a blanca's round), 1, 2, 4, 8, 16, 32 bars | 4 bars |
| Noise LFO | Target | Filter (on the whole noise, closing up to 3.5 octaves), Tone, Air, Pan (left and right) | Filter |
| Noise glide | Target | Filter (the Noise strip's), Tone, Air, Level, Width (the Noise voice's: its spread, and the Pan ping-pong's reach) | Filter |
| Noise glide | Amount | 0–100 (how much of the way to the knob's end by the Span's end: none – all of it; Wander: how far either way, in the knob's steps) | 0 |
| Noise glide | Direction | Fall, Rise (Song and Set only), Wander (Endless too) | Fall |
| Noise glide | Span / Period | Main, To end (the main and the outro), 1st half, 2nd half (of the main); Wander: 8, 16, 32, 64 bars | Main / 8 bars |
| Bass | Groove | Drone, Offbeat, Dotted, Sync, Roller, Quadrant, Steppers, Nile, Zion, Satta | Offbeat |
| Bass | Vary | −50–+50, a trim on Form's Vary (Hold – 0 as Form's – +50) | 0 |
| Bass | Density | 0–100 (0 the bar's first note – 100 every note) in two zones (Sparse 0–29, Pickups 30–100) | 100 |
| Bass | Fifth | 0–100 (Quadrant: 0 all roots, above 0 the fifths on the "ands"; the riffs: none, their notes written) | 20 |
| Bass voice | Octave | −1 – +1 | 0 |
| Bass voice | Shape, Gate, Glide | −50 – +50 | 0 |
| Key | Tempo | 40–160 | 122 |
| Key | Root | C – B | F |
| Key | Mode | 13 modes (8, and 5 Japanese), or Custom | Dorian |
| Key | Swing | 50%–70% | 51% |
| Drums | Kick (its shape) | Four, Ghost, Half, Drop, One | Four |
| Drums | Hits | 0–100 in four zones (Shaker 0–14, Open hat 15–39, Offbeats 40–69, Rim 70–100) | 8 |
| Drums | Vary | −50–+50, a trim on Form's Vary (Hold – 0 as Form's – +50) | 0 |
| Kick | Tune | −12 – +12 semitones | 0 |
| Kick | Length | −50 – +50 | 0 |
| Kick | Punch | Soft 40 ms – 1 ms (−90 – −51), then −50 – +50 | 0 |
| Kick | Rumble | 0–100 (none – a deep roar) | 21 |
| Hats | Level | 0–100 (−12 dB – ×1 at 50 – +12 dB) | 40 |
| Hats | Tone, Length | −50 – +50 | 0 |
| Pattern | a lane's sound (ALGORITHM) | any of the five kits' (Tight, Deep, Punch, Soft, Dusty) | the piece's kit |
| Pattern, a step held | Accent, Pitch, Chance, Sound | accented or not; −12 – +12 semitones; Lane, 10–100%; Lane, a kit's | not, 0, Lane, Lane |
| Dub | Echo | 0–100 | 55 |
| Dub | Echo time | 1/8, 1/8., 1/4, 1/4., 1/2, 1 bar | 1/8. |
| Dub | Feedback | 1.5 s – 15 s (the tail, to −60 dB) | 6.3 s |
| Dub | Reverb | 0–100 | 35 |
| Echo | Blur | 0–100 | 25 |
| Echo | Tone | 0–100 | 50 |
| Echo | Size | 0–100 | 55 |
| Echo | Cloud | 0–100 | 30 |
| Setup | Tune | −50 – +50 cents | 0 |
| Setup | MIDI | Sync, Sync+Out, Off, Out | Sync+Out |
| Setup | Pages | Basic, All (for every piece) | Basic |
| Setup | Lights (ALGORITHM) | Off, On, Keys | On |
| Setup | Values | Peek, Always (for every piece) | Peek |
| Set | Mode | Endless, Song, Set (each piece its own) | Endless |
| Set | Transition | LP, Segue, Mix, Mix 4, Mix 16 (for every piece) | LP |
| Set | Store | your pieces kept as a stored set, from the FM-1 (stopped only); not a setting | — |
| Set | Load | a stored set, loaded from the FM-1 (stopped only); not a setting | — |
| Set | Tempo (ALGORITHM) | 40–160 BPM; the lit piece's, saved with it | the piece's |
| Siren (the cues') | Pitch, Rate, Depth, Echo | the Wail's, kept for a set's cues (its key is S3 now); for every piece | as before the knobs |
| Drop (S1 held + white 1–4) | Drop 1–4 | each preset's four (see [Controls](#3-controls)); for every piece | Drop 1 |
| Sound key (black 9–11 held) | Sound, Pitch, Sync, Echo | each key its own (see [Controls](#3-controls)); for every piece | U1 Squelch, U2 Steam, U3 Boom |
| SELECT | Filter | −100 – 0 – +100 (Shut, Off, Open); the piece's, saved (since 1.6.0; before, for playing, not saved) | Off |
| Arrangement | Width | 0–100 (the echoes: all in the middle – the repeats out to the sides; the dry stays in the middle) | 40 |
| Arrangement | Wet | −100 – 0 – +100; for playing, not saved | 0 |
| Arrangement | Duck | 0–100 (to −12 dB); the piece's, saved | 50 |
| Strip (white 1, 3–7 held) | Level | the part's level (as OCT− / OCT+; the kick's and the hats' their own, ×1 at 50) | 52, 30, 68, 50, 40, 8 |
| Strip | Echo, Plate | 0–100 (0 none – 50 as the piece sends – 100 twice; the kick's 0 none – 100 a full send) | 50 (the bass's Echo 0, the kick's 0) |
| Strip | Filter | −50–+50 (a low-pass to about 200 Hz – off – a high-pass to about 2.5 kHz) | 0 (off) |
| SEL held | Lock | Off, On; not saved | Off |
| ALGORITHM | The walk (Chords and Walk pages; the Walk page's KNOB 1 too) | Home, Wander, Free, Prog | Wander (Berlin presets: Prog) |
| ALGORITHM | Chord voice (Chord page) | 7 voices | Saws |
| ALGORITHM | Ping voice (Pings page) | 5 voices | Drop |
| ALGORITHM | Bass voice (Bass page) | 5 voices | Sub |
| ALGORITHM | Kit (Drums page) | 5 kits | Tight |
| ALGORITHM | Target (Chord LFO page, its KNOB 4 too) | Cutoff, Reso, Colour | Cutoff |
| ALGORITHM | Target (Noise LFO page, its KNOB 4 too) | Filter, Tone, Air, Pan | Filter |
| ALGORITHM | Target (Chord glide page, its KNOB 1 too) | Cutoff, Reso, Colour, Decay, Level | Cutoff |
| ALGORITHM | Target (Noise glide page, its KNOB 1 too) | Filter, Tone, Air, Level, Width | Filter |
| Chord voice | Attack | 0–100 (from the voice's own strike) | 0 |
| Chord voice | Decay | 0–100 (60 ms – 1.5 s, times the voice's) | 25 |
| Chord filter | Cutoff | −50 – +50 around the piece's own (its recipe's 0–100: 110 Hz – about 5 kHz; Basic's 40) | 0 |
| Chord filter | Reso | −50 – +50 | 0 |
| Chord filter | Env | −50 – +50 (how far each stab opens the filter: none – the voice's own – twice) | the preset's (0 by default) |
| Chord filter | Env decay | −50 – +50 (how quickly it closes: each 12.5 twice as slow; 0 the tie to Decay) | the preset's (0 by default) |
| Chord, Pings, Bass FM | Algo | Voice, 1–8, 2-op | Voice |
| Chord, Bass FM | Ratio (operators 3 and 4) | −50 – +50 | 0 |
| Pings FM | Ratio (the modulator), Upper (operators 3 and 4) | −50 – +50 | 0 |
| Chord, Pings, Bass FM | Feedback (from the voice's own) | 0–100 | 0 |
| Chord FM | Colour (every chord voice) | −50 – +50 | 0 |
| Bass FM | Bite (every bass voice) | −50 – +50 | 0 |
| Chord LFO | Drift | Still, −49 – 0 – +50 (on Drift: none – as Drift, about ±1 octave at 50 – twice) | −2 |
| Chord LFO | Wave | 0–100 (0 the wander alone, 50 half each, 100 the wave alone, a sine) | 51 |
| Chord LFO | Rate | 1, 2, 4, 8, 16, 32 bars | 4 bars |
| Chord LFO | Target | Cutoff, Reso, Colour | Cutoff |
| Chord glide | Target | Cutoff, Reso, Colour, Decay, Level | Cutoff |
| Chord glide | Amount | 0–100 (how much of the way to the knob's end by the Span's end: none – all of it; Wander: how far either way, in the knob's steps) | 0 |
| Chord glide | Direction | Fall, Rise (Song and Set only), Wander (Endless too) | Fall |
| Chord glide | Span / Period | Main, To end (the main and the outro), 1st half, 2nd half (of the main); Wander: 8, 16, 32, 64 bars | Main / 8 bars |
| OCT− / OCT+ (a layer's page), a strip's Level (Arrangement, white 1, 3–7 held) | Levels: chord, pings, bass, drums, noise (a strip: its part's) | 0–100, 5 a press | 52, 30, 68, 80 (noise 8) |

Set by the preset (no knob of its own): the pings' tone (from a round blip to a metallic clank;
the Pings voice page's Tone moves it), the hats' colour (the Hats page's Tone moves it) and how far
each stab opens the filter. Each preset also has its own voices:

| Preset | Chord | Pings | Bass | Kit | Noise |
|---|---|---|---|---|---|
| Ufer | Saws | Hollow | Sub | Deep | Vinyl |
| Klettern | Pad | Hollow | Rubber | Punch | Tape |
| Floss | Pad | Hollow | Sub | Soft | Tape |
| Glas | Keys | Thud | Pluck | Tight | Dust |
| Tresor | Bell | Metal | Punch | Punch | Machine |
| Raster | Organ | Thud | Sub | Tight | Dust |
| Stahl | Keys | Metal | Growl | Punch | Machine |
| Hart | Saws | Thud | Growl | Punch | Machine |
| Frost | Saws | Hollow | Sub | Deep | Room |
| Dunkel | Pad | Hollow | Sub | Deep | Room |
| Spaeti | Saws | Bounce | Growl | Punch | Machine |
| Rost | Noise | Metal | Growl | Punch | Machine |

Their Vary, Motion, Drift, grooves and space are on the Presets cheat sheet, and each one's parts can be heard
alone on the [Sounds page](https://ugobriasco.github.io/bln-1/sounds/).

---

## 13. Credits

BLN-1 is free software under the GNU General Public License, version 3. If you share the
firmware, you must also share its source code.

- BLN-1 is a fork of [DUB-1](https://github.com/sbegueria/fm1-dub) by sbegueria (GPL-3.0-only), taken at 1.6.2:
  everything in this manual not marked (BLN-1) is DUB-1's. It is not affiliated with or supported by DUB-1's or
  AMB-1's authors.
- DUB-1 is a fork of [AMB-1](https://github.com/charlesvestal/fm1-amb) by Charles Vestal
  (GPL-3.0-only), whose loops, echo chain, pieces, UI and platform it keeps.
- The idea comes from AMB-1 and from dub techno in general: chords dissolving in a tape echo over
  a steady kick.
- (BLN-1) The twelve presets each follow one Berlin techno record (see [The Berlin presets](#the-berlin-presets-bln-1));
  the Drop, its descent and the four ping voices are BLN-1's.
- The reverb is Jon Dattorro's plate ("Effect Design, Part 1", JAES 1997), by way of
  [FoMni-1](https://github.com/charlesvestal/fm1-fomni).
- The granular cloud follows the design of CLOUD in [JIANT](https://github.com/juanjiant-bit/JIANT)
  (GPL-3.0), another FM-1 firmware.
- The Euclidean rhythms are Godfried Toussaint's reading of Bjorklund's algorithm.
- The noise machine (a crackle groove ringing resonators tuned to the chord) follows Bahadirhan
  Kocer's "Using Resonators in Live".
- The random chords are a weighted random walk over the scale's degrees, adapted from AMB-1's
  (see [The layers](#5-the-layers)). They are voiced as dub techno's chord-memory stabs
  (Basic Channel, Maurizio): one shape, moved whole to each new root.
- The platform (hardware layer, USB, update loader, installer and storage) is from
  **Felucca** by Leo Kuroshita, Hügelton Instruments, by way of
  [X0X](https://github.com/charlesvestal/fm1-x0x), FoMni-1 and AMB-1.
- The idea of running FM-1 firmware in the browser comes from [Groove OS](https://www.groove-os.com/).
- The fonts are Barlow Semi Condensed and Terminus (SIL Open Font License).

M-VAVE and FM-1 are trademarks of their owners. BLN-1 is not connected with M-VAVE or Hügelton
Instruments.
