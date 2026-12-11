# Site and emulators (agent notes)

Ugo's rule (2026-12-11): every firmware change must show in the emulator, and users can switch between the release and main.

- `emu/`: the latest GitHub Release's emulator (`bln-X.Y.Z-emu.tar.gz`, built by `release.yml` from the tag).
- `emu/dev/`: built from main by `site.yml` on every push to main (`EMU_OUT=build/emu-dev web/emu/build.sh`,
  `EN_VERSION=<release>-DEV`). A release (`release.yml`) has no `build/emu-dev`, so `make_pages.py` copies the release
  emulator into `emu/dev/` too, until main moves on.
- `tools/make_pages.py` `emu_switch()` puts the Release/Dev switch after `</header>` on both pages. In the dev copy it
  rewrites `"../`, `'../`, `(../` and `` `../ `` to `../../` (site links, `sets/`, `words/`). The label comes from
  `BLN_EMU_DEV` (`main <short sha>`).
- The installer and the firmware download are always the release's `.fwsc`. Nothing on the site offers a dev firmware.
- Pages deploys run in the `github-pages` environment. A tag-triggered release needs a `v*` tag rule there (otherwise
  run "Release firmware" by hand from main).
- Check locally: download the release assets with `gh api -H "Accept: application/octet-stream"
  repos/ugobriasco/bln-1/releases/assets/<id>` (`gh release download` uses GraphQL, refused here). Untar into
  `build/`, copy `build/emu` to `build/emu-dev`, then run `BLN_EMU_DEV="main abc" python3 tools/make_pages.py
  build/bln-X.fwsc X build/pages` and serve `build/` over http. Emscripten isn't installed in the cloud sessions.
