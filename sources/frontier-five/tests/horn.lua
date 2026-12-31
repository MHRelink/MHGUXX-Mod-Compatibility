-- Appended to probe.lua only for the disposable W12 sound and ring test.
for _,addr in ipairs({0x4eeaa4,0x4ef96c,0x40978}) do
 assert(rm.hook(base+addr,rm.BEFORE,10,function(c)
  local cue=rm.call_arg(c,addr==0x4eeaa4 and 3 or 2)
  if hero~=0 and h(hero+9482)>=0x8000 then log('SFX/FX %x action=%x cue=%d',addr,h(hero+9482),cue) end
 end))
end

-- The retained horn adds these selectors to the stock W12 list.
assert(rm.hook(base+0x40978,rm.AFTER,5,function(c)
 local id=rm.call_arg(c,2)
 if hero==0 or id<156 or id>192 or h(hero+9478)~=16 or h(hero+9482)<0x80c8 then return end
 log('horn native key=%d result=%x',id,rm.call_result(c))
end))

-- Guard against accepted but undrawable particles and double relocation
-- of the three encore tracks. No position or animation writes.
if recital_test then
 local seen_draw,seen_clip={},{}
 assert(rm.hook(base+0xa956f4,rm.BEFORE,7,function(c)
    local n=rm.call_arg(c,0)
    if hero==0 or n==0 or h(hero+9478)~=16 then return end
    local model=u(n+52)
    if model==0 or u(n+176)==0 then return end
    local name=rm.guest_read_bytes(model+80,34):match('^effect\\twinsmod_hh\\(m%d+)%z')
    if name and not seen_draw[name] then
        log('horn draw %s live',name)
        seen_draw[name]=true
    end
 end))
 assert(rm.event('host.frame',7,function()
    if hero==0 or h(hero+9478)~=16 then return end
    local slot=h(hero+1204)-1280
    if slot<75 or slot>77 or seen_clip[slot] then return end
    local frame=fl(hero+1280)
    if frame<53 or frame>61 then return end
    local w=u(hero+9120)
    local function height(j)
        return fl(u(hero+1172)+160*b(u(hero+1176)+j)+68)-fl(hero+68)
    end
    if u(w+52)==8 and (height(8)+height(12))*.5>135 then
        log('horn encore clip=%d active hands %.1f/%.1f',slot,height(8),height(12))
        seen_clip[slot]=true
    end
 end))
 assert(rm.hook(base+0x40978,rm.BEFORE,7,function(c)
    local k=rm.call_arg(c,2)
    if hero==0 or h(hero+9478)~=16 or k<156 or k>192 then return end
    local p=rm.call_arg(c,3)
    local w=u(hero+9120)
    local pt=u(w+1172)+160*b(u(w+1176)+2)+64
    assert(u(p+20)==10 and u(p+28)==1 and u(p+208)==0)
    assert(rm.guest_read_bytes(p+192,12)==rm.guest_read_bytes(pt,12))
 end))
end
