// Exercise Relink's optional FX V1 port against the *linked* release guest.
// The mock host owns only the reply and the supplied GU scene state.
const assert = require('node:assert/strict');
const path = require('node:path');
const build = process.env.FZ_BUILD;
const {asset, wasm} = require('./wasm_fixture.cjs')(build, 'frost');
const data = require(path.join(build, 'toa/combat.json'));
const walls = data.shots.filter(s => s.clip === 125);
assert.deepEqual(walls.map(s => s.frame), [88,108,212,232,362,382,402]);
assert.deepEqual(walls.map(s => s.frame+s.phases[1][0]), [154,178,278,302,428,452,472]);
assert.deepEqual(walls.map(s => s.frame+s.delay), [162,182,286,306,436,456,476]);
assert.deepEqual(walls.map(s => s.phases[1][2]), [5,6,5,6,7,9,8]);
assert.deepEqual(walls.map(s => s.angle+s.phases[0][4]), [0,0,90,90,45,45,45]);
for (const [i,s] of walls.entries()) {
    assert.deepEqual(s.phases[0].slice(0,4), [0,1264,0,i<4?[1,1,1]:[.85,1,.8]]);
    assert.equal(s.phases[1][1],1264);
    assert.equal(s.phases[0][4],s.phases[1][4]);
}
assert.equal(data.particles.patches.length,12);
const events=data.particles.events;
assert.deepEqual(events.filter(e=>e[0]===46&&e[3]===1263&&e[4]===10).map(e=>e[1]),[24,30,36,42,48]);
assert.deepEqual(events.filter(e=>e[0]===100&&e[3]===1264&&e[4]===20).map(e=>e.slice(1,3)),[[88,25],[88,30]]);
for (const [name,models] of Object.entries({
    '1262:6':[36,103], '1262:29':[108,109,110,111,146,147,148,149],
    '1263:10':[38,2], '1264:20':[96,18,101],
    '1264:5':[51,50,45,23], '1264:14':[25,136], '1264:12':[74,132,75,133],
})) {
    const actual=data.particles.routes[name].map(row=>row[0]);
    for(const id of models)assert(actual.includes(id),name+' missing model '+id);
}
let api,x,instance,vertices=0,status=0,contact=[100,0,200],camera=true,accepted=0;
const attacks=[],rays=[];
const bytes=(p,n)=>Buffer.from(api.memory.buffer,p,n);
const text=(p,n)=>bytes(p,n).toString();
const u=(p,n)=>new Uint32Array(api.memory.buffer,p,n);
const f=(p,n)=>new Float32Array(api.memory.buffer,p,n);
const rm={
    rm_asset_read(p,n,out,max) {
        const src=asset(text(p,n));
        assert(src.length<max);
        return src.copy(bytes(out,max));
    },
    rm_log(level,p,n) {
        assert.equal(level,0,text(p,n));
        if(text(p,n).endsWith('playback accepted'))accepted++;
    },
    rm_event_add:()=>1, rm_setting_bool:()=>0, rm_config_get_bool:()=>0, rm_pcm_v1:()=>0,
    rm_register_monsters_v2(p,n,exchange){x=exchange;return 0;},
    rm_monster_combat_v1:()=>-1, rm_monster_world_v1:()=>-1,
    rm_scene_atlas_v1:()=>0,
    rm_scene_submit_v1(flags,p,n) {
        assert(flags&4);
        vertices+=n;
        assert(vertices<=6144);
        return 0;
    },
    rm_monster_pose_v1(p) {
        if(!camera)return -1;
        u(p,7).set([instance,1,62,0xffffffff,0x3fffffff],2);
        const v=f(p,788);
        v.set([2e6,16,16/9,50,0,400,-4200,0,1,0,0,400,0],7);
        for(let j=0;j<62;j++)v.set([1,0,0,0,1,0,0,0,1,j*2,180+j,200],20+12*j);
        return 0;
    },
    rm_monster_trace_v1(p,out) {
        const r=f(p,11);
        rays.push([...r.slice(4,10)]);
        if(r[5]!==r[8]){
            u(out,3)[2]=1;
            f(out,8).set([r[4],24,r[6]],5);
        }
        return 0;
    },
    rm_monster_action_v1(p) {
        const a=u(p,6);
        if(a[2]===1||a[2]===2)attacks.push(a[5]);
        return 0;
    },
    rm_monster_action_state_v1(i,p) {
        u(p,7).set([instance,1,i,status,255],2);
        f(p,14).set([...contact,30],10);
        return 0;
    }
};
api=new WebAssembly.Instance(new WebAssembly.Module(wasm),{rm}).exports;
assert.equal(api.rmod_init(),0);
const ptr=api.rmod_fx_port_v1(), header=u(ptr,7), view=f(ptr+28,14);
const reply=new Int32Array(api.memory.buffer,ptr+980,14);
assert(ptr&&x);
assert.deepEqual([header[0],header[1],header[3]],[1036,1,20]);
const manifest=[];
for(let i=0;i<header[3];i++){
    const p=header[2]+i*164;
    const b=bytes(p+4,160),end=b.indexOf(0);
    assert(end>0);
    manifest.push('effects/'+u(p,1)[0]+'/'+b.toString('ascii',0,end));
}
assert.deepEqual(manifest.map(x=>Number(x[8])),[0,0,0,0,1,1,1,2,2,2,3,3,3,4,4,4,4,5,5,5]);
assert.deepEqual(manifest.sort(),Object.keys(require('./expected-vfx.json')).filter(n=>n.startsWith('effects/')).sort());

