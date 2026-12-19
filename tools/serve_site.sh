#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build the BLN-1 site and serve it on this computer, for development. Nothing is published.
#   tools/serve_site.sh [--port N] [--sounds] [--no-build] [--pkg FILE.fwsc]
# then, in Chrome or Edge:  http://127.0.0.1:8000/            the site
#                           http://127.0.0.1:8000/studio/     BLN Web Studio
# Ctrl-C stops it.
# The emulator is this checkout when emcc is on PATH (EMULATOR.md: source emsdk_env.sh); otherwise the latest
# GitHub Release's emulator, downloaded into build/emu. A release package (build/bln-X.Y.Z.fwsc, or that release's)
# is what the Download and Install pages serve. Studio, Sets, bln1.css and the emulator page are read from web/ on
# each request. The manual, guide, installer and landing page are generated into build/pages: run this again after
# changing them. --sounds adds the Sounds page (ffmpeg, and the host simulator: about a minute). --no-build only
# serves a site already built. --pkg names the release package instead of build/bln-*.fwsc or the GitHub Release.
set -e
cd "$(dirname "$0")/.."
PORT=8000
SOUNDS=0
BUILD=1
PKG=""
while [ $# -gt 0 ]; do
    case "$1" in
        --port) PORT="${2:?serve_site: --port needs a number}"; shift 2 ;;
        --port=*) PORT="${1#--port=}"; shift ;;
        --sounds) SOUNDS=1; shift ;;
        --no-build) BUILD=0; shift ;;
        --pkg) PKG="${2:?serve_site: --pkg needs a .fwsc}"; shift 2 ;;
        --pkg=*) PKG="${1#--pkg=}"; shift ;;
        -h|--help) sed -n '2,16p' "$0"; exit 0 ;;
        *) echo "serve_site: unknown argument: $1 (tools/serve_site.sh --help)"; exit 1 ;;
    esac
done
case "$PORT" in
    ''|*[!0-9]*) echo "serve_site: port must be a number"; exit 1 ;;
esac
PY="${PYTHON:-python3}"
[ -x .venv/bin/python ] && [ -z "${PYTHON:-}" ] && PY="$PWD/.venv/bin/python"

emu_stale() {
    [ -f build/emu/amb.wasm ] || return 0
    find firmware/src web/emu sets firmware/words.tsv -type f \
        \( -name '*.c' -o -name '*.h' -o -name '*.tsv' -o -name '*.bln1' -o -name '*.json' \) \
        -newer build/emu/amb.wasm -print -quit 2>/dev/null | grep -q .
}

ensure_font() {
    [ -f build/gen/felucca_font.h ] && return 0
    mkdir -p build/gen
    "$PY" -c 'import PIL' 2>/dev/null || {
        echo "serve_site: $PY has no Pillow (pip install Pillow). The emulator's screen font needs it."
        exit 1
    }
    if "$PY" -c 'import PIL.features,sys; sys.exit(0 if PIL.features.check("raqm") else 1)' 2>/dev/null; then
        "$PY" tools/gen_font.py build/gen/felucca_font.h >/dev/null
    else
        echo "serve_site: Pillow has no libraqm; digits on the emulated screen lose tabular widths (EMULATOR.md)"
        "$PY" tools/gen_font_noraqm.py tools/gen_font.py build/gen/felucca_font.h >/dev/null
    fi
}

release_tag() {
    command -v gh >/dev/null 2>&1 || {
        echo "serve_site: no gh, and no release package in build/. Put build/bln-X.Y.Z.fwsc there, or install the GitHub CLI (gh auth login)."
        exit 1
    }
    REL_TAG=$(gh release view --json tagName --jq .tagName) || {
        echo "serve_site: gh release view failed. From this checkout: gh auth login."
        exit 1
    }
    REL_VER="${REL_TAG#v}"
    case "$REL_VER" in
        *.*.*.*) echo "serve_site: latest GitHub release $REL_TAG is a dev build; need a release vX.Y.Z"; exit 1 ;;
    esac
}

ensure_pkg() {
    if [ -n "$PKG" ]; then
        INFO=$("$PY" tools/serve_site.py --describe-pkg "$PKG")
    elif INFO=$("$PY" tools/serve_site.py --pick-pkg); then
        :
    else
        release_tag
        echo "serve_site: downloading the release package $REL_TAG"
        mkdir -p build
        gh release download "$REL_TAG" --dir build --pattern "bln-$REL_VER.fwsc" --clobber
        INFO=$("$PY" tools/serve_site.py --pick-pkg) || {
            echo "serve_site: downloaded bln-$REL_VER.fwsc is not a release package"
            exit 1
        }
    fi
    PKG=$(printf '%s\n' "$INFO" | sed -n '1p')
    VER=$(printf '%s\n' "$INFO" | sed -n '2p')
    echo "serve_site: firmware $PKG ($VER)"
}

ensure_emu() {
    if command -v emcc >/dev/null 2>&1; then
        if emu_stale; then
            ensure_font
            echo "serve_site: building the emulator (this checkout)"
            sh web/emu/build.sh
        fi
        return 0
    fi
    if [ -f build/emu/amb.wasm ]; then
        echo "serve_site: no emcc; using the emulator already in build/emu (EMULATOR.md installs emcc to compile this checkout)"
        return 0
    fi
    release_tag
    echo "serve_site: no emcc; downloading the release emulator $REL_TAG"
    mkdir -p build
    gh release download "$REL_TAG" --dir build --pattern "bln-$REL_VER-emu.tar.gz" --clobber
    tar -xzf "build/bln-$REL_VER-emu.tar.gz" -C build
    [ -f build/emu/amb.wasm ] || { echo "serve_site: the release emulator has no amb.wasm"; exit 1; }
}

if [ "$BUILD" = 1 ]; then
    ensure_pkg
    ensure_emu
    if [ "$SOUNDS" = 1 ]; then
        unset BLN_NO_SOUNDS
    else
        BLN_NO_SOUNDS=1
        export BLN_NO_SOUNDS
    fi
    "$PY" tools/make_pages.py "$PKG" "$VER" build/pages
fi
exec "$PY" tools/serve_site.py "$PORT"
