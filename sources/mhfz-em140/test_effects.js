// Drive the shipping WASM with a synthetic camera and moving action slots.
// Run after build.py. No game process, saved game or network is required.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const build = process.env.FZ_BUILD || path.resolve(__dirname,'../../build');
const read = file => fs.readFileSync(path.join(build, file.startsWith('runtime_mods/') ? '' : 'shiginryu', file));
const {asset,wasm:code,unified,atlas:checkAtlas} = require('../../tests/wasm_fixture.cjs')(build,'silver');
const combat = JSON.parse(read('combat.json'));
const {routes,children,sequences} = combat.particles;
const range = n => Array.from({length:n},(_,i)=>i);
for (const [name,start,step] of [['1170:12',69,1],['1170:21',79,-1]]) {
    const keys = routes[name].filter(r=>sequences[r[5]]);
    assert.equal(keys.length,3);
    for (const row of keys) {
        assert.equal(row[3],3);
        assert.deepEqual(sequences[row[5]],range(11).map(i=>[i*2,start+step*i]));
    }
}
assert.deepEqual(children['1171:7'][0].slice(0,4),[0,900,10,8]);
assert.deepEqual(routes['1172:4'].map(r=>[r[0],r[4]]),[[28,0],[29,1]]);
assert.deepEqual(combat.effects.filter(r=>r[0]===148).map(r=>r.slice(1,5)),
    [[130,22,1170,12],[160,22,1172,4],[160,22,1170,12],[190,22,1170,12],
     [220,22,1170,12],[230,22,1170,21]]);