const spawn=517,retire=128;
function think(id,move,sample,flags=4,marker=0,delta=1,actor=17) {
    instance=actor;
    const base=u(x,125);
    base.fill(0);
    base.set([104,1,id,actor,flags,7,move,0,10000,10000,0,move]);
    f(x,125).set([sample,delta,0,0,0,0,0,1600,1600,0,0],12);
    base[23]=marker;
    base.set([436,2,0,1],26);
    api.rmod_monster_think_v2(x);
}
function frame(accept=true) {
    vertices=0;
    const last=header[4];
    api.draw_combat(1);
    if(reply[0]<=0) {assert.equal(header[4],last);return [];}
    assert.equal(header[4],last+1);
    assert(header[5]<=8);
    assert(header[6]<=1 && view[0]>=0 && view[0]<=6);
    if(header[6]) {
        assert.deepEqual([...view.slice(1,12)],[0,400,-4200,0,0,1,0,1,0,16,2e6]);
        assert(Math.abs(view[13]-1/Math.tan(25*Math.PI/180))<1e-5);
        assert(Math.abs(view[12]*16/9-view[13])<1e-5);
    }
    const commands=[],slots=new Set();
    reply.fill(0,6);
    for(let i=0;i<header[5];i++) {
        const p=ptr+84+i*112,[op,slot,index,seed,flags]=u(p,5),v=f(p,28);
        assert((op===1||op===6) && slot<8 && !slots.has(slot));
        slots.add(slot);
        const bit=1<<slot;
        if(op===1) {
            assert(header[6] && (reply[1]&(1<<index)) && !(reply[3]&bit) && seed);
            assert(v[9]>0 && v[9]<=256 && v[10]>0 && v[10]<=1 && v[11]===1);
            assert([...v.slice(5,12)].every(Number.isFinite));
            if(accept)reply[3]|=bit;
        } else {
            assert(reply[3]&bit);
            if(accept)reply[3]&=~bit;
        }
        commands.push({op,index,slot,flags,pos:[...v.slice(5,8)],yaw:v[8],rgb:[...v.slice(16,19)]});
        reply[6+i]=accept?1:-5;
    }
    reply[5]=header[4];
    if(commands.length)api.rmod_fx_complete_v1(header[4]);
    return commands;
}
const tick=(...args)=>{think(...args);return frame();};
const plays=commands=>commands.filter(c=>c.op===1).map(c=>c.index);
// Old host, warming bank, failed route, missing camera and declined receipt.
// Each consumes its event once and leaves native scene drawing independent.
for(const [state,mask] of [[0,0],[-2,0],[1,0],[2,1]]) {
    reply.set([state,mask,0,0,1]);
    assert.deepEqual(tick(150,125,88,spawn),[]);
    assert(vertices>0);
}
reply.set([2,63,0,0,1]);
camera=false;
assert.deepEqual(tick(150,125,88,spawn),[]);
assert.equal(header[6],0);
camera=true;
assert.deepEqual(tick(150,125,89),[]);
think(150,125,108);
assert.deepEqual(plays(frame(false)),[1]);
assert.equal(accepted,0);
assert.deepEqual(tick(150,125,109),[]);
assert.equal(reply[3],0);
assert.deepEqual(plays(tick(150,125,154)),[0]);
assert.equal(accepted,1);
assert.deepEqual(tick(150,125,154,4,0,0),[]);
assert.equal(view[0],0);
assert.deepEqual(tick(150,125,154,retire).map(c=>c.op),[6]);

