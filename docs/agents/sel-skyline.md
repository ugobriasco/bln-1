# The Arrangement page's next change and skyline (agent notes)

Ugo, 2026-12-27: "In SEL i would like to see when a noticeable change in the busyness of the song is happening (e.g.
before a drop, or when drums start etc...)". He picked "Skyline" from three playable mocks
(https://claude.ai/artifact/72M6mumZoA9kuGi5B4hRyE). It replaced PR 62's "N BARS LEFT · m:ss" and its whole-song bar on this
page (`hdr_song_line` keeps that on the others).

## Engine (`amb.c`, before `bar_start`, EN_COLD, read only)

- `en_ahead(part, bar)`: 0 out .. 4 whole, 5 a scene's `MV_F`. Order: the intro (`song_ent`, `song_fd`), the outro
  (`SONG_OUT` / `SONG_OUT_TR`, the same exceptions as `song_tick`), the scene playing or armed (`ahead_mv`, `MV`), then
  the section. **Change `song_tick`, `mv_bar` or `section_set` and this must follow.**
- Sections are only drawn at phrase bar 7 (`section_pick`), so from then `sec_next` is used; before, the section is taken
  to go on, but a Break as a Thin after its phrase (the kick is certain to be back, the bass is not). Never a guess.
- `en_ahead_land()`: the bar the scene lands on (a block's `hit`), 0 when none or when the outro comes first.
- Not known ahead, not shown: Motion's rides and the kick's drop-outs, fills, a blend's old parts over the new intro.

## Screen (`ui.c`)

- `sp_lay` (mutes by hand and Level 0 count as out; solos don't), `sp_busy` (weights chord 1, pings 1, bass 2, kick 3,
  hats 2, noise 1: 0..50), `sp_change` (the word: kick with bass or hats out = BREAK, kick and hats in = DRUMS IN, else
  kick, bass, hats, chord; pings and noise never named).
- `ah_look`: cached in `ah` (12 bytes) by a hash of the bar and the plan, so the search runs about once a bar. While a
  scene plays only its landing is named. The last two bars of an outro name only its end.
- `draw_skyline`: 7 px a bar, 4 behind the place; redrawn each sixteenth (`desk_sig` has `en_bars`).

## Tests

`blnahead.amb`, `blnaheadmotion.amb`: host commands `aheadis WORD|-`, `expect aheadin`, `expect busy`, beside the kick's
real lane. In development every bar's prediction was compared with the faders and lanes on the first eight presets (Song,
Set, S1-S3, Drops 2-4, Motion 100): the kick and the bass never off, the hats a bar off in one outro's fade.
