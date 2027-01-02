// Execute the packaged V2 controller. Model the action clock and never supply a move choice.
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto');
const build=process.env.FZ_BUILD||path.resolve(__dirname,'../../build');
const load=(name)=>fs.readFileSync(path.join(build,'toa',name));
const {asset,wasm,unified,frame,atlas:checkAtlas}=require('../../tests/wasm_fixture.cjs')(build,'frost');
const data=JSON.parse(load('combat.json')),info=JSON.parse(load('content.json'));
const source=JSON.parse(fs.readFileSync(path.join(__dirname,'../../assets/toa/events.json')));
const ctrl=info.monsters[0].controller;
const moves=new Map(ctrl.moves.map(m=>[m.id,m]));
const xflags={entry:1,end:2,target:4,rage:16,react:32,dead:64,retire:128,area:256,spawn:512,suspend:1024,seek:2048,caught:4096,ride:8192,replica:16384};
const {entry,end,target,rage,react,dead,retire,area,spawn,suspend,seek,caught,ride,replica}=xflags;
assert.equal(ctrl.attack_rows,46);
assert.equal(moves.size,40);
assert.equal(moves.get(169).clip,68);
assert.deepEqual(ctrl.jump_slain,{move:169,gravity:3.25,speed:80,impact:46});
assert.deepEqual([ctrl.initial,ctrl.reaction,ctrl.slain],[32,61,68]);
assert.deepEqual([data.ai.selected,data.ai.threshold,data.ai.ticks],[205,1500,2700]);
assert.deepEqual(data.ai.gains,[1,1.5,2,1,2,3,1.5,2,3,3,2]);
const emd=fs.readFileSync(path.join(__dirname,'../../assets/shiginryu/mhfemd.bin'));
for(const [index,table] of Object.entries(data.ai.tables)){
    assert.equal(table.offset,emd.readUInt32LE(emd.readUInt32LE(36)+4*index));
    const digest=crypto.createHash('sha256').update(emd.subarray(table.offset,table.offset+table.size)).digest('hex');
    assert.equal(digest,table.sha256);
    assert.equal(digest,index==='205'?'26106c7965bb6513d2ec50df836e591921cb2caf834201ff4de957a503a77d53':
            'b10e0f7e7350ed6a3e0eecdaca25e8f68c619531a6efb29fbbe74bdaac62d170');
}
const choices=data.ai.tables[205].choices;
assert(wasm.includes(Buffer.from(choices.flat(2))));
assert.equal(data.shots.length,61);
assert.equal(Object.keys(data.src).length,46);
assert.deepEqual(Object.values(data.src).map(r=>r.row).sort((a,b)=>a-b),Array.from({length:46},(_,i)=>i));
const hitRows=Object.fromEntries(Object.entries(data.src).map(([s,r])=>[r.row,+s]));
assert.deepEqual(ctrl.moves.flatMap(m=>(m.hits||[]).map(h=>[m.id,h.start,hitRows[h.row]])),[
    [21,16,1],[22,0,1],[23,0,1],[24,0,2],[33,0,4],[41,18,4],[46,60,10],[47,90,5],
    [55,48,6],[55,54,8],[56,48,7],[56,54,9],[140,72,37],[141,22,39],[141,146,40],
    [142,22,39],[142,146,40],[151,2,36],[155,90,45],[155,178,44],[155,206,46],[160,62,42]]);
