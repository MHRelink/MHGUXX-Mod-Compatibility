// Exercise the release bytecode against a small Relink V2 host, without changing the draw table.
import assert from 'node:assert/strict';
import {readFileSync as read} from 'node:fs';
import {fileURLToPath} from 'node:url';
const build=process.env.FZ_BUILD || fileURLToPath(new URL('../../../build',import.meta.url));
import fixture from '../../../tests/wasm_fixture.cjs';
const {unified,asset,frame,wasm:code,atlas:checkAtlas}=fixture(build,'hypnoc');
const dir=build+'/hypnoc/';
const ai=JSON.parse(read(dir+'ai-source.json')), content=read(dir+'content.json'), pcm=asset('voice.pcm');
const wasm=new WebAssembly.Module(code);
let species=174,signals=0,channels=0,soundCalls=[],mem,x,cmd=[],submitted=0,plays=0,stop=0,pose=true,bank=true,status=0;
let combat=null, action=0, part=0, stagger=0, trap=0, broken=0, gains=[];
let beak=0,jointReady=1;
let area=7,hp=10000,world=null,routeLogs=[],denied=false,worldReads=0;
let atlas,vertices=[],textured=true,eye=-500,life=86,position=[0,0,180],poseId=0,farZ=5000;
const u=a=>mem.readUInt32LE(a), w=(a,v)=>mem.writeUInt32LE(v,a), f=a=>mem.readFloatLE(a), put=(a,v)=>mem.writeFloatLE(v,a);
const rm={
  rm_asset_read(p,n,q,m){
    const name=mem.toString('ascii',p,p+n);
    if(name==='voice.pcm'){assert(m>pcm.length);return bank?pcm.copy(mem,q):-1}
    assert(unified);const raw=asset(name);assert(raw.length<=m);return raw.copy(mem,q)
  },
  rm_pcm_v1(p){switch(u(p+4)){
    case 1:if(!u(p+16))assert.equal(u(p+24)*2,pcm.length);else assert(unified);break;
    case 2:assert.equal(u(p+16),0);soundCalls.push([u(p+8),u(p+20),u(p+24)]);assert((u(p+20)+u(p+24))*2<=pcm.length);assert.equal(u(p+28),48000);
      assert.equal(f(p+32),f(p+36));assert(f(p+32)>0 && f(p+32)<=.311);gains.push(f(p+32));plays++;break;
    case 3:stop++;break; default:assert.fail('unknown PCM op');}return 0},
  rm_event_add(p,n,_,q,m){assert.equal(mem.toString('ascii',p,p+n),'host.frame');assert.equal(mem.toString('ascii',q,q+m),frame);return 1},
  rm_register_monsters_v2(p,n,q){assert.deepEqual(mem.subarray(p,p+n),asset('content.json'));x=q;return 0},
  rm_log(l,p,n){
    assert.equal(l,0);const msg=mem.toString('ascii',p,p+n);
    if(msg.startsWith('forest:'))routeLogs.push(msg);
  },
  rm_monster_world_v1(p){
    worldReads++;
    assert.equal(u(p),1356);assert.equal(u(p+4),1);
    assert(!mem.subarray(p+8,p+1356).some(Boolean));
    if(!world)return -1;
    const {flags=0,instance=u(x+12),setId=83,revision=6,hunters=(u(x+16)&4)?1:0,count=2,edit=null}=world;
    [instance,flags,setId,revision,0,hunters].forEach((v,i)=>w(p+8+4*i,v));
    w(p+44,count);w(p+64,hunters?1:0);
    const row=p+140+48;
    [13,15,9,1,area,2000,4000,769,1].forEach((v,i)=>w(row-48+4*i,v));
    [species,setId,revision,8,area,hp,13200,action,1].forEach((v,i)=>w(row+4*i,v));
    if(edit)edit(row);
    return 0;
  },
  rm_monster_combat_v1(p){
    assert.equal(u(p),72);assert.equal(u(p+4),1);
    if(!combat)return -1;
    const {reaction=0,part=255,other=255,rows=[],guarded=false,instance=u(x+12)}=combat;
    w(p+8,instance);w(p+12,(reaction?1:0)|(guarded?2:0));
    for(const [i,a] of rows)w(p+16+4*i,a);
    w(p+48,rows.length);w(p+52,rows.at(-1)?.[0]??255);w(p+56,reaction);w(p+60,part);w(p+64,other);
    return 0;
  },
  rm_monster_pose_v1(p){if(!pose)return -1;w(p+8,poseId||u(x+12));w(p+12,1);w(p+16,1);w(p+20,1);
    [farZ,1,1.7,55,0,0,eye,0,1,0,0,0,0,1,0,0,0,1,0,0,0,1,10,20,30].forEach((v,i)=>put(p+28+i*4,v));return 0},
  rm_monster_action_state_v1(i,p){
    assert(i<4);w(p+8,u(x+12));w(p+16,i);w(p+20,status);
    if(status===1){position.forEach((n,j)=>put(p+40+4*j,n));put(p+52,life)}
    if(status===3){put(p+40,200);put(p+48,300)}return 0
  },
  rm_monster_trace_v1(ray,out){assert.equal(f(ray+16),100);assert.equal(f(ray+36),150);w(out+8,1);put(out+24,42);return 0},
  rm_monster_action_v1(p){assert.equal(u(p+4),1);cmd.push(Buffer.from(mem.subarray(p,p+80)));return denied && u(p+8)===22?-1:0},
  rm_scene_atlas_v1(width,height,p,bytes){
    atlas=checkAtlas(width,height,mem.subarray(p,p+bytes));
    const densities=new Set();
    for(let i=0;i<65536;i++){
      assert.equal(atlas.readUInt32LE(4*i)&0xffffff,0xffffff);
      const density=atlas[4*i+3],x=i%128,y=(i>>8)%128;
      if(x<2 || x>=126 || y<2 || y>=126)assert.equal(density,0);
      densities.add(density);
    }
    assert(densities.size>240);
    return textured?0:-1;
  },
  rm_scene_submit_v1(flags,p,n,fade){
    assert.equal(flags,textured?4:2);assert.equal(fade,0);
    assert(n>0 && n<=216 && n%6===0);
    for(let i=0;i<n;i++,p+=28){
      const vs=[0,4,8,12,16,20].map(k=>f(p+k)),color=u(p+24);
      assert(vs.every(Number.isFinite));
      assert(vs[2]>0 && vs[2]<=vs[3],JSON.stringify({i,vs,color,p,n}));
      for(const uv of vs.slice(4))assert(textured?uv>0 && uv<1:Math.abs(uv)===1);
      if(unified&&textured)assert(vs[4]>.5 && vs[4]<.75 && vs[5]>.375 && vs[5]<.5);
      assert((color&255)>0 && (color&255)<=113);
      vertices.push([...vs,color]);
    }
    submitted+=n;return 0;
  }
};
if(unified)Object.assign(rm,{rm_config_get_bool:()=>0,rm_setting_bool:()=>1});
assert.deepEqual(WebAssembly.Module.imports(wasm).map(i=>`${i.module}.${i.name}`).sort(),Object.keys(rm).map(k=>'rm.'+k).sort());
let api=new WebAssembly.Instance(wasm,{rm}).exports;mem=Buffer.from(api.memory.buffer);
bank=false;assert.equal(api.rmod_init(),1);bank=true;assert.equal(api.rmod_init(),0);
const o=x+436;
function tick(id,move,flags=4,sample=2,dist=600,bearing=0,mark=0,damage=0,dt=1,version=2){
  cmd=[];mem.fill(0,x,x+500);
  [104,1,species,id,flags,area,move,action,hp,13200,broken,move].forEach((v,j)=>w(x+j*4,v));
  w(x+112,part);mem[x+136+part]=stagger;put(x+128,trap);
  put(x+48,sample);put(x+52,dt);put(x+80,dist);put(x+84,bearing);w(x+92,mark);w(x+100,damage);w(x+96,channels);w(x+432,signals);
  w(x+104,436);w(x+108,version);w(x+116,jointReady);mem[x+144+6]=beak;put(x+216,12);
  const before=worldReads;
  const next=api.rmod_monster_think_v2(x);
  if(unified)assert(worldReads-before<=1, 'duplicate world read');
  return next;
}
const paths=[[36],[18,11,19],[40,41],[106],[105],[108],[51],[102],[17],[52,57],[103],[109]];
const {monsters,quests}=JSON.parse(content), controller=monsters[0].controller;
const programs=[ai,...['078','082'].map(n=>JSON.parse(read(dir+'ai-source-'+n+'.json')))];
const voiceBanks=JSON.parse(read(dir+'voice-source.json'));
assert.deepEqual(monsters.map(m=>m.id),[174,430,686]);
assert.deepEqual(quests.map(q=>q.required_species),[174,430,686]);
assert.deepEqual(voiceBanks.map(b=>b.form),[174,430,686]);
assert.equal(controller.moves.flatMap(m=>m.hits??[]).length,23);
for(const [i,chain] of paths.entries()){
  assert.deepEqual(ai.macros[i].clips,chain);
  for(const [j,k] of chain.entries())assert.equal(controller.moves.find(m=>m.id===k).next,chain[j+1]??1);
}
// Seed each possible first draw. All row weights and their ordering come from the PC parse.
const seed=[];
for(let i=1;seed.filter(Boolean).length<32 && i<50000;i++)seed[(Math.imul(i^0xa3513e,1664525)+1013904223)>>>27]??=i;
assert.equal(seed.filter(Boolean).length,32);
let rolls=0;
const side=[[123,123,124,51],[125],[120,121,122],[110],[111],[112],[113],[112,113,102],[1]];
for (const [kind,program] of programs.entries()){
  species=monsters[kind].id;
  const ctrl=monsters[kind].controller, sampled=new Set(), node=id=>ctrl.moves.find(m=>m.id===id);
  assert.equal(ctrl.moves.length,kind===2?54:37);
  assert.equal(ctrl.attack_rows,kind===2?28:19);
  assert.equal(ctrl.moves.flatMap(m=>m.hits??[]).length,kind===2?41:23);
  assert.deepEqual(program.macros.map(m=>m.clips),kind===2?[...paths,...side]:paths);
  for(const macro of program.macros)for(const [j,k] of macro.ids.entries()){
    assert.equal(node(k).clip,macro.clips[j]);
    assert.equal(node(k).next,macro.ids[j+1]??1);
  }
  assert.deepEqual(program.thresholds,kind===2?[450,1000,2000,3000]:[450,1000,2700,5000]);
  for(const [angry,state] of ['calm','angry'].entries()) for(const [band,dist] of [449.9,...program.thresholds].entries()){
    const expected=program.weights[state][band].flatMap(([slot,count])=>Array(count).fill(slot));
    assert.equal(expected.length,32);
    for(const [i,slot] of expected.entries()){
      const id=seed[i],flags=4+angry*16, start=program.macros[slot].ids[0]; sampled.add(slot);rolls++;
      const first=tick(id,1,flags+512,2,dist,45);
      if([1,6,11].includes(slot)||slot>=12)assert.equal(first,start);
      else {
        assert.equal(first,6);
        for(let t=0;t<70;t++)assert.equal(tick(id,6,flags,t,dist,45),-1);
        assert.equal(tick(id,6,flags+2,70,6000,-90),start,'pending attack lost or redrawn');
      }
      assert.equal(tick(id,1,128),-1);
    }
  }
  assert.equal(sampled.size,kind===2?19:11);
  assert(!sampled.has(4) && !sampled.has(13));
  for(const [k,lo,hi,rate,min] of program.pursuit){
    tick(2,k,4,lo,min,-90);assert.equal(f(o+36),-rate);
    tick(2,k,4,hi,500,90);assert.equal(f(o+36),0);
    if(min){tick(2,k,4,lo,199.9,90);assert.equal(f(o+36),0)}
  }
  tick(2,1,128);
  // Test actual release calls, not just whether the cue fits inside the page.
  soundCalls=[];gains=[];
  tick(9,1,516,0);tick(9,108,4,108,1200,0,1);
  channels=1;tick(9,36);tick(9,36);channels=0;
  tick(9,18,5,0);tick(9,68,65);tick(9,68,64);tick(9,68,128);
  assert.deepEqual(soundCalls,voiceBanks[kind].cues.map(c=>[9,c.first,c.count]));
  for(const [i,g] of [.30,.24,.23,.27,.31].entries()){
    assert(Math.abs(gains[i]-g/(1+(i===1?1200:600)/3500))<1e-6);
  }
  for(const distance of [0,3500,14000]){
    tick(9,1,517,0,distance);
    assert(Math.abs(gains.at(-1)-.30/(1+distance/3500))<1e-6);
    tick(9,1,128);
  }
  assert.equal(ctrl.combat,true);assert.equal(ctrl.air_reaction,162);assert.equal(ctrl.air_slain,163);
  for(const slot of [7,14,20])for(part=0;part<8;part++){
    action=2560+slot;
    tick(9,66,33);
    assert.equal(u(o+28),[64,61,62,160,161,64,60,63][part]);assert(u(o)&32);
    tick(9,66,32);assert.equal(u(o)&32,0);
  }
  part=3;action=2567;
  for(const [sig,left,expected] of [[8,0,31],[16,0,76],[32,0,164],[0,5,96]]){
    signals=sig;trap=left;tick(9,66,33);assert.equal(u(o+28),expected);
  }
  trap=signals=0;
  tick(9,162,33);assert.equal(u(o+28),162);
  tick(9,66,33+8192);assert.equal(u(o+28),66);
  combat={reaction:14,part:5,other:4};tick(9,66,33);assert.equal(u(o+28),161);
  tick(9,1,128);combat=null;action=0;
  for(const [i,limit] of [400,450,450,600,600,350,400,350].entries()){
    part=i;tick(9,1,517,0);
    combat={rows:[[i,limit-1]]};assert.equal(tick(9,36,4,12),-1);
    combat={rows:[[(i+1)%8,1]]};assert.equal(tick(9,36,4,13),-1);
    combat={rows:[[i,1]]};const next=tick(9,36,4,14);
    assert.equal(next,[64,61,62,160,161,64,60,63][i]);
    combat={rows:[[i,limit+1]]};
    assert.equal(tick(9,next,5,0),-1);assert.equal(tick(9,next,6,300),-1);
    assert.equal(tick(9,36,4,10),-1);
    tick(9,36,128);combat=null;
  }
  part=4;tick(9,1,517,0);stagger=1;
  assert.equal(tick(9,36,4,5),161);
  stagger=0;part=0;tick(9,1,128);
  // Per-contact reports are consumed once, even on a hit-stop callback.
  const strike=(report=null,dt=1,move=36,sample=15,flags=4,loss=0)=>{
    combat=report;
    const next=tick(9,move,flags,sample,600,0,0,loss,dt);
    combat=null;return next;
  };
  const leg={rows:[[3,600]]}, flinch={...leg,reaction:3,part:3};
  const fresh=()=>{tick(9,1,128);action=0;part=3;stagger=0;tick(9,1,517,0)};
  for(const report of [{...flinch,guarded:true},{...leg,reaction:6},{...leg,instance:91}]){
    fresh();assert.equal(strike(report),-1);
    for(let i=0;i<50;i++)assert.equal(strike(),-1);
  }
  fresh();assert.equal(strike(null,1,36,16,12,1400),-1); // unassigned HP loss
  assert.equal(strike(leg,0),-1);assert.equal(strike(null,0),-1);
  assert.equal(strike(),160);
  fresh();assert.equal(strike(flinch),-1); // delay until the native pose is known
  action=2567;assert.equal(strike(null,1,66,0,33),-1);
  assert.equal(u(o+28),160);assert(u(o)&32);
  action=0;assert.equal(strike(leg),-1);
  for(let i=0;i<45;i++)assert.equal(strike(),-1);
  assert.equal(strike(flinch),-1);assert.equal(strike(),160); // no group 10, use fallback
  fresh();stagger=3;assert.equal(strike(),160);
  fresh();stagger=14;assert.equal(strike(leg,1,1,0,261),-1);
  stagger=0;assert.equal(strike(),-1);assert.equal(strike({rows:[[3,1]]}),-1);
  assert.equal(strike({rows:[[3,0xffffffff],[6,1400]]},1,6,4),160);
  fresh();assert.equal(strike(leg,1,18),-1);
  for(let i=0;i<90;i++)assert.equal(strike(null,1,18),-1);
  assert.equal(strike(),-1);
  if(kind===2){fresh();assert.equal(strike(leg,1,122,41),-1);
    assert.equal(strike(null,1,122,42),160);}
  tick(9,1,128);
  part=0;
  tick(9,1,517,0);
  combat={rows:[[3,600]]};tick(9,18,4,1);
  combat=null;tick(9,1,1024);assert.equal(u(o+12),0);
  assert.equal(tick(9,1,261,0),-1);assert.equal(tick(9,36,4,5),-1);
  broken=0x101;tick(9,68,65);assert.equal(u(o+12),0x4000);assert.equal(u(o+16),0x4000);
  tick(9,68,64);assert.equal(u(o+16),0x4000);assert.equal(u(o+4),0);
  tick(9,68,128);assert.equal(u(o+12),0);
  broken=0x4101;tick(9,1,517,0);assert.equal(u(o+12),0x4000);assert.equal(u(o+16),0);
  broken=0;tick(9,1,128);
}
assert.equal(rolls,960);
console.log('PASS: 8 part reactions, delayed native/fallback, multi-hit, pause, stale and guarded reports, counter reset, queue expiry, death and respawn');
species=174;
assert.equal(tick(1,1,516,2,1000,0,0,600),114);assert(u(o)&4);assert.equal(f(o+40),3600);
assert.equal(tick(2,1,516,2,1000,-45),5);assert.equal(tick(1,114,6,58),108);
assert.equal(tick(2,5,1024),-1);assert.equal(tick(2,5,6,70),-1);
assert.equal(tick(2,1,36+1),-1);assert.equal(u(o+28),60);assert.equal(tick(2,1,64),-1);
assert.equal(tick(0,1),-1);assert.equal(tick(2,1,4+16384),-1);assert.equal(tick(2,1,4,2,600,0,0,0,1,3),-1);
for(const [k,lo,hi,rate,min] of ai.pursuit){
  tick(2,k,4,lo,min,-90);assert.equal(f(o+36),-rate);
  tick(2,k,4,hi,500,90);assert.equal(f(o+36),0);
  if(min){tick(2,k,4,lo,199.9,90);assert.equal(f(o+36),0)}
}
assert.equal(controller.attack_rows,19);
assert.deepEqual(controller.moves.find(m=>m.id===103).markers,[{at:100,bit:3}]);
tick(3,103,4,100,600,0,8);const fog=cmd[0];
assert.deepEqual([8,12,16,20,76].map(j=>fog.readUInt32LE(j)),[2,3,16,17,34]);
assert.equal(fog.readFloatLE(68),250);assert.equal(fog.readFloatLE(72),80);
tick(3,1,128);
for(const [move,row,radius,duration,point] of [[108,16,260,20,[200,0,300]],[52,18,350,120,[100,42,150]]]){
  tick(3,move,4,108,1000,0,1);status=3;tick(3,1,4,0);assert.equal(cmd.length,1);
  const cloud=cmd[0];assert.equal(cloud.readUInt32LE(20),row);assert.equal(cloud.readUInt32LE(16),2);
  assert.deepEqual([32,36,40].map(j=>cloud.readFloatLE(j)),point);
  assert.equal(cloud.readFloatLE(68),radius);assert.equal(cloud.readFloatLE(72),duration);
  tick(3,1,4,0);assert.equal(cmd.length,0);tick(3,1,128);status=0;
}
for(const [move,count] of [[17,2],[105,3],[108,1],[52,1]]){
  submitted=0;const before=plays;tick(3,move,4,108,1000,0,(1<<count)-1);assert.equal(cmd.length,count+(move===52));
  assert.equal(plays,before+1);
  const shots=cmd.filter(b=>b.readUInt32LE(8)===1);assert.equal(shots.length,count);
  shots.forEach((b,i)=>{assert.equal(b.readUInt32LE(12),i);assert.equal(b.readUInt32LE(20),move===52?15:14);
    assert.equal(b.readFloatLE(40),130);assert.equal(b.readFloatLE(68),move===52?300:150);
    assert(Math.abs(Math.hypot(...[56,60,64].map(j=>b.readFloatLE(j)))-30)<0.01)});
  api[frame](1);api[frame](1);assert.equal(submitted,count*36);
  status=1;tick(3,move,4,100,500,0,1);assert(cmd.every(b=>b.readUInt32LE(8)!==1));status=2;tick(3,1,128);status=0;
}
for(const [distance,angle] of [...ai.aim,[701,35],[3000,-10]]){
  tick(3,108,4,108,distance,0,1);assert(Math.abs(cmd[0].readFloatLE(60)+30*Math.sin(angle*Math.PI/180))<0.002);
}
pose=false; tick(3,108,4,108,1400,0,1);assert.equal(cmd[0].readFloatLE(32),12);
for (const move of [18,40,52]){
  let sum=0,peak=0,dz=0;
  for(let i=0;i<=ai.tracks[move].at(-1)[0];i++){
    tick(4,move,i?4:5,i,9000);dz+=f(o+52);if(!cmd.length)continue;
    assert.equal(cmd[0].readUInt32LE(8),move===18?24:28);
    sum+=cmd[0].readFloatLE(move===18?24:16);peak=Math.max(peak,sum);
  }
  assert(Math.abs(peak-Math.max(...ai.tracks[move].map(p=>p[1])))<0.01);
  assert(Math.abs(dz-ai.tracks[move].at(-1)[2])<0.05);
  if(move===18){
    const landing=controller.moves.find(m=>m.id===11);assert.equal(landing.flight.mode,4);
    assert(Math.abs(sum+landing.end*landing.flight.velocity[1])<0.01);
    tick(4,11,21,0);assert.equal(cmd.length,0);assert.equal(f(o+32),1);
  }
}
assert(plays && stop);
for(let id=1;id<=4;id++)tick(id,1,128);
pose=true;
species=686;
const silver=monsters[2].controller;
const node=id=>silver.moves.find(m=>m.id===id);
assert.deepEqual(node(124).links,[{to:125,max:3000}]);
assert.deepEqual([126,128,129,51].map(k=>node(k).next),[128,129,51,1]);
assert.deepEqual([123,223,124,212,213,220].map(k=>node(k).clip),[123,123,124,112,113,1]);
assert.deepEqual([212,213,220].map(k=>node(k).end),[72,76,60]);
assert.equal(node(121).flight.mode,4);
assert.deepEqual(node(121).flight.velocity,[0,-75,0]);
assert.equal(node(122).interrupt,42);
// Test the airborne command contract enforced by the runtime. A moving target
// must not turn a committed leap. Distances beyond 5000 are capped.
for(const dist of [0,750,2900,8000]){
  let x=0,z=0,h=0;
  for(let t=0;t<139;t++){
    assert.equal(tick(77,120,t?20:533,t,t<=60?dist:300,t<=60?30:120),-1);
    assert.equal(f(o+32),1);
    if(t<60){assert.equal(cmd.length,0);continue}
    for(const c of cmd){
      assert.equal(c.readUInt32LE(8),24);
      const [dx,dy,dz]=[20,24,28].map(j=>c.readFloatLE(j));
      assert(Math.hypot(dx,dy,dz)<=96);
      assert.equal(c.readUInt32LE(16),dy>0?1:2);
      x+=dx;z+=dz;h+=dy;
    }
  }
  assert(Math.abs(h-1500)<0.1);
  assert(Math.abs(x-Math.min(dist,5000)/2)<0.1);
  assert(Math.abs(z-Math.min(dist,5000)*Math.cos(Math.PI/6))<0.1);
  assert.equal(tick(77,121,21,0),-1);
  signals=131072;assert.equal(tick(77,121,20,20),122);signals=0;
  assert.equal(tick(77,122,5,0),-1);
  assert.equal(tick(77,122,4,41,50),-1);
  assert.equal(tick(77,122,4,42,dist),dist<=3000?126:-1);
  if(dist>3000)assert.equal(tick(77,122,4,43,50),-1);
  tick(77,1,128);
}
const dodges=new Set();
for(let id=10;id<=19;id++){
  assert.equal(tick(id,220,517,0,400),-1);
  assert.equal(tick(id,220,4,3,1000.01),-1);
  assert.equal(tick(id,220,0,4,100),-1);
  assert.equal(tick(id,220,6,60,500),-1);
  const dodge=tick(id,220,4,6,1000);assert([111,112,113].includes(dodge));dodges.add(dodge);
  tick(id,1,128);
}
assert.equal(dodges.size,3);
// Simultaneous owners have separate turn queues, anger and projectile masks.
for(const [i,m] of monsters.entries()){
  species=m.id;tick(30+i,1,516,0,900,0,0,i===1?599:5);
  tick(30+i,108,4,108,600,0,i===2?1:0);
  assert.equal(cmd.length,i===2?1:0);
}
for(const [i,m] of monsters.entries()){
  species=m.id;status=3;tick(30+i,1,4,2,900,45,0,1);status=0;
  assert.equal(cmd.length,i===2?1:0);assert.equal(!!(u(o)&4),i===1);
  tick(30+i,1,1024);tick(30+i,1,261,0);
  assert.equal(tick(30+i,6,6,70),-1);
  tick(30+i,1,128);
}
for(const bad of [0,74,78,82,331,587,942,4095,...(unified?[]:[330,586,150])]){
  species=bad;const n=plays;assert.equal(tick(5,1,516),-1);
  assert.equal(plays,n);assert.equal(cmd.length,0);assert.equal(u(o),0);
}
for(const speciesId of [174,430,686,430]){
  species=speciesId;tick(42,1,516,0);assert.equal(u(o),1);
  signals=8;tick(42,1,37,1);assert.equal(u(o+28),31);signals=0;
  tick(42,1,128);
}
// Simulate the actual movement clock, independently of clip speed or wall time.
// GU may unload this same actor while the player alone leaves the area.
const relocations=()=>cmd.filter(c=>c.readUInt32LE(8)===22);
function travelTick(move=1,flags=4,sample=3,dt=1){
  action=3*256+128+Math.min(move,126);
  return tick(71,move,flags,sample,650,0,0,0,dt);
}
function runClock(n,flags=4){
  while(n>0){
    const step=Math.min(n,8);
    travelTick(36,flags,9,step);
    assert(!relocations().length);n-=step;
  }
}
function startTravel(life=10000,source=7){
  world={};area=source;hp=life;routeLogs=[];
  travelTick(1,517,0,0);
  assert.equal(relocations().length,0);
}
function request(to){
  assert.equal(travelTick(),165);
  assert.equal(cmd.length,1);
  const c=cmd[0];
  assert.deepEqual([8,12,16,20,24,28].map(j=>c.readUInt32LE(j)),[22,8,species,83,6,to]);
  assert.equal(routeLogs.at(-1),'forest: request '+area+' -> '+to);
}
function accepted(){
  world.flags=512;assert.equal(travelTick(165,5,0),-1);
  assert.equal(routeLogs.at(-1),'forest: request accepted');
  assert(!relocations().length);assert(u(o)&2);assert(Math.abs(f(o+36))<=2.5);
  world.flags=0;
}
function arrived(to){
  travelTick(165,1024);area=to;
  assert.equal(travelTick(1,261,0),-1);
  assert.equal(routeLogs.at(-1),'forest: arrived '+to);
  assert.equal(relocations().length,0);
}
for(const monster of monsters){
  species=monster.id;
  assert(monster.controller.preserve_area);
  const gesture=monster.controller.moves.find(m=>m.id===165);
  assert.deepEqual(gesture,{id:165,clip:29,next:1,interrupt:1});
  startTravel();
  for(const target of [4,5,7]){
    const before=worldReads;
    runClock(5398);
    runClock(24,0); // target left
    runClock(8,36); // hit reaction
    runClock(48);  // back in combat, recover before the next idle frame
    // Unified targeting may read once per live update. The route code
    // must share that read, including on the frame that asks to leave.
    assert(worldReads-before<=(unified?Math.ceil(5398/8)+1+48/8:0));
    for(const [flags,sig,d,trapTime,channel] of [[0,0,1,0,0],[4,0,0,0,0],[12,0,1,0,0],
      [8196,0,1,0,0],[4,4,1,0,0],[4,8,1,0,0],[4,128,1,0,0],[4,65536,1,0,0],[4,0,1,1,0],[4,0,1,0,1]]){
      signals=sig;trap=trapTime;channels=channel;
      travelTick(1,flags,2,d);assert(!relocations().length);
      signals=trap=channels=0;runClock(48);
    }
    request(target);accepted();
    assert(!routeLogs.some(m=>m==='forest: arrived '+target));
    travelTick(165,1024);travelTick(1,261,0);
    assert(!routeLogs.some(m=>m==='forest: arrived '+target)); // did not actually move
    arrived(target);
  }
  travelTick(1,128);
  startTravel(5280);
  runClock(1798);travelTick();assert(!relocations().length);
  request(4);accepted();arrived(4);
  runClock(1799);travelTick();assert(!relocations().length); // flee at low HP once
  runClock(3599);request(5);accepted();
  runClock(304);assert(routeLogs.at(-1).includes('still in original'));
  assert.notEqual(travelTick(),165);
  arrived(5);travelTick(1,128);
  startTravel(4000);runClock(1800);request(4);
  travelTick(165,5,0);assert(routeLogs.at(-1).includes('no acknowledgement'));
  assert.equal(travelTick(165,4,1),1);
  assert.notEqual(travelTick(),165);runClock(900);request(4);
  travelTick(165,1024);travelTick(1,261,0);
  assert.notEqual(travelTick(),165);travelTick(1,128);
}
for(const bad of [null,{count:0},{count:11},{instance:72},{revision:256},{setId:65535},{hunters:0},{hunters:3},
  {flags:1},{flags:128},{flags:512},{edit:p=>w(p-48,species)},
  ...[[4,84],[8,7],[12,1],[12,10],[16,3],[20,1],[24,99],[28,2567],[32,0]].map(([offset,value])=>({edit:p=>w(p+offset,value)}))]){
  startTravel(3400);world=bad;runClock(1800);
  assert.notEqual(travelTick(),165);assert(!relocations().length);assert(!routeLogs.length);
  world={};travelTick();assert(!relocations().length);
  travelTick(1,128);
}
for(const [source,life] of [[0,3500],[8,3500],[12,3500],[7,660],[7,0]]){
  startTravel(life,source);runClock(5400);travelTick();assert(!relocations().length);travelTick(1,128);
}
startTravel(3500);runClock(1800);denied=true;
assert.notEqual(travelTick(),165);assert.equal(relocations().length,1);
assert.deepEqual(routeLogs,['forest: host declined, resume hunt']);
denied=false;travelTick();assert(!relocations().length);travelTick(1,128);
startTravel(3400);runClock(1800);request(4);
world={flags:512,revision:7};travelTick(165,5,0);
assert(!routeLogs.some(m=>m.includes('accepted')));
travelTick(1,128);world=null;area=7;hp=10000;action=0;
console.log('PASS: forest 7 -> 4 -> 5 -> 7, early retreat once, roster identity, conditions, denied/late requests, timeout, same-area resume');
function drawOnce(){
  vertices=[];submitted=0;
  api[frame](0);assert(!submitted);api[frame](1);api[frame](1);
  assert.equal(submitted,vertices.length);
  return vertices;
}
function intensity(batch){return batch.reduce((v,x)=>v+(x[6]&255),0)}
function extent(batch){
  const xs=batch.map(v=>v[0]/v[3]);
  return Math.max(...xs)-Math.min(...xs);
}
const distinct=batch=>new Set(batch.map(row=>row[6]>>>8)).size;
for(const form of monsters){
  species=form.id;
  for(const [move,mask,count] of [[108,1,1],[17,3,2],[105,7,3],[52,1,1]]){
    status=0;tick(44,move,517,108,1500,0,mask);
    const launch=drawOnce();assert.equal(launch.length,count*36);
    assert.equal(distinct(launch),4);assert.equal(drawOnce().length,0);
    status=1;life=81;tick(44,move,4,115);
    const body=drawOnce();assert.equal(body.length,launch.length);assert.notDeepEqual(body,launch);
    life=1;tick(44,move,4,118);assert(intensity(drawOnce())<intensity(body)*.1);
    life=0;tick(44,move,4,119);assert(!drawOnce().length);
    status=4;tick(44,1,4,0);assert(!drawOnce().length);
    tick(44,1,128);
  }
  for(const [move,frames] of [[108,20],[103,80],[52,120]]){
    status=0;tick(44,move,517,108,1500,0,move===103?8:1);
    if(move!==103){status=3;tick(44,1,4,0)}
    status=1;
    const mistAt=left=>{life=left;tick(44,move,4,112);return drawOnce()};
    const start=mistAt(frames-1),mid=mistAt(frames*.6),end=mistAt(1);
    assert.equal(mid.length,move===103?42:54);
    assert(extent(mid)>extent(start)*1.12);
    assert(intensity(end)<intensity(mid)*.40);
    if(move===103){tick(44,66,33);assert(!drawOnce().length)}
    status=4;tick(44,1,4,0);assert(!drawOnce().length);tick(44,1,128);
  }
  status=0;
  for(const flags of [32,64,128,256,1024]){
    tick(44,108,517,108,1500,0,1);tick(44,1,flags);
    assert(!drawOnce().length);tick(44,1,128);
  }
}
species=174;
for(const [cam,far,pid,canPose] of [[-500,2,0,true],[0,5000,0,true],[10,5000,0,true],[-500,5000,31,true],[-500,5000,0,false]]){
  eye=cam;farZ=far;poseId=pid;pose=canPose;
  tick(44,108,517,108,1500,0,1);
  assert.equal(cmd.length,1);assert(!drawOnce().length);tick(44,1,128);
}
eye=-500;farZ=5000;poseId=0;pose=true;life=86;status=0;
for(let id=101;id<=108;id++)tick(id,105,517,108,1500,0,7);
assert.equal(drawOnce().length,8*3*36);
for(let id=101;id<=108;id++)tick(id,1,128);
// A valid watch point is required. A beak break grants one shiny per actor, also across an area reload.
for(species of [174,430,686]){
  part=6;stagger=0;beak=0;jointReady=1;
  tick(11,1,517,0);assert.equal(u(o)&256,0);
  stagger=1;tick(11,1);assert.equal(u(o)&256,0);
  beak=1;jointReady=0;tick(11,1);assert.equal(u(o)&256,0);
  jointReady=1;tick(11,1);assert.equal(u(o)&256,256);assert.equal(u(o+56),0);
  tick(11,1);assert.equal(u(o)&256,0);
  tick(11,1,1024);tick(11,1,257);assert.equal(u(o)&256,0);
  tick(11,1,128);beak=0;stagger=2;
  tick(11,1,517,0);assert.equal(u(o)&256,256);
  tick(11,1,128);
}
part=stagger=0;species=174;
console.log('PASS: three beaks, one native drop request, missing watch point, suspend and respawn');
// If a host cannot allocate an atlas, retain a layered alpha-only fallback.
textured=false;
const fallback=new WebAssembly.Instance(wasm,{rm}).exports;
mem=Buffer.from(fallback.memory.buffer);assert.equal(fallback.rmod_init(),0);
const primary=api;api=fallback;
tick(44,108,517,108,1500,0,1);assert.equal(drawOnce().length,36);
tick(44,1,128);api=primary;mem=Buffer.from(api.memory.buffer);textured=true;
console.log('PASS: 4 vapor tiles, translucent flight, animated mouth, impact and ground haze, fade, clipping, 8 owners, clean teardown, no-atlas fallback');
console.log('PASS: release WASM, 960 PC draws, 45 chains, 15 audio calls, three actors, silver leap/land/finish/dodge, turns, rage, mist, shots, pose, flight, suspend and retirement');
