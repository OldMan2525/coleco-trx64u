# Building inside TRX64U-MultiCore

This is a DFX (layer-2) core built by the host project, which is not part of this repository.
Use a checkout of https://github.com/Jondalar/TRX64U-MultiCore at the host version you target (the port was made on release 0.2.0), then:

1. Copy `cores/coleco/`, `coreapp/cores/coleco.cc`, `coreapp/cores/coleco_regs.h` and `tests/coreapp/golden/menu_coleco.txt` into it (same paths).
2. From the host checkout root run `python3 cores/coleco/register_coleco.py` (idempotent; registers the core in cores.h, table.cc, the coreapp
   Makefile, build_coreapp.sh, ci/trxapps.sh, check_core_id.py, tests/coreapp/*, host/layers.txt where it applies).
   Items it does not script are listed in `cores/coleco/PORTING_NOTES.txt` (ROM table, logo, manual).
3. Build with the host's normal core build (Vivado 2024.1): `build_core.sh coleco`; out-of-context synth check: `cores/coleco/synth_check.tcl`.
   Descriptor: `cores/coleco/core.toml`.

TODO(user): confirm the registration script still matches the host version you tag.
