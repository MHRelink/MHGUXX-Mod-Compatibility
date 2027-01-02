// Exercise the actual WebAssembly exports with a memory-backed Relink test double.
// The ARM initializers report their recorded route requests here. Real guest
// service bridging is tested separately in check_hit.py.
const assert = require('node:assert/strict');
const {readFileSync} = require('node:fs');
const {resolve} = require('node:path');

const root = resolve(process.argv[2]);
const read = name => readFileSync(resolve(root, name));
const table = name => JSON.parse(readFileSync(resolve(__dirname, '../guest', name)));
const styles = JSON.parse(read('audit/content.json'));
const armor = JSON.parse(read('audit/armor.json'));
const retained = JSON.parse(read('audit/armor-owned.json'));
const src = JSON.parse(read('audit/controllers.json'));
const program = new WebAssembly.Module(read('runtime_mods/frontier-five/mod.wasm'));
const requests = table('sites.json');
const gates = table('gates.json');
const sites = Object.keys(gates).map(Number).sort((a,b)=>a-b);
const offsets = Object.fromEntries(src.map(c=>[c.controller,c.offset]));
const addr = 0x1000000, arena = 0x5000000, rug = 0xf8100000;
const shared = [0x308b3c];
const routes = new Map(requests.map(([c,site,fn])=>[site,arena+offsets[c]+fn]));
assert.equal(routes.size,36);
assert.equal(requests.length,36);
assert.equal(src.length,8);

