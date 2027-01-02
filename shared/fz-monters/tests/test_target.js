// Exercise the actual linked guest with GU's four hunter slots. Only feed
// positions, status and motion samples. The guest selects targets and turns.
const assert=require('node:assert/strict');
const {asset,wasm}=require('./wasm_fixture.cjs')(process.env.FZ_BUILD,'hypnoc');
const entry=1,end=2,target=4,spawn=512,area=256,suspend=1024,retire=128;
const noTarget=255;
let api,x,frame,actions,reads;
const bytes=(p,n)=>Buffer.from(api.memory.buffer,p,n);
const U=(p,n)=>new Uint32Array(api.memory.buffer,p,n);
const F=(p,n)=>new Float32Array(api.memory.buffer,p,n);
const rm={
    rm_asset_read(p,n,d,c){const data=asset(bytes(p,n).toString());assert(data.length<=c);return data.copy(bytes(d,c))},
    rm_register_monsters_v2(p,n,exchange){x=exchange;return 0},
    rm_setting_bool(p,n){assert.equal(bytes(p,n).toString(),'hunt_trace');return 1},
    rm_config_get_bool(p,n){assert.equal(bytes(p,n).toString(),'hunt_trace');return 0},
    rm_event_add:()=>1,rm_pcm_v1:()=>0,rm_monster_pose_v1:()=>-1,rm_monster_trace_v1:()=>-1,
    rm_monster_combat_v1:()=>-1,rm_monster_action_state_v1:()=>-1,rm_scene_atlas_v1:()=>0,
    rm_scene_submit_v1:()=>0,rm_log(level,p,n){assert.equal(level,0,bytes(p,n).toString())},
    rm_monster_world_v1(p){
        assert.equal(++reads,1);
        const w=U(p,339),f=F(p,339);
        assert.deepEqual([...w.slice(0,2)],[1356,1]);
        if(frame.missing)return -1;
        w.fill(0,2);w[2]=frame.instance+(frame.stale?1:0);w[6]=frame.primary;
        w[15]=15;w[16]=frame.kind??(frame.primary===noTarget?0:1);
        for(const [i,point] of frame.hunters.entries())if(point){
            w[7]|=1<<i;
            f.set(point,23+3*i);
        }
        return 0;
    },
    rm_monster_action_v1(p){
        const a=U(p,6);
        assert(![10,19].includes(a[2]),'no threat or camera action');
        if(a[2]!==26)return 0;
        assert.deepEqual([...a.slice(0,4)],[80,1,26,0]);
        assert.equal(actions.length,0);
        assert(a[4]===0 || (a[4]===1 && frame.hunters[a[5]]));
        actions.push(a[4]===1?a[5]:'auto');
        return frame.reject?-1:0;
    }
};
api=new WebAssembly.Instance(new WebAssembly.Module(wasm),{rm}).exports;
assert.equal(api.rmod_init(),0);
const u=U(x,125),f=F(x,125);
const roster=[[1400,0,0],null,[0,250,600],null];
function tick(o={}){
    frame={species:150,instance:1,move:46,flags:target,primary:2,hunters:roster,...o};
    const {species,instance,flags,move,primary,hunters}=frame;
    actions=[];reads=0;
    u.fill(0);u.set([104,1,species,instance,flags,8,move,0,12000,12000,0,move]);
    f.set([o.sample??6,o.dt??1,0,0,0,...(hunters[primary]??[0,0,0]),o.dist??600,o.bearing??20,0],12);
    u[24]=o.channels??0;u.set([436,2],26);f[32]=o.trap??0;
    u[107]=o.hp??100;u[108]=o.signals??(primary===noTarget?0:1);
    const next=api.rmod_monster_think_v2(x);
    assert.deepEqual(actions,o.expect===undefined?[]:[o.expect],JSON.stringify(o));
    assert(Number.isFinite(f[118]));
    return {next,turn:u[109]&2?f[118]:0,reads};
}
for(const [species,move,stop] of [[150,46,44],[330,135,68],[586,163,100],[174,36,34],[430,36,34],[686,36,34]]){
    const base={species,move};
    const start=tick({...base,flags:spawn|entry|target,expect:2});
    assert(start.turn>0 && start.turn<=1.401);
    // A teammate runs in front. Retain the lock and follow a change of side.
    const near=[[0,0,30],null,roster[2],null];
    const t=tick({...base,hunters:near,bearing:-35,dt:.5});
    assert(t.turn<0 && t.turn>=-.701);
    assert.equal(tick({...base,sample:stop}).turn,0);
    assert.equal(tick({...base,channels:1}).turn,0);
    assert.equal(tick({...base,dt:0}).turn,0);
    // The current slot disappears. Do not use its old bearing while switching.
    assert.equal(tick({...base,hunters:[near[0]],expect:0}).turn,0);
    assert(tick({...base,hunters:[near[0]],primary:0}).turn>0);
    tick({...base,hunters:[],primary:noTarget,flags:0,expect:'auto'});
    assert.equal(tick({...base,hunters:[],primary:noTarget,flags:0}).reads,0);
    tick({...base,flags:entry|target,expect:2});
    tick({...base,flags:suspend});
    tick({...base,flags:entry|area|target});
    tick({...base,expect:2});
    tick({...base,flags:retire});
}
// A free slot can contain any hunter. A Palico with the same index must
// never be selected, even before GU reports a primary hunter.
const third=[null,[0,0,800],null,[0,0,250]];
assert.equal(tick({flags:spawn|entry,kind:2,primary:1,hunters:third,expect:3}).turn,0);
tick({primary:3,hunters:third,hp:0,expect:1});
tick({primary:1,hunters:third,signals:5,expect:'auto'});
tick({primary:1,hunters:third,signals:5});
for(const flags of [32,2048,8192,16384,64,4096|64,retire])
    assert.equal(tick({flags:flags|target}).turn,0);
for(const extra of [{signals:9},{signals:17},{signals:33},{signals:129},{trap:12},{stale:true},{missing:true}])
    assert.equal(tick({...extra,flags:spawn|target}).turn,0);
tick({flags:spawn|target,hunters:[[NaN,0,0],null,roster[2]],expect:2});
tick({flags:spawn|target,reject:true,expect:2});
assert.equal(tick({dt:8}).reads,0);
tick({dt:4,expect:2});
// Real selection followed by a target crossing during the turn. No old
// target angle, backwards snap or indefinite chain of bird turns.
for(const species of [150,330,586,174,430,686]){
    const bird=[174,430,686].includes(species);
    const instance=bird?1:species===150?2:2566;
    const base={species,instance};
    const turn=tick({...base,move:species===150?7:1,flags:spawn|target,sample:2,bearing:75,expect:2}).next;
    assert.equal(turn,bird?6:8);
    assert(tick({...base,move:turn,sample:26,bearing:55}).turn>0);
    assert(tick({...base,move:turn,sample:27,bearing:-35}).turn<0);
    const release=tick({...base,move:turn,flags:target|end,sample:91,bearing:-110});
    if(bird){
        assert.equal(release.next,5);
        const next=tick({...base,move:5,flags:target|end,sample:70,bearing:130}).next;
        assert(![5,6,114,-1].includes(next));
    }else assert(![7,8,9,-1].includes(release.next));
    tick({...base,flags:retire});
}
console.log('PASS monster lock | 6 species, 4 hunter slots, live turns, windup, loss, recovery and action rejection');
