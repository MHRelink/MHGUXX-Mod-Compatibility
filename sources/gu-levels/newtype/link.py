"""Link the mhgu-ui WASM frontend to the maintenance WAT, without changing the classic release."""
import os
import json
import struct
import zlib
import re
from pathlib import Path
import subprocess
import tempfile
from .catalog import compile_catalog
from .charm_templates import compile_charms
from .skill_levels import level_resolver

ROOT = Path(__file__).resolve().parent
FIRST = 54 * 65536
STACK = 256 * 1024

def rustc(cmd, **kwargs):
    cfg = ['rustc','--edition','2024','--target','wasm32v1-none','-Copt-level=s',
           '-Cpanic=abort', '-Ccodegen-units=1','-Cstrip=symbols']
    if sysroot := os.getenv('NEWTYPE_SYSROOT'):
        cfg.extend(['--sysroot',sysroot])
    subprocess.run(cfg + cmd, check=True, cwd=ROOT, **kwargs)

def compile_ui(folder, assets=None):
    registry = compile_catalog(folder,assets)
    compile_charms(folder)
    ui = folder / 'libmhgu_ui.rlib'
    rustc(['--crate-name','mhgu_ui','--crate-type','rlib','-o',ui,'vendor/mhgu-ui/src/lib.rs'])
    out = folder/'extension.wasm'
    rustc(['--crate-name','graded','--crate-type','cdylib','--extern',f'mhgu_ui={ui}',
           *(['--cfg','diagnostics'] if os.getenv('GRADED_DIAG') else []), '-Clto=fat', '-Clinker=wasm-ld',
           '-Clink-arg=--global-base='+str(FIRST+STACK),
           '-Clink-arg=-z','-Clink-arg=stack-size='+str(STACK),
           '-o',out, 'src/lib.rs'], env=dict(os.environ, OUT_DIR=str(folder)))
    return subprocess.check_output(['wasm2wat','--generate-names',out],text=True), registry

def replace_once(source, before, after):
    if source.count(before) != 1:
        raise ValueError(f'check integration point {before!r}')
    return source.replace(before,after)

def graded_only(source):
    # Use GU's own decoration list, tooltip reads and 275-recipe bench.
    # Keep the shared combat code located between those patch intervals.
    skip=[(63,65),(147,147),(152,154),(157,157),(161,163),(202,208)]
    count=sum(high-low+1 for low,high in skip)
    start=source.index("loop $L64",source.index("(func $registry "))
    end=source.index("  (func $",start)
    region=source[start:end]
    if region.count("i32.const 336\n") != 4:
        raise ValueError("managed patch count changed")
    jumps="".join(f"""
        local.get $p0
        i32.const {16*low}
        i32.eq
        if
          i32.const {16*(high+1)}
          local.set $p0
        end""" for low,high in skip)
    region=replace_once(region,"loop $L64","loop $L64"+jumps)
    region=region.replace("i32.const 336\n",f"i32.const {336-count}\n")
    region=replace_once(region,"i32.const 1952\n",f"i32.const {1952-count*4}\n")
    source=source[:start]+region+source[end:]
    # Entries 47..49 are the retired decoration order,
    # confirm and craft hooks. Keep the independent weapon and sigil indices.
    loop = source.index("loop $L74", source.index("(func $registry "))
    pivot = source.index("block $B75", loop) + len("block $B75")
    source = source[:pivot] + """
                                                            local.get $l3
                                                            i32.const 47
                                                            i32.sub
                                                            i32.const 3
                                                            i32.lt_u
                                                            br_if $B75""" + source[pivot:]
    for name in ("orders", "confirm", "craft", "f158"):
        if name != "f158":
            source = replace_once(source, '  (export "%s" (func $%s))\n' % (name, name), '')
        start = source.index('  (func $%s ' % name)
        end = source.index('  (func $', start+8)
        source = source[:start]+source[end:]
    # No runtime dependency on the retired order list. Its source file
    # is read only by the Python catalog generator during compilation.
    init = source.index('(func $rmod_init ')
    a = source.index('call $rm.rm_asset_size', source.index('i32.const 6240',init))
    a = source.rindex('      i32.const ',init,source.rindex('      i32.const ',init,a))
    b = source.index('      block $B26',a)
    source = source[:a]+source[b:]
    # The smith controller also shares the sunbreak-core AROUND site.
    src = 'local.get $l13\n                                                            local.get $l8\n                                                            i32.const 8'
    source = replace_once(source, src, """i32.const -40
                                                            local.get $l13
                                                            local.get $l3
                                                            i32.const 19
                                                            i32.eq
                                                            select
                                                            local.get $l8
                                                            i32.const 8""")
    return source