function test(mode, failAt=0) {
    const hooks = new Map(), patches = new Map(), log = [], traits=[];
    const withFz = mode==='ok';
    const game = Buffer.alloc(0x1800000), header = Buffer.alloc(36);
    let code, mem, initialized=0, queued=0, attempts=0, calls=0, next=0, skip=0;
    let forwarded, returnValue;
    const args = [addr+0x80000, 42, 17, 14, 6, 3];
    const state = arena+0x100;
    const view = (p,n)=>{
        p >>>= 0;
        for(const [base,buf] of [[addr,game],[rug,header],[arena,code]]) {
            if(buf && p>=base && p+n<=base+buf.length)return buf.subarray(p-base,p-base+n);
        }
        assert.fail('Unexpected address '+p.toString(16));
    };
    const write = (p,...values)=>values.forEach((v,i)=>view(p+4*i,4).writeUInt32LE(v>>>0));
    const readWord = p=>view(p,4).readUInt32LE();
    const label = (ptr,n)=>mem.subarray(ptr,ptr+n).toString();
    write(rug,mode==='host'?0:0x31475552,rug+64,rug+68,rug+0x8000,rug+0x7000,0,rug+72);
    write(addr+0x2b8178+8,0xe3510e32,0x3a000002);
    write(addr+0x2f0670+8,0xe3a07000,0xe1a05002);
    write(addr+0x11cac78,0xe92d4830,0xe1a05003);
    write(addr+0x174fb80+148,addr+0x11cac78);
    for(const [key,v] of Object.entries(gates))write(addr+Number(key),0,Number(v));
    if(mode==='foreign')write(addr+sites[20],1);
    const rm = Object.fromEntries(WebAssembly.Module.imports(program).map(x=>[x.name,()=>assert.fail(x.name)]));
    Object.assign(rm,{
        rm_log(level,p,n){log.push([level,label(p,n)]);},
        rm_game_base:()=>addr,
        rm_mod_loaded(p,n){assert.equal(label(p,n),'mhfz-em140');return +withFz;},
        rm_catalog_v1(p){
            assert.equal(mem.readUInt32LE(p),8296);
            assert.equal(mem.readUInt32LE(p+4),1);
            assert.equal(label(p+36,6),'trait\x00');
            traits.push(mem.readUInt32LE(p+8));
            return 0;
        },
        rm_register_content(p,n){
            assert.deepEqual(JSON.parse(label(p,n)),{...styles,...(withFz?armor:retained)});
            queued++;
            return 0;
        },
        rm_hook_add(p,n,phase,priority,fn,len,flags){
            assert.equal(label(p,n),'game.hit.damage');
            return rm.rm_hook_add_addr(addr+0x9d6f8,phase,priority,fn,len,flags);
        },
        rm_event_add(p,n,priority,fn,len){
            assert.equal(label(p,n),'game.update');
            return rm.rm_hook_add_addr(addr+0x3da8fc,3,priority,fn,len,0);
        },
        rm_hook_add_addr(p,phase,priority,fn,n,flags){
            assert.equal(flags,0);
            assert(!hooks.has(p-addr));
            hooks.set(p-addr,[phase,priority,label(fn,n)]);
            return hooks.size;
        },
        rm_guest_alloc(n){assert(!code);code=Buffer.alloc(n);return arena;},
        rm_guest_read_bytes(p,d,n){view(p,n).copy(mem,d);return 0;},
        rm_guest_write_bytes(p,s,n){mem.copy(view(p,n),0,s,s+n);return 0;},
        rm_guest_exec(fn,...v){
            if(initialized===0){
                assert.equal(v[0],addr);
                assert.equal(v[1]>>>0,rug+72);
                initialized++;
                write(state,1,0,0,sites.length,0,0);
                return state;
            }
            if(initialized<=src.length) {
                const {controller,offset,code:len}=src[initialized-1];
                assert.equal(v[0],initialized);
                assert(v[1]>=arena+offset && v[1]<arena+offset+len);
                for(const [name,off,entry] of requests){
                    if(name!==controller)continue;
                    const i=sites.indexOf(off);
                    const ptr=state+24+8*i;
                    assert.equal(readWord(ptr),off);
                    const n=readWord(state+8);
                    const body=arena+offset+entry;
                    write(ptr+4,body);
                    write(state+24+8*sites.length+12*n,off,body,initialized);
                    write(state+8,n+1);
                }
                write(state+20,initialized++);
                if(mode==='mismatch' && initialized===src.length+1)write(state+24+8*sites.length,0);
                return 0;
            }
            calls++;
            forwarded=[fn,...v];
            return returnValue;
        },
        rm_patch_add(p,src,n){
            ++attempts;
            if(attempts===failAt)return 0;
            const off=p-addr;
            assert.equal(n,8);
            assert(!shared.includes(off));
            assert.equal(mem.readUInt32LE(src),0xe51ff004);
            assert.equal(mem.readUInt32LE(src+4),routes.get(off));
            patches.set(attempts,off);
            return attempts;
        },
        rm_patch_remove(n){assert(patches.delete(n));return 0;},
        rm_call_arg(c,n){assert.equal(c,9);return args[n];},
        rm_call_next(c){assert.equal(c,9);next++;return 0;},
        rm_call_skip(c,result){assert.equal(c,9);assert.equal(result,0);skip++;return 0;},
    });
    const {exports:e}=new WebAssembly.Instance(program,{rm});
    mem=Buffer.from(e.memory.buffer);
    assert.equal(e.rmod_init(),0);
    assert.equal(queued,1);
    assert.equal(hooks.size,22);
    assert.deepEqual(traits,[671,672]);
    for(const [, ,name] of hooks.values())assert.equal(typeof e[name],'function',name);
    e.frontier_start(9);
    e.frontier_start(9);
    if(mode!=='ok'){
        assert.equal(patches.size,0);
        assert.equal(log.filter(([level])=>level===3).length,1);
        e.frontier_switch(9);
        assert.deepEqual([next,skip,calls],[1,0,0]);
        if(mode==='fail')assert.equal(attempts,failAt);
        return;
    }
    if (process.argv.includes('--sites')) {
        const phases = ['exclusive','before','around','after','replace'];
        const rows = [...hooks.entries()].map(([off,[phase,priority]])=>[off,'hook',phases[phase],priority,4]);
        for(const off of patches.values())rows.push([off,'patch','exclusive',0,8]);
        console.log(JSON.stringify(rows.sort(([a],[b])=>a-b)));
    }
    assert.equal(patches.size,35);
    assert.equal(new Set(patches.values()).size,35);
    assert.equal(log.filter(([level])=>level===3).length,0);
    for(const [off,phase,prio,name] of [
        [0x308b3c,2,-50,'frontier_switch'], [0x2f0670,2,0,'trio_guard']
    ])assert.deepEqual(hooks.get(off),[phase,prio,name]);
    for(const off of shared){
        const handler=e[hooks.get(off)[2]];
        for(const result of [0,0xf17e0d42]){
            returnValue=result;
            next=skip=calls=0;
            handler(9);
            assert.deepEqual([skip,next,calls],result?[0,1,1]:[1,0,1]);
            assert.deepEqual(forwarded.slice(0,3),[routes.get(off),...args.slice(0,2)]);
        }
    }
}
test('ok');
if (process.argv.includes('--sites') && !process.argv.includes('--full')) process.exit(0);
for(const mode of ['host','foreign','mismatch']) test(mode);
for(let i=1;i<=35;i++) test('fail',i);
console.log('39/39 RM harness checks passed, including 35 managed patch failure points.');
