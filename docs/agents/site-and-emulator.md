# Site and emulators (agent notes)

Ugo's rule (2026-12-11): every firmware change must show in the emulator, and users can switch between the release and main.

- `emu/`: the latest GitHub Release's emulator (`bln-X.Y.Z-emu.tar.gz`, built by `release.yml` from the tag).
- `emu/dev/`: built from main by `site.yml` on every push to main (`EMU_OUT=build/emu-dev web/emu/build.sh`,
  `EN_VERSION=<release>-DEV`). A release (`release.yml`) has no `build/emu-dev`, so `make_pages.py` copies the release
  emulator into `emu/dev/` too, until main moves on.
- `tools/make_pages.py` `emu_switch()` puts the Release/Dev switch after `</header>` on both pages. In the dev copy it
  rewrites `"../`, `'../`, `(../` and `` `../ `` to `../../` (site links, `sets/`, `words/`). The label comes from
  `BLN_EMU_DEV` (`main <short sha>`).
- Release vs dev firmware (Ugo's, 2026-12-12): see "Release and dev firmware" below.
- Pages deploys run in the `github-pages` environment. A tag-triggered release needs a `v*` tag rule there (otherwise
  run "Release firmware" by hand from main).
- Both workflows deploy with `tools/deploy_pages.js` (actions/github-script), not `actions/deploy-pages`. deploy-pages
  names the deployment by the commit sha, and Pages keeps the first deployment of a name: v0.0.8, tagged on the
  commit "Publish the site" had already deployed, reported success three times and left the site on 0.0.7
  (2026-12-11). The script names it sha1(`<sha>-<run id>-<attempt>`), 40 hex digits, so every run (and re-run) goes live; the
  plain `<sha>-<run>-<attempt>` got a bare HTTP 500. If Pages refuses the hex name, it falls back to the commit sha. Needs
  `actions: read` (the run's artifact) besides `pages: write` and `id-token: write`.
- Every upload step keeps its artifact 1 day (`retention-days: 1`): the repo is private, so artifacts count against
  the account's 2 GB Actions storage (1.8 GB used by 2026-12-12). Only the same run's deploy reads the Pages artifact,
  and the GitHub Release keeps the .fwsc and emulator, so never raise it. Old artifacts can be deleted with
  `gh api -X DELETE repos/ugobriasco/bln-1/actions/artifacts/<id>`.
- A release deploy labels the switch "Dev · same as X"; "Dev · main <sha>" comes only from "Publish the site".
- Check locally: download the release assets with `gh api -H "Accept: application/octet-stream"
  repos/ugobriasco/bln-1/releases/assets/<id>` (`gh release download` uses GraphQL, refused here). Untar into
  `build/`, copy `build/emu` to `build/emu-dev`, then run `BLN_EMU_DEV="main abc" python3 tools/make_pages.py
  build/bln-X.fwsc X build/pages` and serve `build/` over http. Emscripten isn't installed in the cloud sessions.

## Release and dev firmware

Ugo wants released builds told apart from dev builds, both downloadable and installable from the site.

- Version strings: a release is `X.Y.Z` (tag `vX.Y.Z`). A dev build is `X.Y.Z-dev.<sha7>`, where X.Y.Z is the latest
  release it came after (not the next one) and sha7 main's commit. `tools/build.py --release` takes the suffix (letters,
  digits, dots) and uppercases EN_VERSION, so the FM-1 shows and says `0.0.9-DEV.1A2B3C4` (splash, HELLO, screen
  reader name; the sets' META `fw` field cuts at 16 bytes, harmless). The identity is the release's (FM-1_8000009):
  only the version string tells them apart. A plain local build is still `DEV` (identity FM-1_800).
  Fast-code cost: none, the string is rodata.
- `site.yml` ("Publish the site", every push to main) now also downloads the JieLi toolchain and SDK and builds
  `build/bln-<release>-dev.<sha7>.fwsc`. Each of those steps is `continue-on-error`: if the firmware doesn't build
  (say the fast-code budget overflows) the site still publishes, with a warning annotation and no dev firmware. The
  dev emulator (`emu/dev/`) gets the same version string.
- The dev `.fwsc` is served only from the Pages bundle (`firmware/dev/`), never an Actions artifact or a GitHub
  Release (Actions storage is tight; Pages bundles keep 1 day).
- `tools/make_pages.py` env: `BLN_DEV_PKG`, `BLN_DEV_VERSION`, `BLN_DEV_COMMIT` (full sha), `BLN_DEV_DATE`,
  `BLN_REL_DATE`. It writes `firmware/index.html` (Download page: Release card, Dev card hazard-striped and marked
  Unstable), `firmware/channels.json` (`{release:{version,version_shown,file,size,sha256,date}, dev:{...,commit}|null}`),
  `install/` (release) and `install/dev/` (dev; no dev package: the release again, "Dev · same as X"), with a
  "Firmware: Release X | Dev · main sha" switch (`emu_switch(..., what="Firmware")`). The landing Download card
  points at `firmware/`.
- Installer meta gains `channel` ("release" | "dev") and `commit` (sha7); `channel: "dev"` shows the framed
  `devwarn` text (en and ja). `meta` is declared before `applyLang()` (it reads it).
- `web/dub1sets.js` `versionOf()` adds `main: true` for a `DEV.<sha>` suffix; the installer's *Check this FM-1*
  says "a dev build from main after X.Y.Z, not a release".
- A release deploy (`release.yml`) passes no dev package: Dev on the site is the release until main moves on.
- Check locally: as above, plus copy the release `.fwsc` to `build/bln-X-dev.abc1234.fwsc` and pass
  `BLN_DEV_PKG=... BLN_DEV_VERSION=X-dev.abc1234 BLN_DEV_COMMIT=$(git rev-parse HEAD)`.
