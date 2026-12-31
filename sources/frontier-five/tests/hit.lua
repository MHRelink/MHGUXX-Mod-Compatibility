-- In the disposable isolated test only. Aiming/spacing fixtures move the test
-- hunter, never the monster, hit state, damage, quest progress, or HP.
local frames,shots,marks,freed,peak,tracking=0,0,0,0,0,0
local handle,list,units=nil,nil,{}
local total,burst,current=0,0,0
local models={m343=1,m84=2,m59=3,m66=4}
local per={0,0,0,0}
local have,changes=0,0
local shot_start
assert(rm.hook(base+0x3268d8,rm.AFTER,5,function(c)
    local p,hnd=rm.call_arg(c,1),rm.call_result(c)
    if p==0 or hnd==0 or hnd==-1 then return end
    local n=rm.guest_read_bytes(p+8,48)
    if n and n:match('^[^%z]*')==[[effect\frontier_ms\particles]] then handle=hnd;list=u(hnd+4) end
end))
assert(rm.hook(base+0x326c78,rm.BEFORE,5,function(c)
    if handle==rm.call_arg(c,1) then handle=nil;list=nil end
end))
assert(rm.hook(base+0x3267d0,rm.AFTER,5,function(c)
    if not list or rm.call_arg(c,2)~=list or rm.call_arg(c,3)~=1 or rm.call_result(c)==0 then return end
    local unit,id=rm.call_arg(c,1),rm.call_arg(c,4)
    if id<0 or id>=13 then return end
    if units[unit] then log('duplicate selector %d',id);return end
    units[unit]=id;have=have+1;peak=math.max(peak,have)
    if id<8 then shots=shots+1 else marks=marks+1 end
    if id==7 or id==12 then
        local manager=glob(0x1851fe0)
        local target=(manager~=0 and u(manager+28)) or 0
        log('MS selector=%d time=%d flight=%d mark=%d active=%d zone=%d target=%d hp=%d',
            id,frames,shots,marks,have,hero==0 and 255 or b(hero+4180),
            target==0 and 255 or b(target+4180),hero==0 and 0 or h(hero+5078))
    end
end))
assert(rm.hook(base+0x32a104,rm.BEFORE,5,function(c)
    local v=rm.call_arg(c,0)
    if units[v] then freed=freed+1;have=have-1;units[v]=nil end
end))
assert(rm.hook(base+0x32a45c,rm.BEFORE,5,function(c)
    if units[rm.call_arg(c,0)] then tracking=tracking+1 end
end))
assert(rm.hook(base+0xa956f4,rm.BEFORE,7,function(c)
    local n=rm.call_arg(c,0)
    if hero==0 or n==0 then return end
    local m=u(n+52)
    if m==0 or u(n+176)==0 then return end
    local s=rm.guest_read_bytes(m+80,40)
    local key=s and s:match('^effect\\frontier_ms\\(m%d+)%z')
    if key then
        local i=models[key]
        if i then per[i]=per[i]+1;current=current+1 end
    end
end))
assert(rm.event('host.frame',6,function()
    if hero==0 then return end
    frames=frames+1
    local p=hero
    total=total+current; burst=math.max(burst,current);current=0
    if frames%120==0 then
        log('MS test f=%d flight=%d mark=%d released=%d active=%d peak=%d moved=%d draws=%d peakDraws=%d per=%d,%d,%d,%d',
            frames,shots,marks,freed,have,peak,tracking,total,burst,table.unpack(per))
    end
    local m=glob(0x1851fe0);if m==0 then return end
    local t=u(m+28)
    if frames%120==0 then log('zone=%d target=%d hp=%d keys=%d flags=%d',b(p+4180),t==0 and 255 or b(t+4180),h(p+5078),h(p+5108),b(p+10057)) end
    if t==0 or b(t+4180)~=b(p+4180) then return end
    local cmd=h(p+9478)
    if cmd==16 and h(p+9482)==32850 then
        shot_start=shot_start or frames
    else
        shot_start=nil
    end
    if (not ranged and cmd==4) or cmd==64 or cmd>=256 or b(p+10057)&0x40~=0 then return end
    -- Original 16 consumes the aiming edge before host.frame. Place the
    -- hunter in the sightline during the ready and release animations.
    local aiming=use_aim and (keep_distance or (h(p+5108)&512)~=0 or
        (cmd==1 and marks==0) or (cmd==16 and h(p+9482)==32850))
    local x,y,z=fl(t+64),fl(t+68),fl(t+72)
    if aiming then
        local mgr=glob(0x2126504);if mgr==0 or u(mgr+84)==0 then return end
        local c=u(mgr+84);local dx,dz=fl(c+96)-fl(c+64),fl(c+104)-fl(c+72)
        local len=math.sqrt(dx*dx+dz*dz)
        if len<1 or (b(p+10057)&1)==0 then return end
        local dist=aim_distance
        if step_back and not (shot_start and frames-shot_start<=18) then
            -- In the optional long stress test only, move out of reach
            -- between shots. Stay on the ground inside the same area.
            local radius=math.sqrt(x*x+z*z)
            if radius>1 then x,z=-1800*x/radius,-1800*z/radius else x,z=0,1800 end
        else
            x,z=x-dist*dx/len,z-dist*dz/len
        end
    else
        if (not ranged and cmd~=16) or (use_aim and (h(p+9482)==32850 or marks==0)) then return end
        if flank then
            -- Track the target from its rear quarter. Only the disposable
            -- hunter is moved and turned, without writing any gauges.
            local direction=(h(t+4076)+6144)%65536
            assert(rm.guest_write_bytes(p+4076,string.pack('<I2',direction)))
        end
        local yaw=h(p+4076)*math.pi/32768
        local dist=ranged and aim_distance or (h(p+1204)>>8>7 and 100 or 110)
        x,z=x-dist*math.sin(yaw),z-dist*math.cos(yaw)
    end
    if scene then
        y=fl(p+68)
        local radius=math.sqrt(x*x+z*z)
        if radius>2100 then x,z=x*2100/radius,z*2100/radius end
    end
    if aiming and (changes%45==0 or (shot_start and frames-shot_start==14)) then log('position hero=(%.0f,%.0f,%.0f) monster=(%.0f,%.0f,%.0f)',x,y,z,fl(t+64),fl(t+68),fl(t+72)) end
    if changes==0 then log('near target area=%d type=%d',b(p+4180),cmd) end
    changes=changes+1
    assert(rm.guest_write_bytes(p+64,string.pack('<fff',x,y,z)))
end))
