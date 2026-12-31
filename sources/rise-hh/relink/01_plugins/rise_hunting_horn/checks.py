"""Targeted host-side tests against the compiled command tables and production headers."""
from source import HERE,sys,task
import subprocess,shutil
from pathlib import Path

def check(d):
    cc='clang'
    guest=(HERE/'horn.c').read_text(encoding='utf8')
    host=(HERE/'native.c').read_text(encoding='utf8')
    body=guest[guest.index('struct Strike'):guest.index('#include "motion.h"')]
    move=guest[guest.index('static const struct Move *move('):guest.index('static bool drawn')]
    rollback=host[host.index('static int release_patch('):host.index('static int menu_open;')]
    (d/'check_defs.h').write_text(body+'\n#include "moves.h"\n'+move+'\n'+rollback,encoding='utf8')
    subprocess.run([cc,'-std=c11','-O2','-Wall','-Werror','-I',HERE,'-I',d,HERE/'check.c','-o',d/'check.exe'],check=True)
    result=subprocess.run([d/'check.exe'],stdout=subprocess.PIPE,text=True,check=True)
    print(result.stdout,end='')
    (d/'offline.txt').write_text(result.stdout,encoding='utf8')

def check_bridge(d,panel=False):
    from source import ROOT
    SDK=ROOT/'.tools/relink-runtime-sdk/1.0-preview-abi17-992/runtime'
    cc='clang'
    name='panel' if panel else 'bridge'
    if panel:
        hud=(HERE/'native_hud.inc').read_text(encoding='utf8')
        memory=(HERE.parent/'rise_switch_axe/runtime/memory.inc').read_text(encoding='utf8')
        bridge='\n'.join((memory[memory.index('static int transfer('):memory.index('static void copy_mem(')],
                         memory[memory.index('static const char *guest_str'):memory.index('static uint32_t LD32(')],
                         hud[hud.index('static unsigned cycle_choice('):hud.index('#define U(')],
                         hud[hud.index('typedef int (*HornPanelFocus)'):hud.index('static int setup_hud(')]))
    else:
        host=(HERE/'native.c').read_text(encoding='utf8')
        bridge=host[host.index('enum { UNKNOWN_HOOK'):host.index('static uint32_t bind_arm(')]
    (d/f'test_{name}.h').write_text(bridge,encoding='utf8')
    exe=d/f'check_{name}.exe'
    subprocess.run([cc,'-std=c11','-O2','-Wall','-Werror','-I',HERE,'-I',d,'-I',SDK,
                    HERE/f'check_{name}.c','-o',exe],check=True)
    result=subprocess.run([exe],stdout=subprocess.PIPE,text=True,check=True)
    print(result.stdout,end='')
    (d/f'{name}.txt').write_text(result.stdout,encoding='utf8')

if __name__=='__main__':
    d=task(sys.argv[1])
    if '--panel' in sys.argv or '--pace' in sys.argv:check_bridge(d,'--panel' in sys.argv)
    else:check(d)
