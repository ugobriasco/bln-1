# BLN-1 agents

This repo is **BLN-1**: firmware for the M-VAVE FM-1, plus the product site.

The browser tool at `/studio` is **BLN Web Studio** (Web Studio for short; the code and the URL still say `studio`). The Ableton Live–style DAW is a different product in `../bln-studio/`.

## Read first

- People: `README.md`, `CONTRIBUTING.md`, `BUILDING.md`, `EMULATOR.md`, `docs/MANUAL.md`
- Agents: `docs/agents/` (index in the workspace `docs/agents.md`)
- Web Studio: `docs/agents/studio.md`
- Versions and tags: `docs/agents/versioning-and-releases.md`

Keep people docs and agent docs separate. Technical detail belongs in `docs/agents/`.

## Rules that bite

- Every firmware change must show in the browser emulator.
- After Berlin recipe changes, regenerate `firmware/src/app/bln_prints.h`.
- After knob changes, regenerate `web/bln1cuetables.js`.
- Do not tag, release, publish the site, or flash an FM-1 unless asked.
- GPL-3.0-only. Keep licence headers.

Workspace context (genre, naming, sibling repos) lives in `../AGENTS.md`.
