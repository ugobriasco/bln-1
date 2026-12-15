#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""(BLN-1, Ugo's catalog) The Berlin presets as two ready-made sets, from the recipes the firmware has (amb.c's PIECES,
as the release builds them; printed by the engine itself, not copied here):
  berlin-1.bln1  "Berlin 1": the eight in the slots by default (Ufer .. Hart): the FM-1's own pieces back
  berlin-2.bln1  "Berlin 2": the other four (Frost, Dunkel, Spaeti, Rost), recipes 8 to 11
  hauptraum.bln1    (Ugo's, 2026-12-11: BLN-1's own sets, not DUB-1's) "Hauptraum", the main room at peak time:
                    Klettern, Raster, Stahl, Rost, Tresor, Hart, 128 up to 142 BPM; Set mode, Transition Mix 16
  morgengrauen.bln1 "Morgengrauen", the closing hours into the morning: Floss, Spaeti, Frost, Dunkel, Ufer, 124 up
                    to 130 BPM (Ugo's, 2026-12-14: Floss opens it; a set never slows down); Set mode, Transition Mix 16. These two are the sets a new FM-1 comes with
                    (tools/gen_sets.py), made from Berlin 1 and 2 as the Sets page's Make a set would (bln1_set.py)
Each piece is its recipe as it is, never changed; Berlin 1 and 2 Endless, LP. Made on a set the FM-1 already reads (dub1/the-pieces.bln1,
format 37: its 170 values are the recipes' own), so the layout is the firmware's; written as format 45 when a piece uses a
ping voice 45 added (the rest of its values 0, as the firmware reads them).
    tools/make_berlin_sets.py [SETS_DIR]"""
import subprocess
import sys
import tempfile
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
PVOICE, NPAR45 = 33, 236                         # (amb.h's P_PVOICE; format 45's P_NPARAMS)
sys.path.insert(0, str(SRC / "tools"))
import bln1_container as D  # noqa: E402
import bln1_set as S  # noqa: E402

# (name, file, [(Berlin set 1 or 2, its piece 0..)]): the Set-mode sets, in their playing order
SETS = [("Hauptraum", "hauptraum.bln1", [(1, 1), (1, 5), (1, 6), (2, 3), (1, 4), (1, 7)]),
        ("Morgengrauen", "morgengrauen.bln1", [(1, 2), (2, 2), (2, 0), (2, 1), (1, 0)])]

PROG = r'''
#include <stdio.h>
#include "amb.h"
void en_midi_out(uint32_t a, uint32_t b, uint32_t c) { (void)a; (void)b; (void)c; }
int main(void)
{
    int16_t par[P_NPARAMS];
    uint16_t pool;
    for (int k = 0; k < EN_NRECIPES; k++) {
        en_piece(k, par, &pool);
        printf("%s\t%u", en_piece_name(k), pool);
        for (int i = 0; i < P_DSND; i++)
            printf(" %d", par[i]);
        printf("\n");
    }
    return 0;
}
'''


def recipes():
    with tempfile.TemporaryDirectory() as t:
        c, exe = Path(t) / "r.c", Path(t) / "r"
        c.write_text(PROG)
        subprocess.run(["cc", "-std=c99", "-DEN_HOST", "-I", str(SRC / "firmware/src/dsp"), str(c),
                        str(SRC / "firmware/src/dsp/amb.c"), "-lm", "-o", str(exe)], check=True)
        out = subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout
    rs = []
    for line in out.splitlines():
        name, rest = line.split("\t")
        pool, *par = map(int, rest.split())
        rs.append((name, pool, par))
    return rs


def make(rs, idx, name, template):
    c = D.parse(template)
    meta = next(ch for ch in c["chunks"] if ch["id"] == b"META")
    glob = next(ch for ch in c["chunks"] if ch["id"] == b"GLOB")
    piec = [ch for ch in c["chunks"] if ch["id"] == b"PIEC"]
    if len(rs[0][2]) != len(piec[0]["par"]):
        raise SystemExit("make_berlin_sets: the template's values aren't the recipes' count")
    meta["name"] = D.name_field(name)
    chunks = [meta]
    first = rs[idx[0]]
    glob.update(piece=0, setlen=len(idx), trans=0, pool=first[1], par=list(first[2]))
    chunks.append(glob)
    for slot, r in enumerate(idx):
        p = dict(piec[0])
        n, pool, par = rs[r]
        p.update(index=slot, recipe=r, pool=pool, par=list(par), pings_ok=0, seed=0, name=D.name_field(n),
                 pings=bytes(len(piec[0]["pings"])))
        chunks.append(p)
    c["chunks"] = chunks
    c["header"]["npieces"] = len(idx)
    if any(rs[r][2][PVOICE] >= 5 for r in idx):   # (format 45: a ping voice past Drop, in no older format: today's
        c["header"]["format"] = 45               # values all, the rest 0 as the firmware reads them)
        for ch in [glob] + chunks[2:]:
            ch["par"] = ch["par"] + [0] * (NPAR45 - len(ch["par"]))
            if "nparams" in ch:
                ch["nparams"] = NPAR45
    return D.build(c)


def main(out_dir):
    rs = recipes()
    if len(rs) != 12:
        raise SystemExit(f"make_berlin_sets: {len(rs)} recipes, not the Berlin twelve")
    template = (SRC / "sets" / "bln1" / "the-pieces.bln1").read_bytes()
    for fn, name, idx in (("berlin-1.bln1", "Berlin 1", range(8)), ("berlin-2.bln1", "Berlin 2", range(8, 12))):
        b = make(rs, list(idx), name, template)
        c = D.parse(b)                            # (read back as the FM-1 would: a SET)
        assert c["header"]["kind"] == 2 and c["header"]["npieces"] == len(idx)
        (Path(out_dir) / fn).write_bytes(b)
        print(f"{fn}: {name}: {', '.join(rs[i][0] for i in idx)} ({len(b)} B)")
    src = {k: S.read_source((Path(out_dir) / f"berlin-{k}.bln1").read_bytes()) for k in (1, 2)}
    for name, fn, picks in SETS:
        b = S.make_set([(src[k], i, None) for k, i in picks], name=name, mode=S.MODES.index("set"),
                       trans=S.TRANS.index("mix16"), base=src[1])
        c = D.parse(b)
        assert c["header"]["kind"] == 2 and c["header"]["npieces"] == len(picks)
        (Path(out_dir) / fn).write_bytes(b)
        print(f"{fn}: {name}: {', '.join(D.name(ch['name']) for ch in c['chunks'] if ch['id'] == b'PIEC')} ({len(b)} B)")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else SRC / "sets")
