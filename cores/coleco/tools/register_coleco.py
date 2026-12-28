#!/usr/bin/env python3
"""Registers the ColecoVision large core in a TRX64U-MultiCore 0.3.10 tree (tag v0.3.10, 2395b4d8). (For host 0.3.3 use the overlay at its tag v0.3.3: that form
also removed MultiCore's DFX ColecoVision, which left MultiCore in 0.3.5, T315.)
Run from the root of the tree the overlay was copied into:  python3 cores/coleco/tools/register_coleco.py
Idempotent: an edit already made is skipped; otherwise its anchor must match exactly once (else the script stops naming the file and the text, and writes nothing).
One edit:
  host/layers.txt   ignore: cores/coleco (a large core is in no layer key; ci/layers_check.sh wants every tracked file of cores/ in exactly one section)
Nothing else names the core: tools/core_toml.py finds cores/coleco/mono/core.toml by itself (lane large-coleco), and the released cores live in their own repositories.
cores/coleco/mono/host is made by tools/gen_mono.py (run it with --check after this script)."""
import os
import sys

ME = "register_coleco"
ANCHOR, LINE = "\ncores/diag\n", "cores/coleco\n"

if not os.path.isfile("tools/core_toml.py") or not os.path.isfile("host/layers.txt"):
    sys.exit("%s: run from the root of the TRX64U-MultiCore tree (v0.3.10)" % ME)
if os.path.isdir("cores/pet") or os.path.exists("cores/coleco/core.toml"):
    sys.exit("%s: this tree has cores/pet or a DFX ColecoVision: it is a MultiCore before 0.3.8 (use the overlay's tag v0.3.3 for host 0.3.3)" % ME)
for p in ("cores/coleco/mono/core.toml", "cores/coleco/mono/build_mono.tcl", "cores/coleco/mono/avid_pins.xdc", "cores/coleco/mono/host/FROM",
          "cores/coleco/app/sdk.toml", "cores/coleco/app/desc.toml", "cores/coleco/app/gateware.toml", "cores/coleco/layer2_coleco.v"):
    if not os.path.isfile(p):
        sys.exit("%s: missing %s (overlay not copied in?)" % (ME, p))

P = "host/layers.txt"
with open(P, encoding="utf-8", newline="") as f:
    t = f.read()
if "\n" + LINE in t:
    print("no changes")
else:
    if t.count(ANCHOR) != 1:
        sys.exit("%s: %s: %r matched %d times (want 1)" % (ME, P, ANCHOR, t.count(ANCHOR)))
    with open(P, "w", encoding="utf-8", newline="") as f:
        f.write(t.replace(ANCHOR, ANCHOR + LINE))
    print("changed:\n  " + P)