def split_spend(source, helper):
    # f47 destination -1 is the graded bank. Debit the box first, skip
    # the zero-material retry branch, retain the original transaction backup.
    a = source.index('(func $f47 ')
    b = source.index('  (func $', a+10)
    spend = replace_once(source[a:b], 'local.set $l20', """local.get $p3
                                        i32.const -1
                                        i32.ne
                                        i32.and
                                        local.set $l20""")
    spend = replace_once(spend, 'block $B24', """block $B24
                                              local.get $p3
                                              i32.const -1
                                              i32.eq
                                              if
                                                local.get $l6
                                                local.get $l26
                                                local.get $l23
                                                local.get $l22
                                                local.get $l25
                                                call """+helper+"""
                                                local.tee $l24
                                                i32.const 0
                                                i32.lt_s
                                                br_if $B9
                                                br $B24
                                              end""")
    spend,n = re.subn(r'local.get \$l22(\s+local.get \$l23\s+i32.ge_s\s+br_if \$B22)', r'local.get $l24\1', spend)
    if n != 1:
        raise ValueError('material split changed')
    return source[:a]+spend+source[b:]


def update_registry(source, registry, original, previous, dest, folder):
    # f241 validates individual RM objects using byte offsets before registering
    # them. Keep the source catalog order and point it at the graded recipes.
    index = bytearray()
    data = bytearray(b'{')
    for section in ('items','recipes','traits'):
        if len(index):
            data.extend(b',')
        data.extend(json.dumps(section).encode() + b':[\n')
        for i, obj in enumerate(registry[section]):
            if i:
                data.extend(b',\n')
            entry = json.dumps(obj, ensure_ascii=False, separators=(',',':')).encode()
            if len(entry)>8192:
                raise ValueError('RM catalog entry exceeds the host buffer')
            index.extend(struct.pack('<IHH',len(data),len(entry),obj['content_id']))
            data.extend(entry)
        data.extend(b'\n]')
    data.append(125)
    if len(index) != (1455-136)*8 or len(data)>1048576:
        raise ValueError('unexpected catalog layout')
    start = source.index('(func $f241 ')
    end = source.index('(func $f242 ',start)
    code = source[start:end]
    crc = lambda b: struct.unpack('<i',struct.pack('<I',zlib.crc32(b)))[0]
    code = replace_once(code, 'i32.const '+str(crc(original)), 'i32.const '+str(crc(data)))
    for delta in (-1,0,1):
        code = code.replace('i32.const '+str(len(original)+delta), 'i32.const '+str(len(data)+delta))
    code = replace_once(code, 'i32.const 1455', 'i32.const 1319')
    code = replace_once(code, 'i32.const 1123', 'i32.const 987')
    offset = 329440
    if 'i32.load offset='+str(offset) not in code:
        raise ValueError('missing catalog table')
    table = ''.join('\\%02x'%x for x in index)
    if json.loads(data) != registry:
        raise ValueError("unexpected RM JSON contents")
    dest.write_bytes(data)
    translated = (folder/'secret.json').read_bytes()
    dest.with_name("secret.json").write_bytes(translated)
    source = source[:start]+code+source[end:]
    old_size = 'i32.const ' + str(len(previous))
    if source.count(old_size) != 5:
        raise ValueError('localized item catalog size was not found')
    source = source.replace(old_size, 'i32.const ' + str(len(translated)))
    source = replace_once(source, 'i32.const '+str(crc(previous)), 'i32.const '+str(crc(translated)))
    return source.rstrip()[:-1]+f'\n  (data (i32.const {offset}) "{table}")\n)\n'