// G4 Sanctuary opening. The six wing origins and the two ground pulses
// live in different coordinate spaces. The latter have zero rotation.
assert.deepEqual(combat.volleys,[
    {frame:92,joint:61,speed:40,targets:[[1000,45],[900,0],[1000,-45],[1300,20],[1500,0],[1300,-20]]},
    {frame:164,joint:59,speed:40,targets:[[1000,20],[900,-25],[1000,-60],[1300,5],[1500,-15],[1300,-40]]}
]);
for (const [clip,fr,bank,sel] of [[161,50,1171,2],[162,350,1170,11]]) {
    const events=combat.effects.filter(r=>r[0]===clip && r[3]===bank && r[4]===sel);
    assert.deepEqual(events.map(r=>r.slice(1,6)),range(9).map(i=>[fr+i*20,255,bank,sel,1024]));
}
const wings=combat.effects.filter(r=>r[0]===161&&r[3]===1170&&r[4]===39);
assert.deepEqual(wings.map(r=>r.slice(1,3)),range(6).flatMap(i=>[59,59,34,61,61,36].map(j=>[40+i*30,j])));
assert.deepEqual(routes['1171:4'].map(r=>r[0]),[28,29,30]);
assert.deepEqual(routes['1171:14'].slice(-4).map(r=>r.slice(0,3)),range(4).map(i=>[59+i,2*i,60]));
assert.deepEqual(children['1171:16'].map(r=>r[4]),range(9).map(i=>[0,0,300*i]));
assert.deepEqual(routes['1171:6'].map(r=>[r[0],r[3]]),[[32,1],[31,1],[33,1],[32811,4]]);
for(const [m,first,n] of [[150,40,5],[156,2,3]]){
    const events=combat.effects.filter(r=>r[0]===m && r[3]===1170 && r[4]===12);
    assert.deepEqual(events.map(r=>[r[1],r[2],r[6]]),range(n).flatMap(i=>
        [[20,-100],[21,-100],[22,-50],[22,-250]].map(([j,z])=>[first+i*30,j,[0,0,z]])));
}
const wasm = new WebAssembly.Module(code);
const spawn=512, entry=1, target=4, reaction=32, slain=64, retired=128, area=256, suspend=1024, seek=2048, caught=4096;
let guest,ptr,handler,atlas=0,instance=0,zen=0,frame=0,clock=0,ready=true,roll=false;
let captured=[],submitting=false,collect=false,legacy=false,attempts=0,failAtlas=false;
let batches=0,vertices=0,peak=0,shown=0,frames=0,shots=[],slots=[];
let cameraZ=-4200,lookZ=0,tailX=0;
let flagsNow=0, probes=null, hunters=null, yaw=0, floor=null, headY=200, offsetX=0;
const wingPositions={61:[-500,900,120],59:[470,1250,200]};
const bytes=(p,n)=>Buffer.from(guest.memory.buffer,p,n);
const text=(p,n)=>bytes(p,n).toString();
const uint=(p,n)=>new Uint32Array(guest.memory.buffer,p,n);
const float=(p,n)=>new Float32Array(guest.memory.buffer,p,n);
const rm={
    rm_asset_read(p,n,dst,len) {
        const buf=asset(text(p,n));assert(buf.length<=len);
        buf.copy(bytes(dst,len));return buf.length;
    },
    rm_event_add(p,n,priority,name,len) {
        assert.equal(text(p,n),'host.frame');assert.equal(priority,0);
        handler=text(name,len);return 1;
    },
    rm_monster_combat_v1:()=>assert.fail('hypnoc dispatch'),
    rm_pcm_v1(p) {
        const command=uint(p,13);
        if(command[1]===2) assert.equal(command[4],unified?1:0);
        return 0;
    },
    rm_setting_bool:()=>1,rm_config_get_bool:()=>0,
    rm_monster_world_v1(p) {
        if (!hunters) return -1;
        const u=uint(p,35),f=float(p,35);
        u[7]=0;
        for (const [i,pos] of hunters.entries())if(pos){
            u[7]|=1<<i;
            f.set(pos,23+3*i);
        }
        return 0;
    },
    rm_monster_trace_v1(ray,out) {
        if (!probes) return -1;
        const r=float(ray,11), [x,y,z]=r.slice(4,7);
        assert.equal(x,r[7]);assert.equal(z,r[9]);assert(y>r[8]);
        probes.push([x,z]);
        if (floor===null) return -1;
        uint(out,3)[2]=1;
        float(out,8).set([x,floor,z],5);
        return 0;
    },
    rm_register_monsters_v2(p,n,x) {ptr=x;return 0;},
    rm_log(level,p,n) {
        const message=text(p,n);
        if (level && !(failAtlas && message.endsWith('atlas rejected'))) assert.fail(message);
    },
    rm_monster_pose_v1(p) {
        if (!ready) return -1;
        const u=uint(p,788),f=float(p,788);
        assert.equal(u[0],3152);assert.equal(u[1],1);
        u.set([instance,1,62,0xffffffff,0x3fffffff],2);
        f.set([2e6,16,16/9,50,0,400,cameraZ,0,1,0,0,400,lookZ],7);
        for (let j=0;j<62;j++) {
            const x=j===40||j===41?450:j===45||j===46?-450:0;
            const axes=j===22&&roll?[0,1,0,-1,0,0,0,0,1]:[1,0,0,0,1,0,0,0,1];
            const pos=wingPositions[j] || [j===22?tailX:x,j===22?600:j===53?headY:200,j===22?900:0];
            f.set([...axes,...pos],20+12*j);
        }
        return 0;
    },
    rm_monster_action_v1(p) {
        const u=uint(p,20),f=float(p,20),type=u[2],slot=u[3];
        assert(!(flagsNow&(slain|retired|suspend)),'action during terminal state');
        if(type===4){delete slots[slot];return 0;}
        assert([1,2].includes(type));assert(slot<32);
        const shot={type,row:u[5],start:f.slice(8,11),end:f.slice(11,14),v:f.slice(14,17),
                    radius:f[17],life:f[18],time:clock,frame};
        slots[slot]=shot;shots.push(shot);return 0;
    },
    rm_monster_action_state_v1(slot,p) {
        const s=slots[slot];assert(s);
        const t=clock-s.time;
        uint(p,7).set([instance,s.type,slot,t<s.life?1:4,255],2);
        float(p,14).set([...s.start,...s.end.map((x,i)=>x+t*s.v[i]),s.life-t],7);
        return 0;
    },
    rm_scene_atlas_v1(w,h,p,len) {
        checkAtlas(w,h,bytes(p,len));
        if(failAtlas)return -1;
        assert.equal(++atlas,1);return 0;
    },
    rm_scene_submit_v1(flags,p,n,depth) {
        assert(submitting,'scene submission outside host.frame');
        assert.equal(atlas,1);
        assert.equal(depth,0);
        attempts++;
        if(legacy && flags&128)return -1;
        assert.equal(flags&~1,legacy?4:132);
        assert(n>0 && !(n%3) && (vertices+=n)<=6144);
        assert(++batches<=2);
        const data=float(p,n*7),words=uint(p,n*7);
        let opaque=false;
        for (let i=0;i<data.length;i+=7) {
            if (!Number.isFinite(data[i]+data[i+1]+data[i+2]+data[i+3]) ||
                !(data[i+4]>=0 && data[i+4]<=1 && data[i+5]>=0 && data[i+5]<=1))
                assert.fail('invalid vertex at '+frame);
            if(unified)assert(data[i+5]<.5 && !(data[i+4]>=.5 && data[i+5]>=.375));
            if (words[i+6]&255)opaque=true;
        }
        if(collect)captured.push({flags,opaque,buffer:Buffer.from(bytes(p,n*28))});
        return 0;
    }
};
guest=new WebAssembly.Instance(wasm,{rm}).exports;
assert.equal(guest.rmod_init(),0);
assert.equal(typeof guest[handler],'function');

