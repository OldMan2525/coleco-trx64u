#!/usr/bin/env python3
"""Register the ColecoVision core (id coleco) in a TRX64U-MultiCore checkout (release 0.2.0 layout). Idempotent: every edit is
matched exactly once, and an edit that is already there is skipped. Run from the repo root: python3 cores/coleco/register_coleco.py"""
import os, re, sys

def rw(path, old, new, after=True, marker=None):
    """insert `new` after (or replace when after=False) the one occurrence of `old`; skip if `marker` (default new) is present"""
    s = open(path).read()
    if (marker or new) in s:
        print('  = %s (already)' % path)
        return
    n = s.count(old)
    if n != 1:
        sys.exit('register_coleco: %s: %r found %d times (expected 1)' % (path, old[:70], n))
    s = s.replace(old, old + new if after else new)
    open(path, 'w').write(s)
    print('  + %s' % path)

def rw_lines(path, must, anchor, ins, minimum=1):
    """in every line containing all strings of `must`, insert `ins` after the first `anchor`, unless the line already has `ins`"""
    lines = open(path).read().split('\n')
    done = 0
    for i, ln in enumerate(lines):
        if all(m in ln for m in must) and ins.strip() not in ln.split():
            if anchor not in ln:
                sys.exit('register_coleco: %s:%d has no %r' % (path, i + 1, anchor))
            lines[i] = ln.replace(anchor, anchor + ins, 1)
            done += 1
    have = sum(1 for ln in lines if all(m in ln for m in must) and ins.strip() in ln.split())
    if have < minimum:
        sys.exit('register_coleco: %s: only %d lines with %r' % (path, have, must))
    open(path, 'w').write('\n'.join(lines))
    print('  %s %s (%d lines)' % ('+' if done else '=', path, have))

if not os.path.isfile('cores/apple2/layer2_apple2.v'):
    sys.exit('register_coleco: run from the TRX64U-MultiCore repo root')

rw('coreapp/cores/cores.h', 'extern const CoreDesc c264_desc;\n', 'extern const CoreDesc coleco_desc;\n')
rw('coreapp/src/table.cc', '    &c264_desc,\n', '    &coleco_desc,\n')
rw('host-app/target/u64ii/riscv/coreapp/Makefile', '\t\t\tc264.cc \\\n', '\t\t\tcoleco.cc \\\n')
rw('tools/build_coreapp.sh', 'vc20 c264 pet c128 c64scpu amiga diag}', 'vc20 c264 coleco pet c128 c64scpu amiga diag}', after=False)
rw('ci/trxapps.sh', 'vc20 c264 pet amiga ddt_mandel ddt_novic diag}', 'vc20 c264 coleco pet amiga ddt_mandel ddt_novic diag}', after=False)
rw('tools/check_core_id.py', '         ("cores/c264/rtl/trx/c264_regs.v", "coreapp/cores/c264.cc"),\n',
   '         ("cores/coleco/rtl/trx/coleco_regs.v", "coreapp/cores/coleco.cc"),\n')
rw('tests/coreapp/cores.txt', 'c264: c264.cc c264_regs.h\n', 'coleco: coleco.cc coleco_regs.h\n')
rw('tests/coreapp/test_desc.cc', '&vc20_desc, &c264_desc, ', '&coleco_desc, ', marker='&coleco_desc, ')
rw('tests/coreapp/test_desc.cc', '    golden(&c264_desc, "c264");\n', '    golden(&coleco_desc, "coleco");\n')
# every test unit that links the whole table (table.cc) or lists every descriptor next to desc_check.cc
rw_lines('tests/coreapp/run.sh', ['desc_check.cc', ' c264.cc'], ' c264.cc', ' coleco.cc', minimum=1)
rw_lines('tests/coreapp/run.sh', [' table.cc ', ' c264.cc'], ' c264.cc', ' coleco.cc', minimum=1)
rw('host/layers.txt', 'cores/apple2/sim\n', 'cores/coleco/sim\n')
rw('LICENSING.md', '| Apple //e (NanoApple2) |',
   '| ColecoVision (MiSTer-devel ColecoVision_MiSTer: fpgacolecovision, T80, vdp18, SN76489, YM2149) | `cores/coleco/rtl` | BSD-style, as declared in each file (Arnim Laeuger: cv_*, vdp18; the T80 authors; Matthew Hagerty: SN76489, YM2149); glue written for this project | rtl/NOTICE |\n| Apple //e (NanoApple2) |',
   after=False, marker='cores/coleco/rtl')
s = open('LICENSING.md').read()
if '| ColecoVision (MiSTer' in s and '| Apple //e (NanoApple2) |' not in s:
    sys.exit('register_coleco: LICENSING.md lost the Apple row')
print('register_coleco: done. Not edited (see README_coleco.txt): PROVENANCE.md, CORES.md, docs/manual/12-roms.md, tools/release_notes_mc.py,'
      ' tools/core_logos/build.py, host-app/software/hostapp/romreq_table.inc (gen_romreq), goldens (UPDATE_GOLDEN=1), tools/d24_ledger.txt (Alex).')