def integrate(source,assets=None,registry_out=None):
    source = level_resolver(graded_only(source))
    with tempfile.TemporaryDirectory() as temp:
        part, registry = compile_ui(Path(temp), assets)
        if registry_out is not None:
            source = update_registry(source,*registry,registry_out,Path(temp))
    # wasm2wat's symbol generator emits symbolic function/type/branch indices.
    # Never rename dollars in escaped data segments or player-visible strings.
    if not part.startswith('(module\n'):
        raise ValueError('unexpected WABT output')
    parts = re.split(r'\n  (?=\()',part.rstrip()[:-1])[1:]
    declarations, rest, replacements, exports = [], [], {}, {}
    shared = dict(re.findall(r'\(import "rm" "(\w+)" \(func (\$[^ ]+) ',source))
    for p in parts:
        header, sep, data = p.partition(' "') if p.startswith('(data ') else (p,'','')
        p = header.replace('$','$nt_') + sep + data
        if p.startswith('(type '):
            declarations.append(p)
        elif p.startswith('(import '):
            mod, name, sym = re.match(r'\(import "(\w+)" "(\w+)" \(func (\$[^ ]+) ',p).groups()
            if mod == 'classic':
                replacements[sym] = '$'+name
            elif mod == 'rm':
                if name in shared:
                    replacements[sym] = shared[name]
                else:
                    declarations.append(p)
            else:
                raise ValueError('unexpected import '+p)
        elif p.startswith('(memory '):
            pages = int(p.split()[2].strip(')'))
            source = replace_once(source,'(memory $memory 54)',f'(memory $memory {pages})')
        elif p.startswith('(table '):
            source = replace_once(source,'(table $T0 1 1 funcref)',p)
        elif p.startswith('(global '):
            # rustc --stack-first uses stack-size as the initial stack pointer.
            if f'(i32.const {STACK})' in p:
                p = p.replace(f'(i32.const {STACK})',f'(i32.const {FIRST+STACK})')
            if '(mut i32)' in p and f'(i32.const {FIRST+STACK})' not in p:
                raise ValueError('unexpected Rust stack '+p)
            rest.append(p)
        elif p.startswith('(export '):
            if '(func ' in p:
                name, sym = re.match(r'\(export "(\w+)" \(func (\$[^)]+)\)\)',p).groups()
                exports[name] = sym
                if name.startswith('graded_'):
                    rest.append(p)
        else:
            if p.startswith('(data ') and int(re.search(r'\(i32.const (\d+)\)',p)[1]) < FIRST+STACK:
                raise ValueError('overlap with classic linear memory')
            rest.append(p)
    # Internal imports resolve to the exact functions already defined in the base WAT.
    remap = re.compile(r'\$nt_[\w.]+')
    rest = [remap.sub(lambda m: replacements.get(m[0],m[0]),p) if p.startswith('(func ') else p for p in rest]
    for name in ['rmod_init','gear_ctrl','smith_ctrl','draw_gear','cursor_move','frame','save_state']:
        source = replace_once(source,f'(export "{name}" (func ${name}))',f'(export "{name}" (func {exports["wrap_"+name]}))')
    source=split_spend(source,exports["spend_pouch"])
    # The save handler validates the GU slot before accepting it. Record that
    # exact fingerprint and append the bank to the *same* RM transaction.
    if source.count("call $f228")!=2:
        raise ValueError("save fingerprint integration changed")
    source=source.replace("call $f228","call "+exports["wrap_f228"])
    source=replace_once(source,"call $rm.rm_save_tx_commit",
                        "call "+exports["stage_bank"]+"\n            i32.eqz\n            br_if $B20\n            call $rm.rm_save_tx_commit")
    # The existing smith handler is already working on a copy of the rows.
    start, end = source.index('(func $draw_smith '),source.index('(func $f214 ')
    pivot=source.rindex('call $rm.rm_call_next',start,end)
    source=source[:pivot]+'call '+exports['smith_rows']+'\n    '+source[pivot:]
    return '(module\n  '+'\n  '.join(declarations)+'\n'+source[len('(module\n'):].rstrip()[:-1]+'\n  '+'\n  '.join(rest)+'\n)\n'
