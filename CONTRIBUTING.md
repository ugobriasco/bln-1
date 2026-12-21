# Developing BLN-1

How BLN-1 is versioned, tagged, built and released. This page is for people. The technical details for agents
and tools are in [docs/agents/versioning-and-releases.md](docs/agents/versioning-and-releases.md).

## Versions

BLN-1 has two kinds of firmware, and the version number shows which one you have.

| Kind | Version | Example | Where it comes from |
| --- | --- | --- | --- |
| Release | three numbers, `X.Y.Z` | `0.0.9` | a tag `vX.Y.Z` on main |
| Dev build | four numbers, `X.Y.Z.N` | `0.0.9.12` | main after a release, or a tag `vX.Y.Z.N` on a feature branch |

- **A release** is the one to use: tested, kept on GitHub Releases, and what the website installs by default.
- **A dev build** is work in progress and may be unstable. The fourth number counts the changes since release
  `X.Y.Z`: `0.0.9.12` is the 12th change after 0.0.9.
- The FM-1 shows the version on its start screen (`BLN-1  0.0.9` or `BLN-1  0.0.9.12`), and the installer's
  *Check this FM-1* says whether it runs a release or a dev build.
- To leave a dev build, install the release over it. Your pieces and sets stay.

## Dev builds from main

Every change merged into main builds a dev firmware by itself. There's nothing to tag. Its fourth number is how many
changes main has had since the last release (each merged pull request counts as one). It's published on the website
next to the release:

- the [Download page](https://ugobriasco.github.io/bln-1/firmware/), where Release and Dev sit side by side;
- the [installer](https://ugobriasco.github.io/bln-1/install/), with its **Release | Dev** switch;
- the [emulator](https://ugobriasco.github.io/bln-1/emu/), with the same switch.

Every pull request is built first (the *Firmware check* on GitHub), so main keeps building. If main still doesn't
build, the website isn't updated: it keeps the last dev firmware that did, and the failed run shows on GitHub.

## Dev builds from a feature branch

To try a branch on a real FM-1 before it's merged, tag the branch with four numbers and push the tag:

```
git tag -a v0.0.9.50 -m "Try the new kick on the FM-1"
git push origin v0.0.9.50
```

- Use the latest release for `X.Y.Z`. Pick an `N` (1 to 999) above main's current count, so it doesn't clash with
  main's dev builds. 50 or more is a safe choice.
- The build becomes a **pre-release** on [GitHub Releases](https://github.com/ugobriasco/bln-1/releases), with
  the `.fwsc` file and its emulator. The website stays as it is.
- Install it with the command-line installer: `python3 tools/fm1_install.py bln-0.0.9.50.fwsc`.

## Releases

1. Merge everything that goes into the release into main.
2. Tag main with three numbers and push the tag:

   ```
   git tag -a v0.1.0 -m "BLN-1 0.1.0"
   git push origin v0.1.0
   ```

3. "Release firmware" builds the firmware and the emulator, creates the GitHub Release, and publishes the website.

Which number to raise:

- **Patch** (`0.0.Z`): fixes, sound and preset tweaks.
- **Minor** (`0.Y.0`): a new feature on the device, or a change to how pieces and sets are saved (older firmware
  can't read the new saves).
- **Major** (`1.0.0`): when BLN-1 is public and stable.

Never move or delete a tag that's already pushed. If a release is wrong, release the next patch instead.

## Commits and pull requests

- One pull request per change. Its title reads like a commit subject.
- **Squash merge** every pull request (Ugo's decision, 2026-12-13). Main then gets one commit per pull request, with
  the pull request's title as its subject, and each dev build (`0.0.9.12`) is exactly one more change than the one
  before.
- Write subjects as `Area: what changes, in plain words`, for example `Kick moves: Pickup, Roll and Shape` or
  `Site: offer release and dev firmware downloads`. If the save format changes, add `(format N)`.
- Use the body to explain why, and note any decision it follows.
- WIP commits are fine on a branch: the squash merge folds them into one.

## The website on this computer

`tools/serve_site.sh` builds the website and serves it at <http://127.0.0.1:8000/> (BLN Web Studio at
<http://127.0.0.1:8000/studio/>). Open it in Chrome or Edge. Nothing is published.

Studio, Sets, the stylesheet and the emulator page are read from `web/` on each refresh. The manual, the guide, the
installer and the landing page are generated: run the script again after changing them. `tools/serve_site.sh --no-build`
serves a site already built. `--sounds` also makes the Sounds page, which takes about a minute.

Without Emscripten the emulator is the latest release's (see [EMULATOR.md](EMULATOR.md) to compile this checkout).

## Documentation

- Every firmware change must show up in the browser emulator too (help text, controls, behaviour).
- When a feature is complete, update the [manual](docs/MANUAL.md) and the cheat sheets.
- Keep docs for people (README, the manual, this page) separate from docs for agents (`docs/agents/`). Technical
  detail belongs in `docs/agents/`.