for(const [i,chain] of source.controller.chains.entries()){
    if(i===15)continue;
    for(let j=0;j<chain.length;j++)assert.equal(moves.get(chain[j]).next,chain[j+1]??(i===14?141:7));
}
let g,ptr,handler,instance=0,clock=0,flags=0,sample=0,move=0,pose=false,atlas=0,hostFrame=false;
let pages=[],calls=[],fired=[],air=[],slots=[],alerts=[],vertices=0,peak=0,visible=0,frames=0;
let probes=0,stops=0,blocks=0,cancels=0,failAtlas=false;
const buf=(p,l)=>Buffer.from(g.memory.buffer,p,l),txt=(p,l)=>buf(p,l).toString();
const U=(p,n)=>new Uint32Array(g.memory.buffer,p,n),F=(p,n)=>new Float32Array(g.memory.buffer,p,n);
const rm={
 rm_asset_read(p,n,d,len){const bytes=asset(txt(p,n));assert(bytes.length<=len);bytes.copy(buf(d,len));return bytes.length},
 rm_event_add(p,n,priority,name,len){assert.equal(txt(p,n),'host.frame');assert.equal(priority,0);handler=txt(name,len);return 1},
 rm_setting_bool:()=>1,rm_config_get_bool:()=>0,
 rm_log(level,p,n){const m=txt(p,n);if(level&&!(failAtlas&&m.endsWith('atlas rejected')))assert.fail(m);if(level)alerts.push(m)},
 rm_register_monsters_v2(p,n,x){assert(buf(p,n).equals(asset('content.json')));ptr=x;return 0},
 rm_monster_world_v1:()=>-1,rm_monster_combat_v1:()=>assert.fail('hypnoc dispatch'),
 rm_pcm_v1(p){
    const u=U(p,13),f=F(p,13),page=u[4]-(unified?2:0);
    if(u[1]===1 && page<0) return 0;
    assert.equal(u[0],52);
    if(u[1]===1){
        const raw=asset('em150_'+page+'.pcm');
        assert(raw.length<=8*1024*1024 && raw.equals(buf(u[12],u[6]*2)));
        pages[page]=u[6];
    }else if(u[1]===2){
        assert.equal(u[2],instance);assert(u[6]&&u[5]+u[6]<=pages[page]);
        assert(u[7]>0&&u[7]<=192000&&f[8]>0&&f[8]<=1&&f[8]===f[9]);
        calls.push([move,sample,page,u[5],u[6],u[7]]);
    }else{assert.equal(u[1],3);stops++}
    return 0
 },
 rm_monster_pose_v1(p){
    if(!pose)return -1;
    const u=U(p,788),f=F(p,788);
    assert.deepEqual([...u.slice(0,2)],[3152,1]);
    u.set([instance,1,54,0xffffffff,0x3fffff],2);
    f.set([2e6,16,16/9,50,0,400,-4200,0,1,0,0,400,0],7);
    for(let j=0;j<54;j++)f.set([1,0,0,0,1,0,0,0,1,j*2,180+j,200],20+12*j);
    return 0
 },
 rm_monster_trace_v1(p,out){
    const ray=F(p,11);
    if(ray[5]===ray[8]){
        assert(move===130 && sample>=252);
        assert(Math.abs(Math.hypot(ray[7]-ray[4],ray[9]-ray[6])-7000)<.01);
        assert.equal(ray[10],0);
        probes++;
        return 0;
    }
    assert.equal(ray[4],ray[7]);assert.equal(ray[6],ray[9]);assert.equal(ray[5]-ray[8],1400);
    U(out,3)[2]=1;F(out,8).set([ray[4],24,ray[6]],5);probes++;return 0
 },
 rm_monster_action_v1(p){
    const u=U(p,20),f=F(p,20),kind=u[2],slot=u[3];
    assert(!(flags&(dead|retire|suspend|replica)));
    assert.equal(u[0],80);assert.equal(u[1],1);assert(slot<32);
    if(kind===28){assert.equal(slot,0);assert(Math.abs(f[4])<=1536);air.push([sample,f[4],f[5]]);return 0}
    if(kind===4){assert(slots[slot]);delete slots[slot];cancels++;return 0}
    assert([1,2].includes(kind)&&u[5]<46);
    assert(!slots[slot] || clock>=slots[slot].deadline);
    assert(f[17]>0&&f[17]<=2048&&f[18]>0&&f[18]<=3600);
    assert([...f.slice(8,19)].every(Number.isFinite));
    const item={move,sample,kind,row:u[5],origin:[...f.slice(8,11)],end:[...f.slice(11,14)],v:[...f.slice(14,17)],
        radius:f[17],life:f[18],deadline:clock+f[18],born:clock};
    fired.push(item);slots[slot]=item;return 0
 },
 rm_monster_action_state_v1(i,p){
    const shot=slots[i];assert(shot);
    U(p,7).set([instance,shot.kind,i,clock<shot.deadline?1:4,255],2);
    F(p,14).set([...shot.origin,...shot.end.map((v,j)=>v+(clock-shot.born)*shot.v[j]),shot.deadline-clock],7);
    return 0
 },
 rm_scene_atlas_v1(w,h,p,n){
    checkAtlas(w,h,buf(p,n));
    if(failAtlas)return -1;
    assert.equal(++atlas,1);return 0
 },
 rm_scene_submit_v1(kind,p,n,depth){
    assert(hostFrame&&atlas===1);assert.equal(depth,0);
    assert.equal(kind&~1,132);assert(n>0&&n%3===0&&(vertices+=n)<=6144);assert(++blocks<=2);
    const f=F(p,n*7);
    for(let i=0;i<n*7;i+=7){
        if(!Number.isFinite(f[i]+f[i+1]+f[i+2]+f[i+3])||!(f[i+4]>=0&&f[i+4]<=1&&f[i+5]>=(unified ? .5 : 0)&&f[i+5]<=1))
            assert.fail('invalid vertex for move '+move+' at '+sample);
    }
    return 0
 }
};
g=new WebAssembly.Instance(new WebAssembly.Module(wasm),{rm}).exports;
assert.equal(g.rmod_init(),0);assert.equal(handler,frame);
assert.deepEqual(pages,[4118957,263534]);
const u=U(ptr,125),f=F(ptr,125),b=buf(ptr,500);
function tick(m,at=0,fl=target,opts={}){
    if(fl&spawn){instance=opts.id??instance+1;clock=0;slots=[];air=[];fired=[];calls=[]}
    flags=fl;move=m;sample=at;
    let dt=opts.dt??1;clock+=dt;
    u.fill(0);
    u.set([104,1,150,instance,fl,8,m,0,opts.hp??100,100,opts.cut??0,moves.get(m).clip]);
    f.set([at,dt,0,0,0,0,0,1400,opts.dist??1400,opts.angle??0,opts.yaw??0],12);
    u[25]=opts.damage??0;u.set([436,2],26);u[108]=opts.signals??0;
    if(opts.part!==undefined)b[144+opts.part]=1;
    if(opts.stagger!==undefined)b[136+opts.stagger]=2;
    const res=g.rmod_monster_think_v2(ptr);
    assert(res===-1||moves.has(res));
    return res
}
function draw(){
    vertices=blocks=0;hostFrame=true;g[handler](1);hostFrame=false;
    if(vertices)visible++;frames++;peak=Math.max(peak,vertices);return vertices
}
const ids=[];
for(let i=1;ids.filter(Boolean).length<32&&i<10000;i++)ids[(((0x8150^i)||1)*176%0xff53)&31]=i;
assert.equal(ids.filter(Boolean).length,32);
const mapped=[0,21,55,46,47,41,59,25,100,110,120,125,130,140,150,155,160,59,47,41,41,150,25];
let cases=0;
const visited=new Set([32,61,68,169,7]);
for(const angry of [0,1])for(const dist of [0,700,700.1,1200,1200.1,1800,1800.1,2000,2000.1,3500,3500.1,6000]){
    const band=source.controller.limits.filter(x=>dist>x).length;
    const row=choices[angry][band];
    for(let t=0;t<32;t++)for(const angle of [-180,-135,-30,-15,-12,0,12,14,15,29,30,50,135,136,180]){
        const abs=Math.abs(angle),seq=[...row.slice(t),...row.slice(0,t)];
        const id=seq.find(i=>!([4,18].includes(i)&&abs<30||[19,20].includes(i)&&abs<15));
        assert(id);
        let expected=mapped[id];
        if(id===17&&dist>1800)expected=165;
        if(id>=18&&id<=20){
            if(abs>135)expected=155;
            else if(id!==19&&abs>29.5)expected=angle>0?55:56;
        }
        let result=tick(7,2,target|spawn|angry*rage,{id:ids[t],dist,angle});
        assert(Math.abs(f[117]-(angry?1.1:1))<1e-5);
        if(abs>12&&id!==6&&![55,56,125,155].includes(expected)){
            assert.equal(result,angle>0?8:9);visited.add(result);
            tick(result,10,target,{angle,dist});assert.equal(Math.abs(f[118]),0);
            tick(result,68,target,{angle,dist});assert.equal(f[118],angle);
            result=tick(result,92,target|end,{angle:0,dist});
        }
        assert.equal(result,expected,'ticket '+t+' macro '+id);
        const first=result;
        for(let i=0;i<10&&result!==7;i++){
            visited.add(result);
            let next=tick(result,source.clips[result]-1,target|end,{angle,dist});
            if(next===-1)next=moves.get(result).next;
            if(result===140)assert.equal(next,angle>=0?142:141);
            if(result===151)assert.equal(next,id===21?21:165);
            if(result===161)assert.equal(next,165);
            if(first===21&&result===21)assert.equal(next,dist>=2900?22:24);
            result=next;
        }
        assert.equal(result,7);cases++;
    }
}
assert.deepEqual(visited,new Set(moves.keys()));
for(const angry of [0,1]){
    const blind=source.controller[angry?'blind_enraged':'blind'].flatMap(([m,w])=>Array(w).fill(m));
    for(let i=0;i<32;i++)assert.equal(tick(7,2,target|spawn|angry*rage,{id:ids[i],signals:4}),blind[i]);
}
for(const flag of [react,seek,suspend,area,retire,0,dead|caught]){
    assert.equal(tick(7,2,target|spawn,{id:ids[0],angle:75,dist:600}),8);
    tick(8,15,flag);
    assert.equal(tick(8,92,target|end),-1);
}
for(const flag of [ride,replica,react,dead,suspend,area,seek,retire,0]){
    assert.equal(tick(7,2,flag|spawn),-1);
}
for(const [hp,gain] of [[100,1],[90,1.5],[80,2],[40,1.5],[20,3]]){
    tick(32,0,spawn|entry,{hp,damage:1500/gain-1});
    assert.equal(u[109]&4,0);
    tick(32,1,target,{hp,damage:1});assert.equal(u[109]&4,4);assert.equal(f[119],5400);
    tick(32,2,target|rage,{hp,damage:4000});assert.equal(u[109]&4,0);
}
for(const cut of [0,1])for(const part of [0,2,5]){
    tick(32,0,entry|spawn,{part,cut});
    assert.equal(u[110],31<<10);
    assert.equal(u[111],(part===2?0:1<<10)|(1<<(cut?11:12))|(1<<(part===0?14:13)));
    assert.equal(u[112],2);assert.equal(u[113],part===0?2:0);
    assert.equal(u[109]&16,!cut&&part===5?16:0);
    assert.equal(u[115],!cut&&part===5?17:0);
}
tick(7,0,spawn,{stagger:5});assert.equal(u[109]&16,0);
for(const flag of [dead,suspend,retire,area]){tick(7,0,flag,{part:5});assert.equal(u[109]&16,0)}
for(const move of [68,169])for(const flag of [dead|entry,dead,dead|end]){
    tick(move,0,flag,{part:0,cut:1});
    assert.equal(u[112],2|(1<<14));assert.equal(u[113],2|(1<<14));
}
tick(32,0,spawn|entry,{cut:1<<14});
assert.equal(u[112],2|(1<<14));assert.equal(u[113],0);
console.log('PASS em150 | '+cases+' EMD decisions, all 40 nodes, 64 blind tickets, rage, horn, wing and tail');
pose=true;
failAtlas=true;tick(46,24,spawn|entry|target);assert.equal(draw(),0);
failAtlas=false;tick(46,25);assert(draw()>0);
pose=false;tick(46,26);assert.equal(draw(),0);
pose=true;tick(46,27);assert(draw()>0);assert.equal(draw(),0);
assert.equal(alerts.length,1);
const cues=new Set(),voiceMap=new Map();
let total=0,played=0;
for(const [id,m] of moves){
    if(id===169)continue;
    const spec=data.shots.filter(s=>s.clip===id);
    let len=source.clips[m.clip],remaining=Math.max(len,...spec.map(s=>s.frame+s.delay+1));
    if(id===110)remaining=len;
    const history=[];
    for(let i=0;i<remaining;i++){
        const flag=(id===68?dead:target)|(i===0?spawn|entry:0);
        tick(id,i,flag);history.push(draw());
    }
    if(id===110){
        assert.equal(fired.length,0);
        for(let i=0;i<=12;i++){
            tick(111,i,target|(i?0:entry));draw();
            assert.equal(fired.length,i===12?4:0)
        }
        assert.deepEqual(fired.map(s=>s.sample),[12,12,12,12]);
        assert(fired.every(s=>s.row===data.src[51].row));
        fired.pop();
    }
    if(id===125){
        assert.deepEqual(fired.map(s=>s.sample),[162,182,286,306,436,456,476]);
        assert.deepEqual(fired.map(s=>hitRows[s.row]),[25,26,27,28,29,30,31]);
        assert.deepEqual(fired.map(s=>s.radius),[800,800,800,800,600,600,600]);
        assert.deepEqual(fired[0].origin,[1000,24,800]);assert.deepEqual(fired[3].end,[800,24,-1000]);
        for(const shot of fired){
            assert.equal(shot.kind,2);assert.equal(shot.life,4);
            assert(history.slice(shot.sample-30,shot.sample+4).every(Boolean));
        }
    }
    if(source.jumps[id]){
        const curve=source.jumps[id];
        let height=0,max=0;
        for(const [t,dy,probe] of air){
            height+=dy;max=Math.max(max,height);
            assert(t<curve.length && Math.abs(dy)<=191.001 && (probe===-1||probe===4));
        }
        assert(Math.abs(max-Math.max(...curve))<.01);
        assert(Math.abs(height)<.002);assert.equal(air.at(-1)[2],4)
    }else assert.equal(air.length,0);
    assert.equal(fired.length,spec.length,'shot count on '+id);
    for(const [i,s] of spec.entries()){
        const shot=fired[i];
        assert.equal(shot.row,s.row);assert.equal(shot.life,s.life);assert.equal(shot.radius,Math.fround(s.radius));
        if(id!==110)assert.equal(shot.sample,s.frame+s.delay);
        assert.equal(shot.kind,s.velocity[2]?1:2);
        if(shot.kind===1)assert.deepEqual(shot.v,s.velocity);
        else assert.equal(shot.origin[1],24+s.start[1]);
    }
    const expect=data.cues.filter(c=>c[0]===id);
    const plays=calls.filter(c=>c[0]===id);
    assert.equal(plays.length,expect.length,'voice count '+id);
    for(let j=0;j<plays.length;j++){
        const [,at,page,idx,n,hz]=plays[j],cue=expect[j][2];
        assert.equal(at,expect[j][1]);assert.equal(n,data.audio[cue].samples);
        const val=[page,idx,n,hz];
        if(voiceMap.has(cue))assert.deepEqual(voiceMap.get(cue),val);
        voiceMap.set(cue,val);cues.add(cue);played++;
    }
    total+=fired.length;
    tick(id,len,retire);assert.equal(draw(),0);
}
assert.equal(total,61);assert.equal(played,383);assert.equal(cues.size,40);
for(let i=0;i<2;i++){
    const spans=[...new Set([...voiceMap.values()].filter(v=>v[0]===i).map(v=>JSON.stringify(v.slice(1,3))))].map(s=>JSON.parse(s)).sort((a,b)=>a[0]-b[0]);
    let offset=0;for(const [start,count] of spans){assert.equal(start,offset);offset+=count}
    assert.equal(offset,pages[i]);
}
// Both the three delayed markers and the centre detonate on the landing clock.
// The outer attack history is independent of the projectile's render lifetime.
for(const rate of [.5,1,1.1,2.5]){
    for(let i=0;i<153;i++)tick(110,i*rate,target|(i?0:spawn|entry),{dt:1});
    assert.equal(fired.length,0);
    for(let t=0;t<16;t+=rate){
        tick(111,t,target|(t?0:entry),{dt:1});
        assert.equal(fired.length,t<12?0:4)
    }
    for(let t=0;t<=600;t+=rate)tick(125,t,target|(t?0:spawn|entry));
    assert.equal(fired.length,7);
    const marks=[162,182,286,306,436,456,476];
    for(let i=0;i<7;i++){
        const t=fired[i].sample;
        assert(t>=marks[i]-.001&&t<marks[i]+rate+.001);
    }
}
for(let i=0;i<270;i++){
    tick(46,i,target|(i?0:spawn|entry));
    const n=draw();if(i>=78)assert(n>0,'invisible bolt at '+i)
}
assert.equal(fired.length,1);
for(const flag of [area,react,suspend,seek,retire,dead,ride]){
    tick(46,78,spawn|entry|target);assert.equal(fired.length,1);assert(draw()>0);
    const was=cancels;
    tick(46,79,flag|entry);assert.equal(draw(),0);assert.equal(fired.length,1);
    assert.equal(cancels,was+([area,react,seek,ride].includes(flag)?1:0));
}
tick(110,80,spawn|entry|target);
tick(110,80,target,{dt:0});assert.equal(air.at(-1)[1],0);
tick(61,0,entry|react,{signals:65536});assert.deepEqual(air.at(-1),[0,-64,0]);
const n=air.length;tick(61,1,react);assert.equal(air.length,n);
tick(111,12,target|entry);assert.equal(fired.length,1);
tick(155,100,target|entry|spawn);
tick(155,106,target,{cut:1,dt:6});assert.equal(fired.length,0);
tick(155,108,target|spawn|entry,{cut:1});assert.equal(fired.length,0);
tick(169,0,spawn|dead|entry);
for(let i=1;i<=490;i++)tick(169,i,dead);
assert.equal(calls.length,data.cues.filter(c=>c[0]===68).length);
assert.equal(fired.length,0);
tick(169,490,retire|dead);assert.equal(draw(),0);
assert(peak<=6144&&peak>100&&visible>2000&&stops>30&&probes>30);
console.log('PASS em150 | 46 SDT rows, 61 ice attacks, 3 jumps, 2 PCM pages, 383 cues, '+frames+' frames, '+visible+' visible, peak '+peak+' vertices');
