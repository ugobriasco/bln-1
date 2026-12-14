# Site and emulators (agent notes)

Ugo's rule (2026-12-11): every firmware change must show in the emulator, and users can switch between the release and main.

- `emu/`: the latest GitHub Release's emulator (`bln-X.Y.Z-emu.tar.gz`, built by `release.yml` from the tag).
- `emu/dev/`: built from main by `site.yml` on every push to main (`EMU_OUT=build/emu-dev web/emu/build.sh`,
  EN_VERSION the dev firmware's `X.Y.Z.N`, or the release's when there's none). A release (`release.yml`) has no `build/emu-dev`, so `make_pages.py` copies the release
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
  `actions: write` (reads the run's artifact, deletes it once the deployment succeeds) besides `pages: write` and `id-token: write`.
- Every upload step keeps its artifact 1 day (`retention-days: 1`): the repo is private, so artifacts count against
  the account's 2 GB Actions storage (1.8 GB used by 2026-12-12). Only the same run's deploy reads the Pages artifact,
  and the GitHub Release keeps the .fwsc and emulator, so never raise it. Old artifacts can be deleted with
  `gh api -X DELETE repos/ugobriasco/bln-1/actions/artifacts/<id>`.
  The quota counts accrued GB-hours for the whole account (all private repos plus Packages), not what bln-1 holds
  now: on 2026-12-14 uploads failed with "Artifact storage quota has been hit" while bln-1 held no artifacts.
- A release deploy labels the switch "Dev · same as X"; "Dev · main <sha>" comes only from "Publish the site".
- Check locally: download the release assets with `gh api -H "Accept: application/octet-stream"
  repos/ugobriasco/bln-1/releases/assets/<id>` (`gh release download` uses GraphQL, refused here). Untar into
  `build/`, copy `build/emu` to `build/emu-dev`, then run `BLN_EMU_DEV="main abc" python3 tools/make_pages.py
  build/bln-X.fwsc X build/pages` and serve `build/` over http. Emscripten isn't installed in the cloud sessions.

## Release and dev firmware

Versions, identities, tags and the workflows' rules: `versioning-and-releases.md`. The site's side:

- `tools/make_pages.py` env: `BLN_DEV_PKG`, `BLN_DEV_VERSION` (`X.Y.Z.N`), `BLN_DEV_COMMIT` (full sha),
  `BLN_DEV_DATE`, `BLN_REL_DATE`. It checks the dev package's identity is `FM-1_8` + 9 digits. It writes
  `firmware/index.html` (Download page: a Release card, and a Dev card that is hazard-striped and marked Unstable),
  `firmware/channels.json` (`{release:{version,version_shown,file,size,sha256,date}, dev:{...,commit}|null}`),
  `install/` (release) and `install/dev/` (dev; with no dev package, the release again, "Dev · same as X"), and a
  "Firmware: Release X | Dev · main sha" switch (`emu_switch(..., what="Firmware")`). The landing page's Download
  card points at `firmware/`.
- The installer's meta has `channel` ("release" | "dev") and `commit` (sha7). `channel: "dev"` shows the framed
  `devwarn` text (en and ja). `meta` is declared before `applyLang()`, which reads it.
- Check locally: as above, plus a stand-in dev package. Copy the release `.fwsc` and rewrite its identity markers
  (`raw[i*BLK+KEEP] = ord(id[i])+i+1`, 0x7D past the end; see `web/make_site.py`) to `FM-1_8000009003`, then
  pass `BLN_DEV_PKG=build/bln-0.0.9.3.fwsc BLN_DEV_VERSION=0.0.9.3 BLN_DEV_COMMIT=$(git rev-parse HEAD)`.
