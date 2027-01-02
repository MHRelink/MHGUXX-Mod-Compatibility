// Exercise all three controllers in one live WebAssembly instance, reusing
// the same actor handle between quests as well as the shared Relink exchange.
const assert = require('node:assert/strict');
const {asset,wasm,atlas} = require('./wasm_fixture.cjs')(process.env.FZ_BUILD,'hypnoc');
const code = new WebAssembly.Module(wasm);
const expected = ['memory','rmod_init','rmod_monster_think_v2','draw_combat','rmod_fx_port_v1','rmod_fx_complete_v1'];
assert.deepEqual(WebAssembly.Module.exports(code).map(x=>x.name).sort(),expected.sort());
assert(WebAssembly.Module.imports(code).every(x=>x.module==='rm' && x.kind==='function'));
const pages = ['voice.pcm','em140.pcm','em150_0.pcm','em150_1.pcm'];
const assets = [...pages,'silver.rgba','frost.rgba','silver.bin','frost.bin'];
const names = new Set(assets);
const payload = new Map(assets.map(name=>[name,asset(name)]));

function boot(badFile) {
    let api, x, frame, settings=0, uploads=0, vertices=0, species;
    const memory = (p,n) => Buffer.from(api.memory.buffer,p,n);
    const text = (p,n) => memory(p,n).toString();
    const U = (p,n) => new Uint32Array(api.memory.buffer,p,n);
    const F = (p,n) => new Float32Array(api.memory.buffer,p,n);
    const stored = new Set(), reads = new Set(), played = new Set(), active = [];
    const rm = {
        rm_asset_read(p,n,out,capacity) {
            const name=text(p,n);
            assert(names.has(name) && !reads.has(name));
            reads.add(name);
            const raw=payload.get(name);
            assert(raw.length<capacity);
            raw.copy(memory(out,capacity));
            return name===badFile ? raw.length-1 : raw.length;
        },
        rm_pcm_v1(p) {
            const u=U(p,13),page=u[4];
            assert.equal(u[0],52);
            if(u[1]===1) {
                assert(!x && !stored.has(page));
                assert(memory(u[12],u[6]*2).equals(payload.get(pages[page])));
                stored.add(page);
            } else if(u[1]===2) {
                assert(stored.has(page));
                assert.equal(u[2],17);
                assert((u[5]+u[6])*2<=payload.get(pages[page]).length);
                if(species===150) assert(page===2 || page===3);
                else assert.equal(page, [330,586].includes(species) ? 1 : 0);
                played.add(page);
            } else assert.equal(u[1],3);
            return 0;
        },
        rm_event_add(p,n,priority,f,l) {
            assert(!frame);assert.equal(text(p,n),'host.frame');assert.equal(priority,0);
            frame=text(f,l); assert.equal(frame,'draw_combat');
            return 1;
        },
        rm_setting_bool(p,n) {assert.equal(text(p,n),'hunt_trace');assert.equal(++settings,1);return 1;},
        rm_config_get_bool:()=>0,
        rm_register_monsters_v2(p,n,ptr) {
            assert(!x);assert(memory(p,n).equals(asset('content.json')));
            assert.deepEqual(reads,names);assert.deepEqual([...stored],[0,1,2,3]);
            assert.equal(settings,1);
            x=ptr;return 0;
        },
        rm_log(level,p,n) {
            const msg=text(p,n);
            assert.equal(level,0,msg);
            if(msg.endsWith(': active'))active.push(msg);
        },
        rm_monster_combat_v1:()=>-1, rm_monster_world_v1:()=>-1, rm_monster_trace_v1:()=>-1,
        rm_monster_action_v1:()=>0,rm_monster_action_state_v1:()=>0,
        rm_monster_pose_v1(p) {
            U(p,7).set([17,1,62,0xffffffff,0x3fffffff],2);
            const v=F(p,788);
            v.set([2e6,16,16/9,50,0,400,-4200,0,1,0,0,400,0],7);
            for(let j=0;j<62;j++)v.set([1,0,0,0,1,0,0,0,1,j*2,180+j,200],20+12*j);
            return 0;
        },
        rm_scene_atlas_v1(w,h,p,n) {
            assert(x);assert.equal(++uploads,1);atlas(w,h,memory(p,n));return 0;
        },
        rm_scene_submit_v1(flags,p,n) {
            assert.equal(uploads,1);assert(flags&4);
            vertices+=n;assert(vertices<=6144);
            const v=F(p,n*7);
            for(let i=0;i<v.length;i+=7){
                if(species===150)assert(v[i+5]>.5);
                else if(species===330||species===586)assert(v[i+5]<.5);
                else assert(v[i+4]>.5&&v[i+4]<.75&&v[i+5]>.375&&v[i+5]<.5);
            }
            return 0;
        }
    };
    api = new WebAssembly.Instance(code,{rm}).exports;
    if(badFile) {
        assert.notEqual(api.rmod_init(),0);
        assert(!x&&!frame);
        return;
    }
    assert.equal(api.rmod_init(),0);assert(x && frame);
    assert.equal(api.rmod_monster_think_v2(0),-1);
    function tick(id,move,sample,flags,marker) {
        species=id;
        const u=U(x,125), f=F(x,125);
        u.fill(0);
        u.set([104,1,id,17,flags,7,move,0,10000,10000,0,move]);
        f.set([sample,1,0,0,0,0,0,1600,1600,0,0],12);
        u[23]=marker;u.set([436,2,0,1],26);
        const result=api.rmod_monster_think_v2(x);
        vertices=0;api[frame](1);
        const count=vertices;
        api[frame](1);assert.equal(vertices,count);
        return [result,count];
    }
    for(const id of [0,74,151,175,331,587,687,4095])assert.deepEqual(tick(id,1,2,517,0),[-1,0]);
    const hunts=[[174,108,108,1],[330,148,130,0],[150,46,78,0],[430,108,108,1],[586,162,92,0],[686,108,108,1]];
    for(const [id,move,sample,marker] of [...hunts,...hunts.slice().reverse()]) {
        const [,shown]=tick(id,move,sample,517,marker);
        assert(shown>0, 'no particles for '+id);
        assert.deepEqual(tick(id,move,sample,128,0),[-1,0]);
    }
    assert.deepEqual(active,hunts.concat(hunts.slice().reverse()).map(([id])=>
        (id===150?'em150':id===330||id===586?'em140':'em174_0'+((id-174)/256))+': active'));
    assert.equal(uploads,1);assert(played.has(0)&&played.has(1)&&played.has(2));
}
for(const f of assets)boot(f);
boot();
console.log('PASS unified | 1 registration, 1 frame callback, 4 PCM pages, 1 atlas, 12 hunt transitions, 8 damaged assets rejected');
