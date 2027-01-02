"""Build the legacy local pair or selected standalone dual-target Runtime mods."""
from pathlib import Path
import os,shutil,sys,subprocess,json,tomllib
here=Path(__file__).resolve().parent
root=here.parents[2]
run=Path(sys.argv[1]).resolve()
assert run.parent==root/'02_build/latest/runs' and (run/'.mhgu-task').is_file()
guard="""
// Match the original tail AND the full known handler prefix.
fn runtime_chain<const N: usize>(site: u32, tail: [u32;2], head: [u32;N]) -> bool {
    let load = |a:u32| unsafe { (a as *const u32).read_volatile() };
    if load(site)!=0xe51ff004 || load(site+8)!=tail[0] || load(site+12)!=tail[1] { return false; }
    let t=load(site+4);
    let len=4*N as u32;
    if t&3!=0 || !((0x03000000..=0x04000000-len).contains(&t)||(0xf0000000..=0xf1000000-len).contains(&t)) {return false;}
    head.iter().enumerate().all(|(i,&op)| load(t+4*i as u32)==op)
}
"""
def replace(text,a,b):
 assert text.count(a)==1,a
 return text.replace(a,b)
meta={}
options = {'--transmog':'free_transmog'}
flags = sys.argv[3:]
if flags != ['--transmog']: raise ValueError('Expected --transmog')
names = [options[flags[0]]]
monsters = {'monster_hide', 'monster_teleport'}
if monsters.intersection(names):
 for unit in ('monster_target.rs', 'monster_hotkeys.rs'):
  shutil.copyfile(here.parent/unit,run/'mixed/_shared'/unit)
