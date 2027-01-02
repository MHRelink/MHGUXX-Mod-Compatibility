// Run the built guest in Node. The fake host supplies inputs, never substitutes a selector.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const build = process.env.FZ_BUILD || path.resolve(__dirname,'../../build');
const read = file => fs.readFileSync(path.join(build, file.startsWith('runtime_mods/') ? '' : 'shiginryu', file));
const ai = JSON.parse(read('ai.json'));
const {asset,wasm} = require('../../tests/wasm_fixture.cjs')(build,'silver');
let ptr, content, selected, wall=false, probes=0;
const text = (p,n) => Buffer.from(guest.memory.buffer,p,n).toString();
const guest = new WebAssembly.Instance(new WebAssembly.Module(wasm),{rm:{
    rm_asset_read:(p,n,dst,len)=>{const a=asset(text(p,n));assert(a.length<=len); new Uint8Array(guest.memory.buffer,dst,len).set(a); return a.length;},
    rm_monster_combat_v1:()=>assert.fail('hypnoc dispatch'),rm_event_add:()=>1,rm_pcm_v1:()=>0,rm_scene_atlas_v1:()=>0,rm_scene_submit_v1:()=>0,rm_setting_bool:()=>1,rm_config_get_bool:()=>0,
    rm_monster_pose_v1:()=>-1,rm_monster_world_v1:()=>-1,rm_monster_action_v1:()=>0,rm_monster_action_state_v1:()=>-1,
    rm_register_monsters_v2(p,n,x) { ptr=x; content=JSON.parse(text(p,n)); return 0; },
    rm_log(level,p,n) { const msg=text(p,n); if(msg.includes('table')) selected=msg; },
    rm_monster_trace_v1(q,r) {
        const ray=new Float32Array(guest.memory.buffer,q,11);
        assert(Math.abs(Math.hypot(ray[7]-ray[4],ray[9]-ray[6])-4000)<.01);
        new Uint32Array(guest.memory.buffer,r,3)[2]=+wall; probes++; return 0;
    }
}}).exports;
assert.equal(guest.rmod_init(),0);
assert.deepEqual(content,JSON.parse(asset('content.json')));
const u=new Uint32Array(guest.memory.buffer,ptr,125), f=new Float32Array(guest.memory.buffer,ptr,125);
const spawn=512, entry=1, end=2, target=4, angry=16, reaction=32, none=-1;
function frame(move,flags=target,sample=2,angle=0) {
    u.fill(0,109);u[4]=flags;u[6]=u[11]=move;f[12]=sample;f[21]=angle;selected='';
    return guest.rmod_monster_think_v2(ptr);
}
const next=s=>((s||1)*176)%0xff53;
const ids=[];
for(let i=1;ids.filter(Boolean).length<32;i++) ids[next(0x8140^i)&31]=i;
function setup(zen,ticket,dist=500,hp=100) {
    u.fill(0);u[0]=104;u[1]=1;u[2]=zen?586:330;u[3]=ids[ticket];u[8]=hp;u[9]=100;
    f[13]=1;f[19]=f[20]=dist;u[26]=436;u[27]=2;
}
const expand=row=>row.flatMap(([m,w])=>Array(w).fill(m));
const rows=ai.pairs.flat().flatMap(i=>ai.tables[i].bands.map(expand));
assert.equal(rows.length,70); assert(rows.every(r=>r.length===32));
assert(wasm.includes(Buffer.from(rows.flat())));
let checks=0;
for(const zen of [0,1]) {
    const moves=new Map(content.monsters.find(m=>m.id===(zen?586:330)).controller.moves.map(m=>[m.id,m]));
    for(const [id,to] of Object.entries(ai.chain)) if(moves.has(+id)) assert.equal(moves.get(+id).next,to);
    for(const [id,cut] of Object.entries(ai.cut)) assert.equal(moves.get(+id).end,cut);
    for(const rage of [0,1]) for(const dist of [0,600,600.1,1200,1200.1,2500,2500.1,4000,4000.1]) {
        const table=(zen?[483,487]:[147,148])[rage];
        const band=ai.limits.filter(limit=>dist>limit).length;
        const row=expand(ai.tables[table].bands[band]);
        for(let t=0;t<32;t++) for(const broken of [0,1]) for(const angle of [-180,-92,-33,-15,0,14,15,29,30,60,89,90]) {
            setup(zen,t,dist);u[36]=broken;
            let k=t;
            while(zen && broken && [13,14,15,16,25].includes(row[k])) k=(k+1)&31;
            const id=row[k], m=ai.macros[id];
            let clip=frame(1,target|spawn|rage*angry,2,angle);
            assert.equal(selected,`em140: table ${table} band ${band+1} macro ${String(id).padStart(2,'0')}`);
            if(Math.abs(angle)>=m.turn) {
                assert.equal(clip,Math.abs(angle)<=60?7:angle<0?9:8);
                assert.equal(frame(clip,target,16,angle),none);
                assert.equal(frame(clip,target,54,angle),none);
                assert(Math.abs(f[118]-angle)<.003);
                clip=frame(clip,target|end,58,angle);
            }
            const slot=(angle>=0||angle===-180)?m.positive:m.negative;
            assert.equal(clip,ai.slots[slot][0]); assert(moves.has(clip)); checks++;
        }
    }
    const blind=ai.blind[zen].flatMap(([g,s,w])=>Array(w).fill(g?ai.slots[s][0]:11));
    for(let t=0;t<32;t++) {
        setup(zen,t);u[108]=4;assert.equal(frame(1,target|spawn),blind[t]);
        u[36]=1;assert.equal(frame(1,target|spawn),zen && t>=26?139:blind[t]);
    }
    setup(zen,0);assert.equal(frame(1,target|spawn,0),none);
    for(const hp of (zen?[80,60,40,20]:[80,50,25,5])) {
        u[8]=hp;
        if(zen) {
            assert.equal(frame(1),167);frame(167,entry|target);frame(167,end|target,882);
            assert.equal(frame(1),131);frame(131,entry|target);frame(132,entry|target);
        } else {
            assert.equal(frame(1),7);assert.equal(frame(7,end|target,58),25);
            frame(25,entry|target);frame(26,end|target,82);
        }
        frame(1);assert.match(selected,/table/);
    }
}
// Conditional backstep, macro direction after a turn, interruption and lifecycle boundaries.
// 30 degrees is 5461 units in FZ, not the next larger representable heading.
setup(1,12); assert.equal(frame(1,target|spawn,2,5461*360/65536),7);
setup(1,12); assert.equal(frame(1,target|spawn,2,5460*360/65536),160);
wall=true;const count=probes;setup(1,31);
assert.equal(frame(1,target|spawn,2,32),7);assert.equal(probes,count);
assert.equal(frame(7,target|end,58),25);assert.equal(probes,count+1);
assert.equal(frame(26,target|end,82),168);
setup(0,14);assert.equal(frame(1,target|spawn,2,120),8);
assert.equal(frame(8,target|end,92,-5),140);
for(const flag of [reaction,256,1024,0]) {
    setup(0,14);assert.equal(frame(1,target|spawn),7);frame(7,flag,20);
    assert.equal(frame(7,target|end,58),none);
}
setup(0,31,4200);assert.equal(frame(1,target|spawn),7);assert.equal(frame(7,end|target,58),21);
assert.equal(frame(21,end|target,136),21);assert.equal(frame(21,end|target,136),none);
// State is read at the next decision, not guessed when the GU gauge request is sent.
setup(0,3); u[25]=750; frame(1,target|spawn,0); assert.equal(u[109]&4,4);
u[25]=0; frame(1,target|angry); assert.match(selected,/table 148/);
setup(1,3); u[25]=1500; frame(1,target|spawn,0); assert.equal(u[109]&4,4);
u[25]=0; frame(1,target|angry); assert.match(selected,/table 487/);
// GU break counters start at byte 144. Detached geometry is reported in bit zero separately.
for(const zen of [0,1]) {
    setup(zen,3);
    const tip=(1<<4)|(1<<11)|(1<<24), cut=1<<25;
    frame(1,target|spawn,0);
    assert.equal(u[110]&(tip|cut),zen?tip|cut:0);
    assert.equal(u[111]&(tip|cut),zen?tip:0);
    u[34]=2<<16;frame(1,target,0);
    assert.equal(u[109]&16,0);
    u[36]=1<<16;frame(1,target,0);
    assert.equal(u[109]&16,zen?16:0);
    assert.equal(u[115],zen?21:0);
    for(const flag of [64,128,1024,256]) {
        frame(1,flag,0);assert.equal(u[109]&16,0);
    }
    for(const flag of [65,64,64,66]) {
        frame(68,flag,1);
        assert.equal(u[112],1<<14);assert.equal(u[113],1<<14);
    }
    u[10]=1<<14;frame(1,target|spawn,0);
    assert.equal(u[112],1<<14);assert.equal(u[113],0);
    u[10]=1;frame(1,target,0);
    assert.equal(u[109]&16,0);
    assert.equal(u[111]&(tip|cut),zen?cut:0);
    for(let t=0;t<32;t++) {
        setup(zen,t);frame(1,target|spawn);const before=selected;
        setup(zen,t);u[10]=1;frame(1,target|spawn);assert.equal(selected,before);
    }
}
console.log(`PASS: 14 tables / 70 bands / 2240 tickets in WASM; ${checks} quest selector cases; blind, phases, turn, trace, chains and interruption`);
