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
