-- Read-only observer for contrasting a source run and a Relink run.
do
    local sources,owners,active,seen={},{},{},{}
    local function known(s)
        return s=='effect\\pel\\pl\\w03_800' or s:find('^effect\\frontier_')
    end
    local function resource(p,off)
        if p<65536 then return '' end
        local bytes=rm.guest_read_bytes(p+off,64)
        return bytes and bytes:match('^[^%z]*') or ''
    end
    assert(rm.hook(base+0x3268d8,rm.AFTER,6,function(c)
        local p,ref=rm.call_arg(c,1),rm.call_result(c)
        if p==0 or ref==0 or ref==-1 then return end
        local nm=resource(p,8)
        if not known(nm) then return end
        local idx=u(ref+4)
        sources[idx]=nm
        owners[ref]=idx
        if not seen[nm] then log('PEL ready %s',nm);seen[nm]=true end
    end))
    assert(rm.hook(base+0x326c78,rm.BEFORE,6,function(c)
        local r=rm.call_arg(c,1)
        if owners[r] then sources[owners[r]]=nil;owners[r]=nil end
    end))
    local function record(kind,key)
        if hero==0 then return end
        log('trace %s %s action=%d clip=%d frame=%.3f',kind,key,h(hero+9482),h(hero+1204),fl(hero+1280))
    end
    assert(rm.hook(base+0x3267d0,rm.AFTER,6,function(c)
        local name=sources[rm.call_arg(c,2)]
        if not name or hero==0 or rm.call_arg(c,3)~=1 then return end
        local unit,id=rm.call_arg(c,1),rm.call_arg(c,4)
        if rm.call_result(c)~=1 or active[unit] then log('PEL invalid %s %d',name,id);return end
        active[unit]=id
        record('PEL',name..'/'..id)
    end))
    assert(rm.hook(base+0x32a104,rm.BEFORE,6,function(c)
        local unit=rm.call_arg(c,0)
        if active[unit] then log('PEL freed %d',active[unit]);active[unit]=nil end
    end))
    assert(rm.hook(base+0xa956f4,rm.BEFORE,6,function(c)
        local node=rm.call_arg(c,0)
        if hero==0 or node<65536 or u(node+176)==0 then return end
        local m=u(node+52)
        if m<65536 or seen[m] then return end
        local name=resource(m,80)
        if known(name) then
            seen[m]=true
            log('PEL drawn %s',name)
        end
    end))
    for _,address in ipairs({0x4eeaa4,0x4ef96c}) do
        assert(rm.hook(base+address,rm.BEFORE,6,function(c)
            if hero==0 or h(hero+9478)~=16 then return end
            if address==0x4eeaa4 and rm.call_arg(c,4)==hero then
                local bank=resource(rm.call_arg(c,2),8)
                record('SFX',bank..'/'..rm.call_arg(c,3))
            elseif address==0x4ef96c and rm.call_arg(c,3)==hero then
                record('SFX','stock/'..rm.call_arg(c,2))
            end
        end))
    end
end
