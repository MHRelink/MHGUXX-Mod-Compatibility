-- W02/W03 isolated camp. Only observe our two particle lists, their
-- native draw calls, and root travel. Never force an animation.
local list,handle,tag,units,draws=nil,nil,nil,{},{}
local live,peak,sent,freed=0,0,0,0
assert(rm.hook(base+0x3268d8,rm.AFTER,5,function(c)
    local r,ref=rm.call_arg(c,1),rm.call_result(c)
    if r==0 or ref==0 or ref==-1 then return end
    local name=rm.guest_read_bytes(r+8,40):match('^[^%z]*')
    if name==[[effect\twinsmod_hm\particles]] or name==[[effect\twinsmod_la\particles]] then
        handle,list,tag=ref,u(ref+4),name:sub(17,18)
    end
end))
assert(rm.hook(base+0x326c78,rm.BEFORE,5,function(c)
    if handle==rm.call_arg(c,1) then handle=nil;list=nil end
end))
assert(rm.hook(base+0x3267d0,rm.AFTER,5,function(c)
    if not list or list~=rm.call_arg(c,2) or rm.call_arg(c,3)~=1 then return end
    local unit,id=rm.call_arg(c,1),rm.call_arg(c,4)
    assert(rm.call_result(c)==1 and units[unit]==nil)
    live=live+1;peak=math.max(peak,live);sent=sent+1;units[unit]=id
    log('stock fx %s move=%d frame=%.1f key=%d',tag,h(hero+9482)-32768,fl(hero+1280),id)
end))
assert(rm.hook(base+0x32a104,rm.BEFORE,5,function(c)
    local unit=rm.call_arg(c,0)
    if units[unit] then
        units[unit]=nil;live=live-1;freed=freed+1
        if live==0 then log('stock clear sent=%d freed=%d peak=%d',sent,freed,peak) end
    end
end))
assert(rm.hook(base+0xa956f4,rm.BEFORE,7,function(c)
    local n=rm.call_arg(c,0)
    if n==0 or live==0 then return end
    local model=u(n+52)
    if model==0 or u(n+176)==0 then return end
    local name=rm.guest_read_bytes(model+80,40):match('^effect\\twinsmod_(%a%a\\m%d+)%z')
    if name and not draws[name] then log('stock draw %s',name);draws[name]=true end
end))
local step,act,when=nil,0,0
assert(rm.event('host.frame',6,function()
    if hero==0 then return end
    local id=h(hero+9478)==16 and h(hero+9482)-32768 or 0
    local f=fl(hero+1280)
    if id~=act then
        if act>0 then log('stock end %d frame=%.1f',act,when) end
        act=id;step=nil
    end
    when=f
    if id==165 or id==166 then
        local x,z=fl(hero+64),fl(hero+72)
        if not step then
            local look=h(hero+5280)*math.pi/32768
            step={x=x,z=z,look=look,angle=h(hero+5132)}
        elseif f>38 and not step.done then
            step.done=true
            log('stock step %d X=%.1f input=%x',id,(x-step.x)*math.cos(step.look)-(z-step.z)*math.sin(step.look),step.angle)
        end
    end
end))
