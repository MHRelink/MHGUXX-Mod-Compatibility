"""Optional Relink build. Leave the byte-exact 0.9.28 builder intact."""
import argparse
import subprocess
from pathlib import Path
import build

# Only combat callbacks are delegated. Inventory, recipes, save hooks, meals,
# rewards, village UI, registry and frame bookkeeping continue as usual.
AROUND = set("recovery stamina critical damage contact settle melee shot sharpness direction guard".split())
PASSIVE = set("""admit merge resist gather party stats attack wolf_rank manual launch zone
sigil_guard sigil_stats move_update move_direction blade stance_meter capture_hit
hit_damage hit_settle pierce expand_hit waves""".split())
KEY = 'sunbreak.db.owner.v1'
VERSION = '1.0.0'


def linked_source(variant):
    source = build.assemble_source(variant)
    old = '(memory $memory 54)'
    build.require(source.count(old) == 1, 'unexpected memory layout')
    # Keep literal strings outside every existing data segment, BSS and stack.
    base = 54 * 65536
    source = source.replace(old, '(memory $memory 55)')
    pos = source.index('  (func $frame ')
    source = source[:pos] + '  (import "rm" "rm_shared_exists" (func $sb_exists (type $t5)))\n' + source[pos:]
    helpers = [f"""
  (global $sb_owned (mut i32) (i32.const 0))
  (data (i32.const {base}) "sunbreak-core")
  (data (i32.const {base+16}) "{KEY}")
  (func $sb_frame (param i32)
    (global.set $sb_owned
      (if (result i32) (call $rm.rm_mod_loaded (i32.const {base}) (i32.const 13))
        (then (call $sb_exists (i32.const {base+16}) (i32.const {len(KEY)})))
        (else (i32.const 0))))
    (call $frame (local.get 0)))"""]
    for name in sorted(AROUND | PASSIVE | {'frame'}):
        export = f'(export "{name}" (func ${name}))'
        build.require(source.count(export) == 1 and f'(func ${name} (type $t15)' in source,
                      f'callback changed: {name}')
        source = source.replace(export, f'(export "{name}" (func $sb_{name}))')
        if name == 'frame':
            continue
        forward = '(drop (call $rm.rm_call_next (local.get 0)))' if name in AROUND else ''
        helpers.append(f"""
  (func $sb_{name} (param i32)
    (if (global.get $sb_owned)
      (then {forward})
      (else (call ${name} (local.get 0)))))""")
    return source.rstrip()[:-1] + ''.join(helpers) + '\n)\n'


def compile_linked(variant, out):
    out.mkdir(parents=True)
    wat = out/'points.wat'
    wasm = out/'points.wasm'
    wat.write_text(linked_source(variant), encoding='utf-8')
    subprocess.run(['wat2wasm', wat, '-o', wasm], check=True)
    subprocess.run(['wasm-validate', wasm], check=True)
    manifest = (build.ROOT/variant/'mod.ini').read_text(encoding='utf-8')
    build.require('version = 0.9.28' in manifest, 'wrong base version')
    (out/'mod.ini').write_text(manifest.replace('version = 0.9.28', 'version = '+VERSION), encoding='utf-8')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('out', type=Path)
    cli.add_argument('--variant', choices=build.VARIANTS, default='points-free')
    args = cli.parse_args()
    compile_linked(args.variant, args.out)
