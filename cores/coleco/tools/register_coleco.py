#!/usr/bin/env python3
"""Turns the ColecoVision of a TRX64U-MultiCore 0.3.3 tree (tag v0.3.3, 4bcf94c0; there a DFX core, T281) into the LARGE core of this overlay
(Jondalar/TRX64U-MultiCore#372: ColecoVision goes back to its author as a large core in its own repository).
Run from the root of the tree the overlay was copied into:  python3 cores/coleco/tools/register_coleco.py
Idempotent: an edit already made is skipped; otherwise it must match exactly once (else the script stops naming the file and the text, and writes nothing).
ColecoVision is already registered in v0.3.3 (check_core_id, romreq_table, logos, release notes, LICENSING, PROVENANCE, manual): those rows stay. Edits:
  1. remove cores/coleco/core.toml and cores/coleco/core_sources.tcl (the DFX descriptor and recipe; the overlay's cp -r cannot delete them):
     cores/coleco/mono/core.toml is the core's only descriptor (delivery cfw, lane large-coleco)
  2. host/layers.txt   ignore: cores/coleco/sim -> cores/coleco (a large core is in no layer key, as cores/pet)
  3. ci/sims.lane      the benches coleco_pad and coleco_boot: core:coleco -> large:coleco
cores/coleco/mono/host is made by tools/gen_mono.py (run it with --check after this script)."""
import os
import sys

ME = "register_coleco"
PENDING = {}
REMOVE = []


def cur(path):
    if path in PENDING:
        return PENDING[path]
    with open(path, encoding="utf-8", newline="") as f:
        return f.read()


def sub(path, old, new):
    t = cur(path)
    if new in t and old not in t:
        return
    if t.count(old) != 1:
        sys.exit("%s: %s: %r matched %d times (want 1)" % (ME, path, old, t.count(old)))
    PENDING[path] = t.replace(old, new)


if not os.path.isfile("tools/core_toml.py") or not os.path.isfile("host/layers.txt"):
    sys.exit("%s: run from the root of the TRX64U-MultiCore tree (v0.3.3)" % ME)
for p in ("cores/coleco/mono/core.toml", "cores/coleco/mono/build_mono.tcl", "cores/coleco/mono/avid_pins.xdc", "cores/coleco/mono/host/FROM",
          "cores/coleco/app/sdk.toml", "cores/coleco/layer2_coleco.v"):
    if not os.path.isfile(p):
        sys.exit("%s: missing %s (overlay not copied in?)" % (ME, p))

for p in ("cores/coleco/core.toml", "cores/coleco/core_sources.tcl"):
    if os.path.exists(p):
        REMOVE.append(p)
sub("host/layers.txt", "\ncores/coleco/sim\n", "\ncores/coleco\n")
sub("ci/sims.lane", "\ncoleco_pad: core:coleco\n", "\ncoleco_pad: large:coleco\n")
sub("ci/sims.lane", "\ncoleco_boot: core:coleco\n", "\ncoleco_boot: large:coleco\n")

for p in REMOVE:
    os.remove(p)
for p in sorted(PENDING):
    with open(p, "w", encoding="utf-8", newline="") as f:
        f.write(PENDING[p])
done = REMOVE + sorted(PENDING)
print("changed:" if done else "no changes", *done, sep="\n  ")
