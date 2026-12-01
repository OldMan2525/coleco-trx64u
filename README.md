# ColecoVision / Sega SG-1000 for TRX64U-MultiCore

ColecoVision (and Sega SG-1000) core for the "TRX64U-MultiCore" host by Alex Damhuis (Jondalar), ported from
[ColecoVision_MiSTer](https://github.com/MiSTer-devel/ColecoVision_MiSTer). Notes: [`cores/coleco/PORTING_NOTES.txt`](cores/coleco/PORTING_NOTES.txt).

**Status: experimental, not yet tested on hardware** (simulation only; Vivado synthesis and board test pending).

## Install
Download `coleco.cor` from the [Releases](../../releases/latest) page and copy it to the stick as the host instructs
(TODO(user): confirm the folder and the host's install steps). Use System Mode NTSC.

## BIOS and cartridges (not included)
No ROM or BIOS is in this repository or in the `.cor`. You must supply the 8 KB ColecoVision BIOS (8192 bytes) yourself, named one of
`coleco.rom`, `colecovision.rom`, `bios.col`, `colecobios.rom`, `boot.rom`, in the core's ROM folder on the stick
(TODO(user): confirm exact folder, presumably `cores/coleco/roms/` as for other cores). Cartridges are loaded from the core's Library.

## Build
Layer-2 (DFX) core built inside the host project, see [`docs/host-integration.md`](docs/host-integration.md). No host files are copied here.

## Versioning
Tag `vX.Y.Z` = built and tested against host `X.Y.Z`. Host upgrades get a branch (`host-X.Y.Z`) and a tag in this repo;
pre-releases use `vX.Y.Z-rc.N`.

## Credits and licence
See [CREDITS.md](CREDITS.md), [NOTICE](cores/coleco/rtl/NOTICE) and [PROVENANCE.md](PROVENANCE.md) (upstream URL and commit, header terms, changes and
sha256 of every pristine upstream file). Licence: **GPL-3.0-or-later** ([LICENSE](LICENSE)). The vendored console files carry BSD-style per-file headers
(GPL-compatible, kept as is); upstream's `cores/coleco/rtl/src/COPYING` (GPL-2.0) covers the MiSTer top level, which is not vendored; three glue files are
adapted from the host project's GPL-3.0-or-later `c264` core (Alex Damhuis confirmed their reuse under GPL-3.0-or-later). Every vendored file keeps its own notice.

## No ROMs
`tools/check_no_roms.sh` checks that no ROM content is tracked (run it before every release and on every `.cor`). It passes on this tree.
Rights holders who see a problem with any part listed here: please contact us, and we remove the part concerned.
