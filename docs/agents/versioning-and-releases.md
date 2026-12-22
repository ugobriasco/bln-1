# Versioning, tags and releases (agent notes)

Human version: `CONTRIBUTING.md`. Site and installer details: `site-and-emulator.md`.

## Decisions (Ugo)

- 2026-12-12: release builds and dev builds must be told apart, and both downloadable/installable from the site.
- 2026-12-13: keep tagging simple. A release keeps the old rule (tag `vX.Y.Z` on main). A dev build is built
  either from main's head (automatic) or from a manual tag on a feature branch. A dev build uses a 4th version
  number: `X.Y.Z.N`.

- 2026-12-13: squash merge every PR (the PR title becomes main's commit subject).

## Version strings and identities

| Build | `tools/build.py` | EN_VERSION (screen, HELLO, screen reader) | Identity (update protocol, package marker) |
| --- | --- | --- | --- |
| release | `--release 0.0.9` | `0.0.9` | `FM-1_8000009` (7 digits) |
| test build | `--release 1.5.0-beta1` | `1.5.0-BETA1` | `FM-1_8010500` (the release's) |
| dev build | `--release 0.0.9.12` | `0.0.9.12` | `FM-1_8000009012` (10 digits: XXYYZZ + NNN) |
| local | (none) | `DEV` | `FM-1_800` |

- N is 1 to 999. `build.py` rejects 0 and >999. The identity is 15 characters long (the package allows 20; the
  HELLO identity field allows 27).
- The installers tell a dev build from a release by the identity alone: `fm1ota.js` `parseIdentity` reads the
  digits as an int. A release is in [8000000, 9000000) and a dev build in [8000000000, 9000000000).
  `amb_installer.html` `checkSay()` decodes both and builds the full version from the identity when HELLO doesn't
  answer. `fm1_install.py` parses the identity with `int()` and has no range check.
- `web/bln1sets.js` `versionOf()` returns `{ text, release, build, pre, test, dev, main }`: `build` is N (0 if
  none), and `main` is `build > 0` (any dev build, from main or a branch).
- Fast code: none. EN_VERSION and FELUCCA_ID are rodata strings.
- Untested: M-VAVE's own updater (M-UPGRADE) with a 10-digit identity. Nothing of ours depends on it.

## Where builds come from

- **Release:** a tag `vX.Y.Z` on main runs `release.yml`. It builds the firmware and emulator, creates the GitHub
  Release, and builds and deploys the site (install/ and firmware/ use the release; Dev shows "same as X").
- **Main's dev build:** `site.yml` runs on every push to main. N is `git rev-list --count --first-parent
  v<latest release>..HEAD`, so every merged PR adds one (a squash commit; older merge commits count the same). The checkout uses
  `fetch-depth: 0` for this. When N is 0 or above 999, no dev firmware is built. The toolchain, SDK and firmware
  steps are not `continue-on-error` (since 2026-12-21, Ugo's ask): if any fails, the run is red and nothing is
  deployed, so the site keeps the last dev firmware that built instead of falling back to "Dev · same as X". The
  silent fallback hid two broken builds (#61's MMIO check, #65's FAST overflow by 48 B). The package is served only
  from Pages (`firmware/dev/`, `install/dev/`), never as an artifact (Actions storage). `emu/dev/` gets the same
  EN_VERSION.
- **Pull requests:** `firmware-check.yml` ("Firmware check") builds the firmware on every PR with the same
  toolchain, SDK and `build.sh` (version `0.0.0.1`, never published), so a link overflow or a `tools/build.py` check
  fails before the merge. The cloud sessions can't download the toolchain (pkgman.jieliapp.com, gitee.com are
  blocked), so this check is the only real build an agent gets: read its size line for fast code.
  Its `sounds` job runs `tools/make_sounds.py`, which plays the simulator by its keys: when SEL's keys move, update
  `PARTS` there too (PR 73 didn't, and "Publish the site" failed on main).
- **Feature-branch dev build:** a tag `vX.Y.Z.N` (4 numbers) runs `release.yml` with `steps.v.outputs.dev ==
  'true'`. It creates a GitHub pre-release (`--prerelease`, title "BLN-1 X.Y.Z.N (dev)") with the `.fwsc` and
  emulator. The Site, upload-artifact, upload-pages-artifact and deploy steps are skipped. `site.yml`'s `gh release
  view` (latest) ignores pre-releases, so the site's Release stays the last `vX.Y.Z`.
- Branch tags and main's N can collide (both `0.0.9.12`). Tell people to pick N ≥ 50 for branch tags. The commit
  on the Download page and in the pre-release notes still identifies the build.

## Rules for agents

- Never tag on your own. Tag only when Ugo asks for a release or a branch build.
- Never move or delete a pushed tag. If a release is broken, release the next patch.
- Tag a release on main's merge commit (the commit that was reviewed), as an annotated tag.
- Merge PRs by squash only (when merging is asked for). PR titles follow the commit subject rule.
- Commit subjects: `Area: what changes` (≤ ~72 characters), plus `(format N)` when the save format changes. The
  body says why and which decision of Ugo's it follows.
- Version bumps before 1.0: a patch for fixes and sound/preset tweaks, a minor for a new device feature or a save
  format change.