function think(move,at,flags=target,delta=1) {
    if(flags&spawn){++instance;slots=[];shots=[];clock=0;}
    const u=uint(ptr,125),f=float(ptr,125);
    u.fill(0);u.set([104,1,zen?586:330,instance,flags,8,move,0,100,100,0,move]);
    flagsNow=flags;
    f.set([at,delta,offsetX,0,0,0,0,1600,1600,0,yaw],12);
    u.set([436,2],26);
    frame=at;clock+=delta;
    guest.rmod_monster_think_v2(ptr);
}
function present() {
    captured=[];batches=vertices=0;submitting=true;
    guest[handler](1);submitting=false;
    peak=Math.max(peak,vertices);frames++;
    if(vertices)shown++;
    return vertices;
}
function tick(...args) {think(...args);return present();}
function stream(move,first,last,flags=target) {
    const list=[];
    for(let i=first;i<=last;i++)list.push(tick(move,i,flags|(i?0:entry)));
    return list;
}
function expectVisible(counts,label) {
    const gap=counts.findIndex(n=>!n);
    assert.equal(gap,-1,label+' gap at '+gap);
}

// An unavailable atlas on the first tick must be retried without waiting
// for a new hunt. A missing pose must not reuse an old camera.
failAtlas=true;
assert.equal(tick(148,130,spawn|entry|target),0);
failAtlas=false;
assert(tick(148,131)>0);
ready=false;assert.equal(tick(148,132),0);ready=true;
assert(tick(148,133)>0);
assert.equal(present(),0);
collect=true;
think(148,134);think(148,135);
guest[handler](2);assert(present()>0);
let frozen=captured;
assert(tick(148,135,target,0)>0);
assert.deepEqual(captured,frozen);
assert.equal(present(),0);
for(const stop of [reaction,area,seek,suspend,retired,slain]){
    think(148,226,spawn|target|entry);
    assert.equal(tick(148,227,target|stop),0);
    assert.equal(present(),0);
}
assert.equal(tick(68,430,spawn|slain|caught|entry),0);
assert(tick(68,430,spawn|slain|entry)>0);
assert(tick(68,431,slain)>0);
assert.equal(tick(68,432,retired|slain),0);

// The highlight must rotate with joint 22 while attached. Its world
// direction after release is independent of subsequent joint rotations.
function extents() {
    const v=captured.find(c=>c.flags&1);assert(v?.opaque);
    const xy=[[],[]];
    for(let i=0;i<v.buffer.length;i+=28)
        for(let h=0;h<2;h++)xy[h].push(v.buffer.readFloatLE(i+4*h));
    return xy.map(a=>Math.max(...a)-Math.min(...a));
}
assert(tick(148,200,spawn|entry|target)>0);
const vertical=extents();
roll=true;
tick(148,200,target,0);
const horizontal=extents();
assert(vertical[1]>5*vertical[0] && horizontal[0]>3*horizontal[1]);
roll=false;
collect=false;
tick(148,0,spawn|entry|target);
assert(stream(148,1,129).every(n=>n===0));
expectVisible(stream(148,130,290),'standard 148');
assert.equal(shots.length,1);
assert.deepEqual([shots[0].frame,shots[0].life,shots[0].radius],[226,8,300]);
const continuation=stream(149,0,110);
expectVisible(continuation.slice(0,72),'standard 149');
assert(continuation.slice(75).every(n=>!n));
assert.equal(shots.length,1);
const arms=stream(138,0,492);
expectVisible(arms.slice(10,450),'standard 138');
assert(arms.slice(451).every(n=>!n));

// Host frames can span multiple simulation ticks or fractional samples.
for (const step of [.5,2,2.5]) {
    tick(148,0,spawn|entry|target,step);
    for(let f=step;f<=290;f+=step) {
        const count=tick(148,f,target,step);
        if(f>=130)assert(count,'148 at '+f+' step '+step);
    }
    assert.equal(shots.length,1);
    for(let t=0;t<=69;t+=step)assert(tick(149,t,target|(t?0:entry),step),'149 at '+t+' step '+step);
}

