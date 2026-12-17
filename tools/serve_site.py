#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The BLN-1 site on this computer, for development (tools/serve_site.sh builds it, then starts this):

127.0.0.1 only (Chrome allows Web MIDI with SysEx there, as on https; it still asks). The pages tools/make_pages.py
wrote are in build/pages. These are read from the checkout on each request, so a refresh shows an edit:

  /bln1.css                         web/bln1.css
  /studio/                          web/bln_studio.html and the modules beside it (web/*.js)
  /sets/                            web/bln1_sets.html and its modules; the ready-made sets from sets/
  /emu/                             web/emu/index.html, web/emu/worklet.js, web/*.js; amb.wasm and reader/ from build/emu
  /emu/dev/amb.wasm, worklet.js     the newer of build/emu-dev and build/emu (Studio hears this one first); worklet.js from web/emu/

The manual, guide, landing page, installer and cheat sheets stay as make_pages wrote them: run serve_site.sh again
after changing those. Every answer is Cache-Control: no-store.
  tools/serve_site.py PORT
  tools/serve_site.py --pick-pkg          a release .fwsc already in build/, or exit 2
  tools/serve_site.py --describe-pkg FILE its version, if it is a release package
"""
import posixpath
import re
import socketserver
import sys
import urllib.parse
from http.server import HTTPServer, SimpleHTTPRequestHandler
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
WEB = ROOT / "web"
SETS = ROOT / "sets"
PAGES = ROOT / "build" / "pages"
EMU = ROOT / "build" / "emu"
EMU_DEV = ROOT / "build" / "emu-dev"
sys.path.insert(0, str(WEB))
from make_site import product_of  # noqa: E402


def under(base, rel):
    """rel (a URL path) under base, never above it"""
    parts = [p for p in rel.split("/") if p and p not in (".", "..")]
    return Path(base, *parts)


def newer_wasm():
    """Studio asks for emu/dev first. Prefer whichever local build is newer, else the release emulator in build/emu."""
    cands = [p for p in (EMU_DEV / "amb.wasm", EMU / "amb.wasm") if p.is_file()]
    if not cands:
        return EMU / "amb.wasm"
    return max(cands, key=lambda p: p.stat().st_mtime)


def resolve(rel):
    """a URL path to the file to send (a directory is left for the handler's index.html)"""
    if rel in ("", "/"):
        return PAGES / "index.html"
    if rel == "/bln1.css":
        return WEB / "bln1.css"
    if rel in ("/studio", "/studio/", "/studio/index.html"):
        return WEB / "bln_studio.html"
    if rel.startswith("/studio/"):
        name = rel[len("/studio/"):]
        live = WEB / name
        return live if live.is_file() else under(PAGES / "studio", name)
    if rel in ("/sets", "/sets/", "/sets/index.html"):
        return WEB / "bln1_sets.html"
    if rel.startswith("/sets/"):
        name = rel[len("/sets/"):]
        live = WEB / name
        if live.is_file():
            return live
        data = under(SETS, name)
        return data if data.is_file() else under(PAGES / "sets", name)
    if rel == "/emu/dev" or rel.startswith("/emu/dev/"):
        name = "" if rel == "/emu/dev" else rel[len("/emu/dev/"):]
        if name in ("", "index.html"):
            return PAGES / "emu" / "dev" / "index.html"
        if name == "worklet.js":
            return WEB / "emu" / "worklet.js"
        if name == "amb.wasm":
            return newer_wasm()
        live = WEB / name
        if live.is_file():
            return live
        built = under(EMU_DEV if (EMU_DEV / "amb.wasm").is_file() else EMU, name)
        return built if built.is_file() else under(PAGES / "emu" / "dev", name)
    if rel == "/emu" or rel.startswith("/emu/"):
        name = "" if rel == "/emu" else rel[len("/emu/"):]
        if name in ("", "index.html"):
            return WEB / "emu" / "index.html"
        if name == "worklet.js":
            return WEB / "emu" / "worklet.js"
        if name == "amb.wasm":
            return EMU / "amb.wasm"
        live = WEB / name
        if live.is_file():
            return live
        built = under(EMU, name)
        return built if built.is_file() else under(PAGES / "emu", name)
    if rel.startswith("/words/"):
        live = under(WEB / "words", rel[len("/words/"):])
        if live.is_file():
            return live
    return under(PAGES, rel)


def release_in(path):
    """(path, version) when path is a release package (identity FM-1_8XXYYZZ), else None"""
    p = Path(path)
    if not p.is_file():
        return None
    ver = p.name[len("bln-"):-len(".fwsc")] if p.name.startswith("bln-") and p.name.endswith(".fwsc") else ""
    if not re.fullmatch(r"\d+\.\d+\.\d+", ver):
        return None
    raw = p.read_bytes()
    if not re.fullmatch(r"FM-1_8\d{6}", product_of(raw)) or b"FELUCCA-LOADER-1" not in raw:
        return None
    return p, ver


def pick_pkg():
    """the newest release package sitting in build/ (not build/pages)"""
    build = ROOT / "build"
    found = []
    if build.is_dir():
        for p in build.glob("bln-*.fwsc"):
            got = release_in(p)
            if got:
                found.append((p.stat().st_mtime, got))
    if not found:
        return None
    found.sort(reverse=True)
    return found[0][1]


class Handler(SimpleHTTPRequestHandler):
    extensions_map = dict(SimpleHTTPRequestHandler.extensions_map, **{
        ".wasm": "application/wasm", ".js": "text/javascript", ".mjs": "text/javascript",
        ".json": "application/json", ".bln1": "application/octet-stream", ".svg": "image/svg+xml"})

    def translate_path(self, path):
        rel = posixpath.normpath(urllib.parse.unquote(path.split("?", 1)[0].split("#", 1)[0]))
        if not rel.startswith("/"):
            rel = "/" + rel
        return str(resolve("/" if rel == "/." else rel))

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")
        SimpleHTTPRequestHandler.end_headers(self)


class Server(socketserver.ThreadingMixIn, HTTPServer):
    daemon_threads = True
    allow_reuse_address = True


def serve(port):
    if not (PAGES / "index.html").is_file():
        raise SystemExit("serve_site: no build/pages: run tools/serve_site.sh (without --no-build)")
    try:
        httpd = Server(("127.0.0.1", port), Handler)
    except OSError as e:
        raise SystemExit("serve_site: 127.0.0.1:%d: %s" % (port, e))
    sounds = (PAGES / "sounds" / "index.html").is_file()
    print("BLN-1 site:  http://127.0.0.1:%d/" % port)
    print("Studio:      http://127.0.0.1:%d/studio/" % port)
    print("web/ is read on each request (Studio, Sets, bln1.css, the emulator page).")
    print("The manual, guide, installer and landing page are build/pages: run tools/serve_site.sh again after editing them.")
    if not (EMU / "amb.wasm").is_file():
        print("(no build/emu/amb.wasm: Studio's Play and the emulator find nothing)")
    if not sounds:
        print("(no Sounds page in this build: tools/serve_site.sh --sounds)")
    print("(open it in Chrome or Edge; Ctrl-C stops; nothing is published)")
    sys.stdout.flush()
    try:
        httpd.serve_forever()
    except KeyboardInterrupt:
        print()


def main(argv):
    if len(argv) >= 2 and argv[1] == "--pick-pkg":
        got = pick_pkg()
        if not got:
            sys.exit(2)
        print(got[0])
        print(got[1])
        return
    if len(argv) >= 2 and argv[1] == "--describe-pkg":
        if len(argv) != 3:
            raise SystemExit("serve_site: --describe-pkg FILE")
        got = release_in(argv[2])
        if not got:
            raise SystemExit("serve_site: %s is not a release package (bln-X.Y.Z.fwsc, identity FM-1_8XXYYZZ)" % argv[2])
        print(got[0].resolve())
        print(got[1])
        return
    if len(argv) != 2 or not argv[1].isdigit():
        raise SystemExit(__doc__)
    serve(int(argv[1]))


if __name__ == "__main__":
    main(sys.argv)
