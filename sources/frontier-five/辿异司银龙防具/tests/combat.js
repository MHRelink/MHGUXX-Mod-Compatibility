// Exercise the actual WASM exports against a small memory-backed GU host.
// No ROM, save data, parser or native library is required by this test.
const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
const mod=new WebAssembly.Module(fs.readFileSync(path.resolve(process.argv[2],'mod.wasm')));
const g=0x1000000, p=0x30000, e=0x20000, row=0x80000, at=0x90000, mul=0xa0000, t=0xb0000, st=0xc0000;
const guest=Buffer.alloc(0x3000000);
const ctx=[];
let memory, style=0, alloc=0x310000, shooter=p, source=p, matched=true;
const u32=(a,n)=>n===undefined?guest.readUInt32LE(a):guest.writeUInt32LE(n>>>0,a);
const s16=(a,n)=>n===undefined?guest.readInt16LE(a):guest.writeInt16LE(n,a);
const f32=(a,n)=>n===undefined?guest.readFloatLE(a):guest.writeFloatLE(n,a);
const text=ptr=>guest.subarray(ptr,guest.indexOf(0,ptr)).toString();
const rm=Object.fromEntries(WebAssembly.Module.imports(mod).map(x=>[x.name,()=>assert.fail(x.name)]));
Object.assign(rm,{
    rm_game_base:()=>g,rm_mod_loaded:()=>1,rm_hook_add_addr:()=>1,rm_hook_add:()=>1,
    rm_event_add:()=>1,rm_catalog_v1:()=>0,rm_register_content:()=>0,rm_log(level,address,n){if(level>=2)console.error(memory.subarray(address,address+n).toString())},
    rm_guest_read_bytes(a,o,n){assert.equal(guest.copy(memory,o,a,a+n),n);return 0},
    rm_guest_write_bytes(a,o,n){assert.equal(memory.copy(guest,a,o,o+n),n);return 0},
    rm_guest_alloc(n){const a=alloc;alloc+=(n+7)&~7;return a},
    rm_call_next(c){let h=ctx[c];h.forwarded++;h.next(h);return 0},
    rm_call_arg:(c,k)=>ctx[c].args[k]??0,rm_call_result:c=>ctx[c].value,
    rm_call_set_arg(c,k,v){ctx[c].args[k]=v;return 0},
    rm_call_set_result(c,v){ctx[c].value=v;return 0},
    rm_style_query_v1(actor){assert.equal(actor,p);return style},
    rm_hit_context(c,out){
        memory.fill(0,out,out+124);
        for(const [i,v] of [[0,source],[12,p+12320],[16,shooter],[23,12],[24,matched?1:2]])
            memory.writeUInt32LE(v,out+i*4);
        return 1;
    }
});
const {exports:z}=new WebAssembly.Instance(mod,{rm});
memory=Buffer.from(z.memory.buffer);
function run(fn,args=[],value=0,next=()=>{}){
    const event={args,value,next,forwarded:0};
    ctx.push(event);
    z['zx_'+fn](ctx.length-1);
    assert.equal(ctx.pop(),event);
    assert.equal(event.forwarded,1,fn);
    return event;
}
u32(g+0x2b8178+8,0xe3510e32);u32(g+0x2b8178+12,0x3a000002);
u32(g+0x2f0670+8,0xe3a07000);u32(g+0x2f0670+12,0xe1a05002);
u32(g+0x11cac78,0xe92d4830);u32(g+0x11cac78+4,0xe1a05003);
u32(g+0x174fb80+148,g+0x11cac78);
assert.equal(z.rmod_init(),0);
u32(g+0x188ad90,0x14000);u32(0x14000+80,2);
u32(g+0x1885b58,0x15000);u32(g+0x188ca48,0x16000);u32(0x16000+48,0);
u32(0x15000+28,p);u32(p+5060,e);s16(p+5078,100);
u32(e+4+0x188,row);u32(t+5160,st);f32(st+904,1);f32(p+28,1);
function suit(n,id=1586){for(let i=1;i<=5;i++)u32(e+28+i*44,i+65536*(i<=n?id:996))}
const hit=(d,v=d)=>run('damage',[t,0,d,0],v).args[2];
function roll(expected,rate,initial=0,actor=p) {
    s16(at+144,initial);guest[at+50]=2;guest[at+84]=2;f32(mul,1.4);
    run('critical',[0,at,0,0,actor,mul],0,()=>assert.equal(s16(at+144),expected));
    assert.equal(s16(at+144),initial);
    assert(Math.abs(f32(mul)-rate)<1e-5);
}
function tick(n){for(let i=0;i<n;i++)z.zx_tick(3)}
for(const id of [996,1586,1587]){
    u32(0x17004,0x18000);u32(0x18004,id);
    assert.equal(run('defense',[0x17000],250).value,id===996?250:300);
}
suit(4);run('skills',[e+4]);assert.equal(u32(row+0x3dc+10),0);
for(let i=0;i<12;i++)assert.equal(hit(40),40);
roll(0,1.4);
suit(5);run('skills',[e+4]);
for(const id of [81,84,85,87,89])assert(guest[row+0x3dc+(id>>3)]&(1<<(id%8)));
for(const [key,one,two,three,sec] of [[16,8,23,38,12],[17,11,27,43,11],[10,12,36,60,12],[11,12,29,45,11]]){
    style=key>=16?key:0;
    u32(e+1236,key>=16?0:key);
    const bow=key===10;
    suit(5,bow?1587:1586);
    source=shooter=p+1;
    for(let i=0;i<60;i++)assert.equal(hit(40),40);
    roll(0,1.4);
    source=bow?p+1:p;shooter=p;
    matched=false;for(let i=0;i<60;i++)assert.equal(hit(40),40);
    matched=true;
    for(let i=0;i<15;i++)hit(40,0);
    for(let i=1;i<=three;i++){
        assert.equal(hit(40),bow?40:48);
        if(i===one-1)roll(0,1.4);
        if(i===one){roll(35,1.5);roll(0,1.4,0,p+1)}
        if(i===two)roll(50,1.55);
    }
    roll(60,1.6);roll(100,1.6,80);roll(-30,1.6,-90);
    tick(sec*60-1);roll(60,1.6);
    tick(1);roll(50,1.55);
    tick(sec*60);roll(35,1.5);
    tick(sec*60);roll(0,1.4);
}
style=16;u32(e+1236,0);suit(5);source=p;
function sharpen(){
    f32(p+0x277c,0);
    run('polish',[p],0,()=>f32(p+0x277c,3600));
    return f32(p+0x277c);
}
assert.equal(sharpen(),1800);
s16(row+0x3a0,89);assert.equal(sharpen(),3600);
assert.equal(hit(32000),32000);
s16(st+1160,32760);assert.equal(hit(80),80);
// GU and other sharpening callbacks pass a signed 32-bit delta. Do not
// treat a positive value whose low half is negative as an extra debit.
for(const delta of [0,1,150,32768,65534,98304]) {
    for(let i=0;i<16;i++)assert.equal(run('edge',[p,delta,0]).args[1],delta);
}
assert.equal(run('edge',[p,-5,1]).args[1],-5);
assert.equal(run('edge',[p+1,-5,0]).args[1],-5);
assert.deepEqual(new Set(Array.from({length:32},()=>run('edge',[p,-5,0]).args[1])),new Set([-5,0]));
// Keep contributions from other hooks. Test peer work both outside the
// callback and inside rm_call_next, with different input and output values.
for(const inside of [false,true]){
    for(let i=0;i<8;i++)hit(40);
    s16(at+144,inside?10:17);guest[at+50]=2;guest[at+84]=2;f32(mul,1.40);
    run('critical',[0,at,0,0,p,mul],0,()=>{
        const inserted=s16(at+144);
        if(inside)s16(at+144,inserted+7);
        assert.equal(s16(at+144),52);
        if(inside){s16(at+144,inserted);f32(mul,1.45);}
    });
    if(!inside){s16(at+144,s16(at+144)-7);f32(mul,f32(mul)+.05);}
    assert.equal(s16(at+144),10);
    assert(Math.abs(f32(mul)-1.55)<1e-5);
}
run('critical',[0,at,0,0,p,mul],0,()=>s16(at+144,23));
assert.equal(s16(at+144),23);
f32(p+0x277c,0);
run('polish',[p],0,()=>f32(p+0x277c,4200));
assert.equal(f32(p+0x277c),4200);
assert.equal(run('edge',[p,-1,0]).args[1],-1);
suit(4);s16(row+0x3a0,0);assert.equal(sharpen(),3600);
const calc=e+4, table=0x81000;
u32(g+0x1896c28,table);u32(g+0x1896c24,table+32);
s16(row+6,138);
const raw=Buffer.from(guest.subarray(row,row+0x408));
for(const count of [4,5]){
    suit(count);
    run('view',[],0,()=>{
        const page=run('page',[calc],row).value;
        assert.notEqual(page,row);
        const tree=s16(page+6+(count===5?0:12));
        assert.equal(tree,139);
        assert.equal(s16(page+6+(count===5?12:24)),140);
        assert.equal(guest[page+15+(count===5?0:12)],5*count);
        assert.equal(run('active',[calc,0]).value,count===5?tree+122:0);
        assert.equal(text(run('message',[table,tree*2]).value),'剑神');
        assert.equal(text(run('message',[table+32,(tree+123)*2]).value),'幕无强化');
        assert.equal(run('message',[table+24,tree*2],71).value,71);
        assert.equal(run('page',[calc],row).value,page);
    });
    assert.equal(run('page',[calc],row).value,row);
    assert.equal(run('message',[table,278],70).value,70);
    assert.deepEqual(guest.subarray(row,row+0x408),raw);
}
const piece=0x82000;
u32(piece+4,1+65536*1586);u32(piece+40,piece+44);s16(piece+44,75);
run('piece',[0,piece],0,({args})=>{
    assert.notEqual(args[1],piece);
    const entries=u32(args[1]+40);
    assert.equal(s16(entries),75);
    assert.equal(s16(entries+4),138);
    assert.equal(s16(entries+6),5);
    assert.equal(s16(entries+10),2);
});
assert.equal(s16(piece+48),0);
console.log('WASM passed: defense, mixed suits, UI isolation, attribution, critical tiers and decay, W16/W17, bow, dual blades, shared affinity, sharpness, polish, overflow.');
