# shellcheck shell=bash
# The units of coleco (T281): tests/coreapp/run.sh sources this file at its end, with every variable and function of the shared harness set; the test programs, sources and headers of this
# folder win over the shared ones for this app (CORE_TESTS, find_src, tpath).
TESTS_COLE="$ROOT/cores/coleco/app/tests"
own_drv_dir coleco "$T/coletab" || { echo "coreapp: the ColecoVision's driver table was not generated" >&2; exit 1; }   # coleco_regs.h names the registers through it
COLELIB="$ROOT/cores/coleco/app/lib"   # the ColecoVision's library lives in its own repository part (cores/coleco/app/lib), not in coreapp/cores
# The ColecoVision is its own app (cores/coleco/app). coleapp CMD... builds like apple2app, with its library (APPLIB: first in the lookup), its table and TEST_APP_COLECO: its units are in the group coleco.
INC_COLE=(-DTEST_APP_COLECO=1 -I"$TESTS_COLE" -DGOLDEN_DIR=\"$TESTS_COLE/golden\" -I"$COLELIB" -I"$T/coletab/drv")
for i in "${INC[@]}"; do case "$i" in "-I$T/drv"|-DGOLDEN_DIR=*) ;; *) INC_COLE+=("$i") ;; esac; done
coleapp() { local INC=("${INC_COLE[@]}") CORE_TESTS="$TESTS_COLE" CA_APP=coleco APPLIB="$COLELIB"; "$@"; }
# T281: the ColecoVision's units built as its app (coleapp: its library and its own table, the group coleco) - the units its TOML B (cores/coleco/app/sdk.toml) names for the steps 2 and 8 to 10 of its lane.
COLES="coleco.cc coleco_zip.cc coleco_tinfl.c $BASEL"
coleapp run coleco test_coleco.cc $COLES
COLED="desc_check.cc overlay.cc descrec.cc $COLES"
coleapp run coleco_memops test_memops.cc $SVC $COLED
RARGS="$BUN/app" coleapp run coleco_descgen test_descgen.cc compiled_table.cc screensvc.cc libfiles.cc libmenu.cc bundle.cc mediumwait.cc libload.cc libscan.cc instfiles.cc instcore.cc start.cc handover.cc menuctl.cc picklist.cc filemgr.cc menukeytab.cc menuflows.cc menuvlist.cc lineedit.cc menutree.cc freeze.cc $COLED
# the ColecoVision's row of the ROM table, built from its descriptor. The host's own table (host/app/lib/romreq_table.inc) has no row of this core since MultiCore 0.3.5 (T315: the host reads
# the .cor's description record), so the row is compared with this folder's golden/romreq_coleco.txt (UPDATE_GOLDEN=1 writes it)
t_romreq_coleco() {
  local INC=("${INC_COLE[@]}") CORE_TESTS="$TESTS_COLE" APPLIB="$COLELIB"
  build "$T/gen_romreq_coleco" "$TESTS_COLE/gen_romreq.cc" $COLED
  "$T/gen_romreq_coleco" | { grep -v '^//' || true; } > "$T/romreq_coleco.inc"
  [ -z "${UPDATE_GOLDEN:-}" ] || cp "$T/romreq_coleco.inc" "$TESTS_COLE/golden/romreq_coleco.txt"
  [ -s "$T/romreq_coleco.inc" ] && diff "$TESTS_COLE/golden/romreq_coleco.txt" "$T/romreq_coleco.inc" || { echo "coleco_romreq: the ROM row differs from golden/romreq_coleco.txt" >&2; exit 1; }
  echo "test coleco_romreq: PASS"
  return 0
}
if ca_in coleco && ca_unit coleco_romreq; then t_romreq_coleco; PASS=$((PASS + 1)); fi
# the ColecoVision's cases of the shared tests (TEST_APP_COLECO), built as its app
COLEM="menuctl.cc picklist.cc filemgr.cc menukeytab.cc menuflows.cc menuvlist.cc lineedit.cc menutree.cc libfiles.cc"
COLEDM="$COLED $COLEM"
RARGS="$T/bundles/desc_own.bin" coleapp run coleco_desc test_desc.cc $COLEDM
coleapp run coleco_hotkeys test_hotkeys.cc $COLEDM
coleapp run coleco_joyswap test_joyswap.cc $COLED
# the cartridge slot kept in the .cfg and restored before the release, a missing medium left empty with a note (T180 D2/D5)
coleapp run coleco_mounts test_media_mounts_engines.cc $COLEDM start.cc handover.cc
# every key of its menu (its own goldens golden/keywalk_coleco.txt, ids_coleco.txt) and the reach of its declaration over the API
RARGS="$BUN/desc_own.bin" coleapp run coleco_keywalk test_keywalk.cc libfiles.cc instfiles.cc instcore.cc $COLEDM
coleapp run coleco_uicover test_uicover.cc uiapp.cc libfiles.cc $SVC $COLEDM
