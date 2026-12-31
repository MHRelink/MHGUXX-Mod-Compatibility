-- Instrument the real model submission on both sides of the WASM hook.
-- No writes to guest memory. Report discrepancies rather than interrupt a draw.
do
    local birth,same,advance,wide,issue,depth,fog,skip,other,bad=0,0,0,0,0,0,0,0,0,0
    local stack,examples={},{}
    local meshes={m343=1,m84=2,m59=3,m66=4}
    local current,peak,burst,total={0,0,0,0},{0,0,0,0},0,0
    local function problem(msg)
        if bad<5 then log('particle mismatch %s',msg) end
        bad=bad+1
    end
    local function source(g)
        if g<0x10000 then return end
        local p=u(g+52)
        if p<0x10000 then return end
        local s=rm.guest_read_bytes(p+80,64)
        local name=s and s:match('^effect\\twinsmod_(%a%a\\m%d+)%z')
        if not name then return end
        local variant=s:sub(37,39)=='FZR' and s:byte(40) or 0
        return p,name,variant,s:sub(57,59)=='FZF' and s:byte(60) or nil
    end
    assert(rm.hook(base+0xa9958c,rm.AFTER,8,function(c)
        if hero==0 or rm.call_result(c)~=1 then return end
        local p,name,v=source(rm.call_arg(c,0))
        if not p then return end
        birth=birth+1
        if v&1~=0 then
            local node=rm.call_arg(c,1)
            same=same+1
            if u(node+272)~=u(node+276) or u(node+272)~=u(node+280) then problem(name..' scale') end
        end
    end))
    assert(rm.hook(base+0xa9a280,rm.AFTER,8,function(c)
        if hero==0 or rm.call_result(c)~=1 then return end
        local p,name,v=source(rm.call_arg(c,0))
        if not p then return end
        advance=advance+1
        if v&2~=0 then wide=wide+1 end
    end))
    local function snapshot(c)
        if hero==0 then return end
        local ofs,ctx,mat,col,unit=rm.call_arg(c,0),rm.call_arg(c,1),rm.call_arg(c,3),rm.call_arg(c,4),rm.call_arg(c,6)
        if mat<0x10100 or col+20~=mat or u(mat-120)~=ofs or u(mat-116)~=ctx or unit<0x10018 then return end
        local p,name,v,mask=source(u(mat-108))
        local r={mat=mat,ctx=ctx,unit=unit,vol=rm.call_arg(c,7),bits=u(unit+4),sort=u(ctx+356),
                 xform=rm.guest_read_bytes(mat,64),name=name or 'foreign',mask=mask,called=0}
        if mask then
            r.normal=u(ctx+360)&0x2080000==0
            local view=u(ctx+0xd7c)&0xfffffff0
            local targets=u(ctx+480)
            local threshold=fl(p+140)
            r.soft=threshold>0
            r.depth=r.soft and view~=0 and targets~=0 and u(targets+640)~=0
            r.expected=r.depth and math.max(1,math.floor(threshold*4993+0.5)) or r.vol
            r.hidden=mask&16~=0 and fl(unit+200)==0 and fl(unit+204)==0 and fl(unit+208)==0
            r.reorder=r.normal and (r.soft or mask&64~=0) and r.expected==0 and b(col+3)==255
                      and r.sort&31~=15 and r.sort&31~=17
        end
        return r
    end
    local function inspect(c,r)
        if not r or r.mat~=rm.call_arg(c,3) then return end
        r.called=r.called+1
        local bits,vol=u(r.unit+4),rm.call_arg(c,7)
        if not r.mask then
            other=other+1
            if r.vol~=vol or r.bits~=bits or r.xform~=rm.guest_read_bytes(r.mat,64) then problem(r.name..' modified') end
            return
        end
        issue=issue+1
        if aiming_test then
            local index=meshes[r.name:match('^ms\\(m%d+)$')]
            if index then current[index]=current[index]+1 end
        end
        if not r.normal then return end
        if r.depth then depth=depth+1 end
        if r.mask&32~=0 then fog=fog+1 end
        if r.expected~=vol then problem(r.name..' volume '..vol..' expected '..r.expected) end
        if r.mask&32~=0 and bits&0x1000==0 then problem(r.name..' fog') end
        if (r.soft or r.mask&64~=0) and bits&0x18~=0 then problem(r.name..' Z-write') end
        if r.reorder and u(r.ctx+356)&31~=17 then problem(r.name..' sort') end
        if not examples[r.name] then
            log('particle submit %s volume=%d flags=%x',r.name,vol,bits)
            examples[r.name]=true
        end
    end
    assert(rm.hook(base+0xc90380,rm.AROUND,8,function(c)
        local r=snapshot(c)
        stack[#stack+1]=r or false
        rm.call_next(c)
        stack[#stack]=nil
        if not r then return end
        if r.hidden then skip=skip+1 end
        if r.called~=(r.hidden and 0 or 1) then problem(r.name..' forward x'..r.called) end
        if r.vol~=rm.call_arg(c,7) or r.bits~=u(r.unit+4) or r.xform~=rm.guest_read_bytes(r.mat,64)
           or r.reorder and u(r.ctx+356)~=r.sort then problem(r.name..' restore') end
    end))
    assert(rm.hook(base+0xc90380,rm.AROUND,-8,function(c)
        inspect(c,stack[#stack])
        rm.call_next(c)
    end))
    local frame,last=0,0
    assert(rm.event('host.frame',8,function()
        if hero==0 then return end
        frame=frame+1
        if aiming_test then
            local n=0
            for i=1,4 do
                n=n+current[i]
                peak[i]=math.max(peak[i],current[i])
                current[i]=0
            end
            burst=math.max(burst,n)
            total=total+n
            if frame%120==0 then
                log('magnet submit frame=%d sum=%d max=%d m343=%d m84=%d m59=%d m66=%d',frame,total,burst,table.unpack(peak))
            end
        end
        local n=birth+advance+issue+other+bad
        if frame%60==0 and n~=last then
            last=n
            log('particle check birth=%d same=%d advance=%d wide=%d draw=%d depth=%d fog=%d skip=%d other=%d bad=%d',
                birth,same,advance,wide,issue,depth,fog,skip,other,bad)
        end
    end))
end