// Use a wide view where both wings and all target locations are visible.
// Back-project the highlight bounds to distinguish the wings from the root.
function highlightBounds() {
    const v=captured.find(c=>c.flags&1);
    assert(v?.opaque);
    const scale=Math.tan(25*Math.PI/180);
    const x=[],y=[];
    for(let i=0;i<v.buffer.length;i+=28){
        x.push(-v.buffer.readFloatLE(i)*scale*16/9);
        y.push(400+v.buffer.readFloatLE(i+4)*scale);
    }
    return [Math.min(...x),Math.max(...x),Math.min(...y),Math.max(...y)];
}
zen=1;
probes=[];
collect=true;
assert.equal(tick(162,91,spawn|entry|target),0);
assert(tick(162,92)>0);
let box=highlightBounds();
assert(box[1]<-100 && box[2]>500,'first wing anchor');
assert.equal(probes.length,6);
const before=captured;
assert(tick(162,92,target,0)>0);
assert.deepEqual(captured,before);assert.equal(probes.length,6);
// The two GU damage tracks have their own small, low-alpha cue. Check
// its position against the live slot even while all six blades are up.
function cuePosition() {
    const cue=[];
    for(const {flags,buffer:b} of captured)if(flags&1)
        for(let i=0;i<b.length;i+=28)if(b.readFloatLE(i+16)<.125 && b.readFloatLE(i+20)>(unified ? .4375 : .875)){
            assert((b.readUInt32LE(i+24)&255)<=22);
            cue.push(b.readFloatLE(i+12)+cameraZ);
        }
    return cue;
}
const all=[tick(162,93),tick(162,94)];
assert.deepEqual(cuePosition(),Array(6).fill(0));
all.push(...stream(162,95,102));
assert.deepEqual(cuePosition(),Array(6).fill(240));
all.push(...stream(162,103,163));
assert.equal(shots.length,1);assert.equal(shots[0].frame,94);
assert.equal(probes.length,6);
assert(tick(162,164)>0);
assert.equal(probes.length,12);
box=highlightBounds();
assert(box[3]>1200 && box[3]<1600,'second wing anchor');
all.push(...stream(162,165,253));
expectVisible(all,'G4 blades and debris');
assert.deepEqual(shots.map(s=>s.frame),[94,166]);
for(const [i,[r,angle]] of combat.volleys.flatMap(v=>v.targets).entries()) {
    const a=angle*Math.PI/180;
    assert(Math.hypot(probes[i][0]-r*Math.sin(a),probes[i][1]-r*Math.cos(a))<.01);
}
assert(stream(162,254,349).slice(-30).every(n=>n===0));
expectVisible(stream(162,350,611),'G4 touchdown');
assert(stream(11,0,70).slice(-15).every(n=>n===0));

// Moving only the second wing changes only the second release. This
// avoids mistaking surviving debris from the first volley for a blade.
probes=null;
function launchBounds(height) {
    wingPositions[59][1]=height;
    tick(162,91,spawn|entry|target);
    tick(162,92);const first=captured;
    stream(162,93,164);
    // Select the blade highlight tile (t1) and measure the centre.
    // The tips change pitch as the wing moves away from the ground.
    const {buffer:b}=captured.find(c=>c.flags&1);
    const y=[];
    for(let i=0;i<b.length;i+=28){
        const u=b.readFloatLE(i+16),v=b.readFloatLE(i+20)*(unified?2:1);
        if(u>=.5&&u<.75&&v>=.25&&v<.5)y.push(400+b.readFloatLE(i+4)*Math.tan(25*Math.PI/180));
    }
    assert(y.length>0);
    return [first,(Math.min(...y)+Math.max(...y))/2];
}
const low=launchBounds(1250), high=launchBounds(1700);
assert.deepEqual(low[0],high[0]);
assert(Math.abs(low[1]-1250)<.01 && Math.abs(high[1]-1700)<.01);
wingPositions[59][1]=1250;

// At 30 Hz the simulation can cross 92 and 164 without landing on them.
// Test a nonzero yaw, a roster hole, a rear hunter and one out of range.
probes=[];yaw=90;offsetX=120;
hunters=[[120,0,-1200],[3121,0,0],null,[1100,0,250]];
tick(162,91,spawn|entry|target,2);
for(let i=93;i<=251;i+=2)assert(tick(162,i,target,2)>0);
assert.equal(probes.length,14);assert.equal(shots.length,2);
assert.deepEqual(probes[6],[1100,250]);assert.deepEqual(probes[13],[1100,250]);
assert.deepEqual(probes[1],[1020,0]);
hunters=null;yaw=offsetX=0;

