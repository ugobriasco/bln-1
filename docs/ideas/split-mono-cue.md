# Possible feature: split-mono headphone cue

Status: **idea, not planned.** Written down on 2026-12-21 so it isn't lost. The FM-1 is not built to do this, so
nothing here is promised.

## The problem

A DJ hears the next track in headphones before the room does. The FM-1 has one stereo output, so anything BLN-1
plays goes to the room. On the device itself the planned answer is to **see** the next song (the NEXT card on the
Arrangement page), not to hear it.

## The idea

A Setup option, **Out: Split**, that turns the one stereo jack into two mono feeds:

- **Left:** the main mix, summed to mono. This goes to the room.
- **Right:** the cue. This goes only to the headphones.

You'd use a 3.5 mm TRS-to-two-mono Y-cable into two mixer channels. Left's channel is up on the fader. Right's
channel stays down, with its CUE button pressed so you hear it in the mixer's headphones.

When nothing is cued, the right side plays the same as the left, so the headphones still hear the set.

## What the right side could play

The FM-1 can't play two whole songs at once. The engine is one instance with one set of voices, its processor
time and memory are almost full (RAM about 95 KB of 98 KB on recent builds), and the speed-critical code space is
nearly used up. So a full second song is out of reach. Smaller cues might fit:

1. **Drums only.** The cued song's first bar of kick and hats, played on the right with the voices that are
   already there, at the tempo it is going to. You'd hear its groove, not its sound.
2. **A click.** Only the cued song's downbeats at its target tempo, to check where it lands.
3. **A pre-rendered cue.** The browser makes a few bars of each song when a set is sent, and the FM-1 plays them
   back. This is the closest to hearing the real song, but each bar costs flash space and the songs change while
   they play (Vary, Drift), so it would only be a sketch.

## What you lose

- **Stereo.** The room hears mono while Split is on. Width, the plate's spread and the echo's ping-pong collapse.
- **A mixer channel.** Split needs two channels and a Y-cable.
- **Simplicity.** One more setting to get wrong before a gig.

## Easier alternatives

- **The NEXT card** on the device: name, tempo glide, key, intro length, first bar's drums, who comes in when.
- **The browser emulator / BLN Web Studio:** a laptop can send the next song to a second audio output (a real
  headphone cue) without touching the main mix.

## If it is ever built

- Check the FM-1's output hardware first: whether left and right are truly separate all the way to the jack.
- Measure processor time with the cue voice running on the busiest preset before anything else.
- Every firmware change must also show in the browser emulator, and the manual and cheat sheets need the setting.