for name in names:
 src=root/'01_plugins'/name
 if name in ('free_transmog','rathian_ride'):
  assets=root/'02_build/制作资料/Runtime批量移植/inputs'/name/'romfs/nativeNX'
  nx=run/'mixed-inputs'/name/'romfs/nativeNX'
  shutil.copytree(assets/'arc',nx/'arc',dirs_exist_ok=True)
 version=tomllib.loads((src/'Cargo.toml').read_text('utf8'))['package']['version'].removesuffix('.0')
 out=run/'mixed'/name
 out.mkdir(parents=True,exist_ok=True)
 for f in ['.cargo','link','src']:shutil.copytree(src/f,out/f,dirs_exist_ok=True)
 for f in ['Cargo.lock','Cargo.toml','armv7a-none-eabi.json','build.rs','rust-toolchain.toml']:shutil.copy2(src/f,out/f)
 p=out/'src/lib.rs'
 text=p.read_text('utf8')
 if name=='free_transmog':
  appearance=out/'src/appearance.rs'
  appearance.write_text(replace(appearance.read_text('utf8'),'if word(base + DIALOG_TEXT) == 0xe92d_4070 {',"""if word(base + DIALOG_TEXT) == 0xe92d_4070 ||
        crate::runtime_chain(base+DIALOG_TEXT,[0xe1a06002,0xe1a05000],
        [0xe92d4ff0,0xe28db01c,0xe24dd02c,0xe59fa1b4,0xe1a04003,0xe1a05002,0xe1a07001,0xe1a08000,0xe79fa00a,0xeb01519c,0xe3570000,0x03550003]) {"""),'utf8')
  room=out/'src/room_service.rs'
  room.write_text(replace(room.read_text('utf8'),'let chained = match offset {',"""let chained = match offset {
            0x56_ea08 => crate::runtime_chain(address,[0xe1a04002,0xe1a05001],
                [0xe92d4ff0,0xe28db01c,0xe24dd004,0xe59f80b8,0xe1a04003,0xe1a09002,0xe1a0a001,0xe08f8008,0xe1a07000,0xe5986030,0xeb000efc,0xe3540000]),"""),'utf8')
  text=replace(text,'if word(base + UPDATE) != 0xe92d_4ff0\n        || word(base + UPDATE + 4) != 0xe24d_df59','''if ((word(base + UPDATE) != 0xe92d_4ff0 || word(base + UPDATE + 4) != 0xe24d_df59)
        && !runtime_chain(base+UPDATE,[0xe24ddb01,0xe1a09000],
        [0xe92d4ff0,0xe28db01c,0xe24dd05c,0xe58d0008,0xe1a04000,0xe59f027c,0xe79f0000,0xe58d0004,0xeb00c61b,0xe3a00d92,0xe7947000,0xe317003f]))''')
  text=replace(text,'|| word(base + EQUIPMENT_ENTRY) != 0xe92d_4070','''|| (word(base + EQUIPMENT_ENTRY) != 0xe92d_4070 &&
        !runtime_chain(base+EQUIPMENT_ENTRY,[0xe1a0c000,0xe3a00000],
        [0xe92d48f0,0xe28db010,0xe59f7044,0xe1a04002,0xe1a05001,0xe1a06000,0xe79f7007,0xeb007bea,0xe1a00005,0xe1a01004,0xebff5e4e,0xe3100001]))''')
  # GU 1.4.0 on a2f1aae, mh4g_honing and the newer mh4g_core.
  fusion=out/'src/native_fusion.rs'
  fusion.write_text(replace(fusion.read_text('utf8'),'!match at {','''!match at {
                0x14_91e4 => crate::runtime_chain(address,[0xe1a09000,0xe59f0160],
                    [0xe92d4bf0,0xe28db018,0xe59f712c,0xe1a04002,0xe1a06001,0xe1a05000,0xe79f7007,0xeb014ed4,
                     0xe3550000,0x0a000026,0xe3560000,0x1a000024,0xeb0015c2,0xe3061fe8,0xe3401185,0xe7900001]),'''),'utf8')
  text=replace(text,'|| word(base + REQUEST_MODEL) != 0xe92d_4070\n        || word(base + REQUEST_MODEL + 4) != 0xe1a0_5001','''|| ((word(base + REQUEST_MODEL) != 0xe92d_4070 || word(base + REQUEST_MODEL + 4) != 0xe1a0_5001)
        && !runtime_chain(base+REQUEST_MODEL,[0xe1a04002,0xe1a06000],
        [0xe92d4ff0,0xe28db01c,0xe24dd02c,0xe98d0005,0xe1a06002,0xe1a07001,0xe59f4254,0xe1a05000,
         0xe79f4004,0xeb000c17,0xe1a00005,0xe1a01007,0xe1a02006,0xe12fff34,0xe1a04000,0xe2470007]))''')
  text=replace(text,'!runtime_chain(base+EQUIPMENT_ENTRY,','''!runtime_chain(base+EQUIPMENT_ENTRY,[0xe1a0c000,0xe3a00000],
        [0xe92d48f0,0xe28db010,0xe59f703c,0xe1a04002,0xe1a05001,0xe1a06000,0xe79f7007,0xeb01635d,
         0xe1a00006,0xe1a01005,0xe1a02004,0xe12fff37,0xe2451007,0xe351000e,0x92441c01,0x91a01421])
        && !runtime_chain(base+EQUIPMENT_ENTRY,''')
  p.write_text(text+guard,'utf8')
 subprocess.run(['cargo','build','--release'],cwd=out,env=dict(os.environ,CARGO_TARGET_DIR=str(out/'target'),CARGO_NET_OFFLINE='true'),check=True)
 dest=run/'mixed-inputs'/name/'romfs/nativeNX/plugins'
 dest.mkdir(exist_ok=True,parents=True)
 shutil.copyfile(out/'target/armv7a-none-eabi/release'/('lib'+name+'.so'),dest/(name+'.elf'))
 if name in monsters:
  shutil.copyfile(src/(name+'.ini'),dest/(name+'.ini'))
 meta[name]={'version':version}
(run/'mixed-inputs/sources.json').write_text(json.dumps(meta))
targets=['Windows','Android'] if flags else ['Windows']
subprocess.run([sys.executable,'-B',here/'build.py',run,sys.argv[2],*targets,'--mixed'],check=True)