// Independent simulation ticks may cross triggers between two game frames.
attacks.length=0;
const marks=[],breaks=[];
for(let t=87;t<=478;t+=3){
    const batch=tick(150,125,t,t===87?spawn:4,0,3);
    assert.equal(view[0],3);
    for(const c of batch)(c.index===1?marks:breaks).push([t,c.pos,c.yaw]);
    reply[3]=0; // Prior bursts naturally finished.
}
assert.equal(marks.length,7);
assert.equal(breaks.length,7);
assert.deepEqual(attacks,walls.map(s=>s.row));
for(const [i,s] of walls.entries()){
    assert(marks[i][0]-s.frame>=0 && marks[i][0]-s.frame<3);
    const lateness=breaks[i][0]-s.frame-s.phases[1][0];
    assert(lateness>=0 && lateness<3);
    assert.deepEqual(marks[i].slice(1),breaks[i].slice(1));
    assert(Math.abs(marks[i][2]-(s.angle+s.phases[0][4])*Math.PI/180)<1e-6);
}
attacks.length=rays.length=0;
tick(150,59,58,spawn);
assert.equal(rays.length,4);
tick(150,60,38,5);
tick(150,60,45);
assert(vertices>0);
const blocks=tick(150,60,46);
assert.deepEqual(plays(blocks),[0,0,0,0]);
assert.deepEqual(blocks.map(c=>c.pos),[[0,24,1600],[850,24,-850],[-850,24,850],[850,24,850]]);
assert.equal(attacks.length,0);
tick(150,60,46,retire);
rays.length=0;
tick(150,130,251,spawn);
const before=attacks.length;
tick(150,130,252);
const fan=rays.filter(r=>r[1]===r[4]);
assert.equal(fan.length,8);
assert.equal(new Set(fan.map(r=>r[0]+','+r[2])).size,8);
assert.equal(attacks.length,before);
tick(150,130,253,retire);

// SDT 11 uses fixed terrain points across combo transitions. Releasing
// them affects only rendering. Aborting the combo clears unspent marks.
tick(150,150,62,spawn);
tick(150,151,2,5);
tick(150,7,0,5);
const n=attacks.length;
assert.deepEqual(tick(150,165,82,5).map(c=>c.pos),
    [[-43,24,-2150],[-516,24,-1250],[878,24,-1005],[-1669,24,-100],[0,24,100]]);
assert.equal(attacks.length,n);
tick(150,165,83,retire);
tick(150,160,64,spawn);
tick(150,160,130);
tick(150,160,188);
tick(150,161,1,5);
assert.deepEqual(tick(150,165,83,5).map(c=>c.pos),[[0,24,0],[-850,24,-270],[975,24,-249]]);
tick(150,160,64,spawn);
tick(150,160,65,256);
assert.deepEqual(tick(150,165,83,5),[]);
tick(150,165,83,retire);

// Both silver variants, a pool at the original distance threshold, then
// a projectile contact and a terrain cloud for each bird palette.
for(const id of [330,586]){
    assert(plays(tick(id,150,140,spawn)).includes(3));
    tick(id,150,141,retire);
}
tick(330,135,200,spawn);
status=1;contact=[0,0,1999];
assert(!plays(tick(330,135,201)).includes(2));
contact=[0,0,2000];
assert.deepEqual(plays(tick(330,135,202)),[2]);
assert(!plays(tick(330,135,203)).includes(2));
tick(330,135,204,retire);
for(const id of [174,430,686]){
    status=0;
    const shot=tick(id,108,108,spawn,1);
    assert.deepEqual(plays(shot),[5]);
    assert.equal(shot[0].flags,2);
    assert.deepEqual(shot[0].rgb.map(v=>Math.round(100*v)),id===430?[100,52,69]:id===686?[81,100,100]:[100,100,100]);
    status=3;contact=[80,40,120];
    const cloud=tick(id,108,109);
    assert.deepEqual(plays(cloud),[4]);
    assert.deepEqual(cloud[0].rgb,shot[0].rgb);
    tick(id,108,110,retire);
}
// Multiple actors share one 60 Hz camera clock. Stop only the retiring
// owner's slots. Never overwrite a live slot or defer an excess PLAY.
status=0;
for(let k=0;k<8;k++)think(174,108,108,spawn,1,1,30+k);
assert.deepEqual(frame().map(c=>c.slot),[0,1,2,3,4,5,6,7]);
assert.equal(view[0],1);
assert.equal(reply[3],255);
assert.deepEqual(tick(150,125,88,spawn),[]);
assert.deepEqual(tick(174,108,109,retire,0,1,34).map(c=>[c.op,c.slot]),[[6,4]]);
assert.deepEqual(tick(150,125,89),[]);
think(150,125,108);
think(150,125,109);
assert.deepEqual(frame().map(c=>[c.index,c.slot]),[[1,4]]);
assert.equal(view[0],2);
console.log('PASS FX V1 | 6 ports, 7 ice walls, 4 blocks, 8 radial shards, pool, 3 mists, camera, receipts and 8 slots');