// Changing only the height returned by the ground query must change the
// impact time. Changing the head position must not lift a ground pulse.
function lastVisible(height) {
    floor=height;
    tick(162,91,spawn|entry|target);
    return 92+stream(162,92,290).findLastIndex(n=>n>0);
}
const gone=lastVisible(null);
assert.equal(gone,lastVisible(0));assert(lastVisible(250)<gone);
floor=null;probes=null;
for(const m of [161,162]) {
    const at=m===161?118:401;
    tick(m,at,spawn|entry|target);
    const a=captured;
    headY=4000;
    tick(m,at,spawn|entry|target);
    assert.deepEqual(captured,a);
    headY=200;
}
// Cached strike points must not move with the tail after impact.
for (const [m,fr,reach] of [[150,140,1000],[156,108,600]]) {
    for (zen of [0,1]) {
        probes=[];tailX=-160;yaw=90;
        tick(m,fr-1,spawn|entry|target);
        assert.equal(probes.length,0);
        assert(tick(m,fr+1,target,2)>0);
        tailX=470;
        expectVisible(stream(m,fr+2,fr+12),'tail strike '+m);
        assert.deepEqual(probes,zen?[[reach-160,900]]:[]);
        assert.equal(shots.length,1);
        assert.deepEqual([...shots[0].start],[0,0,0]);
        assert(Math.abs(shots[0].end[0]-2500)<.01);
    }
}
yaw=tailX=0;probes=null;
collect=false;
// Check clipping with a moving camera, then render the same frozen
// simulation from in front and behind without a stale camera snapshot.
tick(162,91,spawn|entry|target);
const visible=tick(162,92);
lookZ=-5000;
assert.equal(tick(162,92,target,0),0);
lookZ=0;
assert.equal(tick(162,92,target,0),visible);
cameraZ=-16000;
for (const m of [144,145]) {
    tick(m,0,spawn|entry|target);
    const counts=stream(m,1,combat.moves[1][m]);
    assert(Math.max(...counts)>5000);
}
cameraZ=-4200;
tick(161,0,spawn|entry|target);
assert(stream(161,1,39).every(n=>n===0));
expectVisible(stream(161,40,271),'G4 charge');
for(const stop of [reaction,area,seek,suspend,retired,slain]) {
    tick(162,91,spawn|entry|target);
    expectVisible(stream(162,92,105),'airborne');
    assert.equal(tick(162,106,target|stop),0);
    assert(stream(11,0,100).every(n=>n===0));
}
zen=0;

// Verify all declared moves and each external attack. Let delayed
// launches resolve after move end, just as in the real chained controller.
let moves=0,attacks=0;
const perVariant=[];
for(zen of [0,1]){
    const stats={moves:0,attacks:0,peak:0};
    for(const [key,last] of Object.entries(combat.moves[zen])){
        const m=+key;
        const expected=combat.shots[zen].filter(s=>s.clip===m);
        const flags=m===68?slain:target;
        tick(m,0,flags|entry|spawn);
        const counts=stream(m,1,last,flags);
        if(m===137)expectVisible(counts.slice(171,283),'delayed impact');
        if(m===144)expectVisible(counts.slice(279),'falling columns');
        if(m===68)expectVisible(counts.slice(429),'slain');
        if(m!==68)stream(11,0,100);
        assert.equal(shots.length,expected.length,'action count '+zen+'/'+m);
        for(let i=0;i<shots.length;i++){
            const actual=shots[i],s=expected[i];
            assert.equal(actual.row,s.row);
            assert.equal(actual.life,s.life);
            assert(Math.abs(actual.radius-s.radius)<.001);
            assert.equal(actual.time-1,s.frame+s.delay,'attack tick '+m);
            const [x,y,z]=s.velocity,a=s.angle*Math.PI/180;
            const rotated=[x*Math.cos(a)+z*Math.sin(a),y,z*Math.cos(a)-x*Math.sin(a)];
            assert(actual.v.every((v,i)=>Math.abs(v-rotated[i])<.001));
        }
        attacks+=shots.length;moves++;stats.moves++;stats.attacks+=shots.length;
        stats.peak=Math.max(stats.peak,...counts);
    }
    perVariant.push(stats);
}
legacy=true;
attempts=0;
assert(tick(148,200,spawn|entry|target)>0);
assert.equal(attempts,batches+1);
attempts=0;assert(tick(148,201)>0);assert.equal(attempts,batches);
console.log('PASS: '+JSON.stringify({moves,attacks,frames,shown,peak,perVariant}));
