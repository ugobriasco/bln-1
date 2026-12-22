# UX plan, phase 1: Pages, reset, Drop held (agent notes)

Ugo's ask (2026-12-12): "simplify complexity". Plan doc: https://claude.ai/artifact/2vwUbNgdniAwAMn2bjxcbE
(phases 1-4). Screen map: https://claude.ai/artifact/NGJs6oguBKiKHCAVYuYwYg. This file: phase 1.

## Pages: Basic / All (`firmware/src/app/ui.c`)

- Stored in `proj.values` bit 1 (bit 0 stays Values: Peek/Always). No new field, no format change: GLOB already
  saves `values` as a u8; older saves have 0 = Basic. Every reader of Values masks `& 1u`.
- Setup KNOB 3 is `K_PAGES` (was `K_LEDS`); Lights moved to ALGORITHM on `V_SETUP` (cycles 0 off, 1 on, 2 keys).
- `PG_SEQ`/`PG_LEN`/`PG_BTN`: each button's page cycle in press order (was local to `page_pos`). `page_hidden(v)`:
  in Basic, `V_DESC, V_CFM, V_PFM, V_BFM, V_CLFO, V_CGLIDE, V_NLFO, V_NGLIDE, V_WALK`. `page_next(v, b)` steps to the
  next visible page; `button()` uses it first for every button but EDIT (EDIT's Walk is in `edit_released`).
  `page_pos` counts visible pages only ("PINGS 1/2").
- Nudge (`nudge()`): the page loop skips hidden pages; if none matches, the first page of the layer.
- Host: `pagesall` script command sets bit 1. Old scenarios that visit expert pages run it after their first wait
  (and after each `reboot`: the flag lives in the project).

GLO's order is Set, Setup since 2026-12-22 (`song-pick.md`).

## Other phase-1 changes

- Pings page knobs 3-4 = `P_POCT, P_PTON`; Noise page 3-4 = `P_NROOM, P_NCOL` (duplicates of the voice pages, by
  design: the first press has them).
- Arrangement KNOB 1 label "Spread" (P_EWIDTH unchanged; param name tables untouched).
- Reset: `RESET_HOLD` 3000 ms (was 1500); `RESET_WARN` 1200 ms shows a KEEP HOLDING card (`ui.reset_warned`).
  Release before 3 s saves as before. Scenarios that reset hold GLO 3200 ms.
- Drop key (black 6; now S1, `PERF_MKEY[0]`, see movements.md): acts on release now. Held >= `DKEY_HOLD` (500 ms): `outro_call()` (shared with
  HOME held + PLAY). Shorter: the Drop as before.
- Tests: `tests/scenarios/uxpages.amb`, `uxreset.amb`.

## Phase 3: REC grid retired (same PR)
- ui.c: the effects grid (FX_KEY, GRID_HOLD, grid_up, fx_key, grid_band, draw_grid, the grid's screen-reader text)
  removed; `ui.fx` gone (effects held now come only from `ui.pfx` and `cue.fx`). The engine keeps all 16 EN_FX_*
  effects: cues can still play Wah, Phone, Verb, Crash, Riser, Siren.
- Arrangement page: PERF_NF 6, white 8 (key 12) = EN_FX_WASH (moved to white 12, key 19, on 2026-12-15; Echo move took key 12), black 7 (key 15) was EN_FX_GATE held; since the movements PR PERF_NF is 5 (4 since 2026-12-22, see effect-keys-and-screen.md) and Gate is the S2 scene (movements.md).
- REC: a tap toggles dub hold (button()); held REC_HOLD 300 ms (`rec_tick`) = dub hold while held (`ui.rec_mom`),
  `rec_release` on the release; if dub hold was already on, holding leaves it on.
- Host: `fxhold MASK` command (sets cue.fx) and `expect pfx`. Scenarios effects.amb / crash.amb rewritten; chords.amb
  lost its grid-flicker check; reader/perform updated.
- Docs: manual "REC held: dub hold while held", effects cheat sheet now "Effects" (where each effect lives).

## Screen map cheat sheet (Ugo, 2026-12-13)
- docs/cheatsheets/screens.html ("Every screen"): every button's page cycle with KNOB 1-4 and ALGORITHM, ALL marks for
  `page_hidden()` pages, the held screens, taps/holds table, keys by page. Hand-written from ui.c PG_SEQ / KNOB_LABEL:
  update it when a page, a knob label or a hold changes, then `tools/make_cheatsheets.sh screens`.
- Listed in tools/make_pages.py SHEETS (second, after panel) and in guide.json chapters s3.
