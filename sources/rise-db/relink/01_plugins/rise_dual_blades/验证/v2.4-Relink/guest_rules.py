"""Run W11 policy tests against the generated menu without launching Relink."""
from pathlib import Path
import os
import shutil
import subprocess
import sys
import tempfile

here = Path(__file__).resolve().parent
db = here.parents[1]
sys.path.insert(0, str(db))
import port

root = Path(sys.argv[1]).resolve()
if not (root / '.mhgu-task').is_file():
    raise ValueError('Pass an isolated work.py task directory')
cc = os.environ.get('CC') or shutil.which('clang') or shutil.which('gcc')
if not cc:
    raise SystemExit('Set CC to a native Clang or GCC executable')

with tempfile.TemporaryDirectory(dir=root, prefix='db-guest-') as tmp:
    run = Path(tmp)
    port.settings(run)
    style = port.code(run / 'db_style.h')
    # Only GU-specific drawing, I/O, collision objects and callbacks are mocked.
    # Use actual generated labels, settings, policy, and Hunter Art handlers.
    (run / 'fixture.inc').write_text('\n'.join([
        port.part(port.code(run / 'db_options.h'), 'enum {', 'static void book_pick('),
        style[:style.index('#include "hm_menu_start.h"')],
        port.part(port.code(run / 'hm_menu_start.h'), 'enum { MENU_PAD', 'static bool installed'),
        port.code(run / 'hm_native_arts.h').split('static void install_quest_arts(')[0],
        port.part(style, '#include "db_talent_menu.inc"', '#include "hm_menu_draw.h"'),
        port.part(port.code(db / 'redirection.inc'), 'static bool redirect_window(', 'static Word redirect_source('),
        port.code(db / 'db_gear.inc'),
        port.part(port.code(db / 'db_offense.inc'), 'static unsigned db_scaled_element(', '/* 176da8'),
        port.part(port.code(db / 'combat.inc'), 'static float __attribute__', 'static unsigned next_strike;')
            .replace('__attribute__((pcs("aapcs-vfp"))) ', ''),
    ]), encoding='utf-8')
    exe = run / ('guest_rules.exe' if os.name == 'nt' else 'guest_rules')
    subprocess.run([cc, '-std=c11', '-O2', '-fno-strict-aliasing', '-Wall', '-Werror',
                    '-Wno-unused-function', '-Wno-unused-variable', '-I', str(db), '-I', str(run),
                    str(here / 'guest_rules.c'), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
