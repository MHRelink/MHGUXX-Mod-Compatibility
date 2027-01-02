// Drive the shipped WASM callbacks. Never substitute a JS implementation
// for the C condition clock, row selection, pose requests or recovery.
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path');
const build=process.env.FZ_BUILD||path.resolve(__dirname,'../../build');
const {asset:file,wasm}=require('../../tests/wasm_fixture.cjs')(build,'frost');
const ctrl=JSON.parse(file('content.json')).monsters.find(m=>m.id===150).controller;
const combat=JSON.parse(fs.readFileSync(path.join(build,'toa/combat.json')));
const lengths=[79,179,113,177,11,117];
const states=ctrl.reaction_tracks;
assert.equal(ctrl.reaction_frames,960);
assert(!ctrl.grip_frames && !ctrl.grip_pose && !ctrl.grip_tracks);
assert.deepEqual(states.map(t=>[t.id,t.frames,t.loop_from??null]),lengths.map((n,i)=>[190+i,n,[1,4].includes(i)?0:null]));
const flagged=Object.entries(combat.src).filter(([,s])=>s.freeze);
assert.deepEqual(flagged.map(([n,s])=>[+n,s.freeze]),[[16,2],[20,1],[21,2],[23,1],[41,2],[43,1],[55,1],[83,2]]);
assert.deepEqual([...new Set(combat.shots.filter(s=>combat.src[s.shell].freeze).map(s=>s.shell))].sort((a,b)=>a-b),[16,20,21,23,41,43]);
for(const i of [8,9,18])assert(combat.particles.routes['1262:'+i].length);
let api,ptr,instance=0,submitted,active,opts,events,errors=0;
const buffer=(p,n)=>Buffer.from(api.memory.buffer,p,n);
const words=(p,n)=>new Uint32Array(api.memory.buffer,p,n);
const real=(p,n)=>new Float32Array(api.memory.buffer,p,n);
const host={
 rm_asset_read(p,n,d,c){const a=file(buffer(p,n).toString());assert(a.length<=c);a.copy(buffer(d,c));return a.length},
 rm_setting_bool:()=>1,rm_config_get_bool:()=>0,rm_event_add:()=>1,rm_pcm_v1:()=>0,
 rm_scene_atlas_v1:()=>0,rm_scene_submit_v1:()=>0,rm_monster_pose_v1:()=>-1,rm_monster_trace_v1:()=>-1,
 rm_monster_combat_v1:()=>assert.fail('hypnoc dispatch'),rm_monster_action_state_v1:()=>-1,
 rm_log(l,p,n){if(l){assert(opts?.reject,buffer(p,n).toString());errors++}},
 rm_register_monsters_v2(p,n,x){assert(buffer(p,n).equals(file('content.json')));ptr=x;return 0},
 rm_monster_world_v1(p){
    if(opts.noWorld)return -1;
    const w=words(p,339);assert.deepEqual([...w.slice(0,2)],[1356,1]);w.fill(0,2);
    w[2]=instance+(opts.stale?1:0);w[6]=opts.target??2;w[7]=opts.hunters??4;w[16]=opts.kind??1;
    w[12]=events.length;
    for(const [i,e] of events.entries()){
      w.set([e.kind??3,e.player??2,255,e.power??40,e.row??combat.src[e.src].row,777,1],155+10*i);
    }
    return 0;
 },
 rm_monster_action_v1(p){
    const u=words(p,20),v=real(p,20);
    if(u[2]===26){
        assert.deepEqual([...u.slice(0,4)],[80,1,26,0]);
        assert(u[4]===0 || (u[4]===1 && ((opts.hunters??4)&(1<<u[5]))));
        return 0;
    }
    assert.deepEqual([...u.slice(0,4)],[80,1,32,0]);
    assert(!submitted);assert(u[4]>=190&&u[4]<=195);
    const t=states[u[4]-190];
    assert(v[5]>=0&&(t.loop_from===0||v[5]<t.frames));
    assert.equal(v[6],0);assert(v[7]>0&&v[7]<=1);
    if(opts.reject)return -1;
    submitted={id:u[4],sample:v[5],weight:v[7]};return 0;
 }
};
api=new WebAssembly.Instance(new WebAssembly.Module(wasm),{rm:host}).exports;
assert.equal(api.rmod_init(),0);
let hp,steps=0;
const SOLO=1<<19,READY=1<<20,ACTIVE=1<<21,INPUT=1<<22,IMMUNE=1<<23,HOT=1<<24;
function tick(o={}){
 opts=o;submitted=null;events=o.events??[];steps++;
 const u=words(ptr,131),f=real(ptr,131);
 if(o.spawn){instance++;active=false;hp=100}
 hp=o.hp??hp;
 u.fill(0);u.set([104,1,150,instance,4|(o.spawn?513:0)|(o.flags??0),8,7,0,100,100,0,7]);
 f[13]=o.dt??1;u.set([436,2],26);
 u[106]=o.action??65536;u[107]=hp;
 u[108]=(o.signals??(1|SOLO|READY))|((o.accept??active)?ACTIVE:0)|(o.input?INPUT:0);
 api.rmod_monster_think_v2(ptr);assert.equal(u[109]&1024,0);
 active=!!submitted;return submitted;
}
function contact(src=20,opt={}){
 assert(!tick({spawn:true}));
 assert(!tick({events:[{src}],action:64<<16|3,signals:SOLO|1,hp:81,...opt}));
}
function start(src=20,opt={}){
 contact(src);
 const p=tick(opt);assert.equal(p?.id,combat.src[src].freeze===1?190:194);
 assert.equal(p.sample,0);return p;
}
function play(src,opt={},dt=1){
 let p=start(src,opt),sequence=[],clock=0;
 while(p){
    if(sequence.at(-1)?.[0]!==p.id)sequence.push([p.id,clock]);
    assert(clock<960);clock+=dt;p=tick({...opt,dt});
 }
 return [sequence,clock];
}
for(const dt of [.5,1,2,4,8]){
 const [seq,n]=play(20,{},dt);
 assert.deepEqual(seq.map(a=>a[0]),[190,191,193,194,195]);
 for(const [i,t] of [0,79,274,360,840].entries())assert.equal(seq[i][1],Math.ceil(t/dt)*dt);
 assert.equal(n,Math.ceil(957/dt)*dt);
}
assert.deepEqual(play(43,{flags:16}),[[[190,0],[191,79],[193,154],[194,240],[195,720]],837]);
assert.deepEqual(play(16),[[[194,0],[195,480]],597]);
for(const [src] of flagged)start(+src);
start();assert.equal(tick({dt:.5}).sample,.5);
for(let i=0;i<50;i++)assert.equal(tick({dt:0,input:true}).sample,.5);
start();for(let i=1;i<=47;i++)assert.notEqual(tick({input:true,dt:2}).id,192);
assert.equal(tick({input:true,dt:2}).id,192);
for(let i=1;i<113;i++)assert.equal(tick().id,192);
assert(!tick());
start(21);for(let i=0;i<10;i++)assert.equal(tick({input:true,dt:2}).id,194);
for(let i=20;i<469;i++)assert.equal(tick().id,194);
assert.equal(tick().id,195);
for(const flag of [64,128,256,1024,2048,4096,8192]){start();assert(!tick({flags:flag}));assert(!tick())}
for(const signal of [0,1,SOLO,SOLO|1,SOLO|1|READY|64,SOLO|1|READY|2,SOLO|1|READY|IMMUNE]){
 start();assert(!tick({signals:signal}));assert(!tick());
}
for(const o of [{hp:0},{hp:70},{accept:false},{noWorld:true},{stale:true},{kind:2},{target:1,hunters:2},{hunters:0},{reject:true},{spawn:true}]){
 start();assert(!tick(o));assert(!tick());
}
assert.equal(errors,1);
for(const e of [{src:20,player:1},{src:20,power:0},{src:20,kind:2},{src:20,kind:1},{row:0xffffffff},{src:52},{src:19}]) {
 contact(20,{events:[e]});assert(!tick());
}
contact(20,{hp:100});assert(!tick());assert(!tick());assert(!tick());assert(!tick({action:64<<16,hp:85}));assert(!tick());
// A guard, a separate hit one tick later, or a second knockdown during
// recovery must never reuse the old event. A fresh deep freeze can replace it.
contact(20,{hp:100});assert(!tick({action:64<<16,hp:85,signals:SOLO|1}));assert(!tick());
contact(20);assert(!tick({action:64<<16,hp:72,signals:SOLO|1}));assert(!tick());
contact(20);assert(!tick({action:64<<16,hp:72,signals:SOLO|1,events:[{src:16}]}));assert.equal(tick().id,194);
contact(20);assert(!tick({target:1,hunters:2}));assert(!tick());
start(16);assert.equal(tick({flags:32|1}).id,194);assert.equal(tick().id,194);
contact(20,{action:65536});assert(!tick());
contact(20,{events:[{src:20},{src:16}]});assert.equal(tick().id,194);
const falling={signals:SOLO|1|2,action:64<<16|5},gettingUp={signals:SOLO|1,action:64<<16|120};
contact(20);for(let i=0;i<40;i++)assert(!tick(falling));assert.equal(tick().id,190);
// Original row 16 has a long GU fall and a separate 64/120 get-up phase.
contact(16);for(let i=0;i<324;i++)assert(!tick(i<290?falling:gettingUp));assert.equal(tick().id,194);
contact(20);for(let i=0;i<481;i++)assert(!tick(falling));assert(!tick());
contact(20);assert(!tick({signals:SOLO|1,action:3<<16|2}));assert(!tick());
contact(20);assert(!tick(falling));assert(!tick({...gettingUp,hp:68}));assert(!tick());
for(const o of [{flags:0},{flags:16,signals:1|SOLO|READY|HOT},{flags:16,signals:1|SOLO|READY|IMMUNE},{flags:16,action:2<<16|2}]){
 for(let i=0;i<900;i++)assert(!tick({...o,spawn:i===0}));
}
for(let i=0;i<399;i++)assert(!tick({flags:16,spawn:i===0}));
assert.equal(tick({flags:16}).id,190);
console.log('PASS em150 | six in-place reactions, eight SDT flags, stagger, timer, escape, interruptions and protection | '+steps+' callbacks');
