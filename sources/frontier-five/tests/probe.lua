-- Disposable quest fixture only; the release has no probe, positioning or HP edits.
local base=rm.game_base()
local function log(s,...) rm.log('info',s:format(...)) end
local function rd(p,fmt,n) return (string.unpack('<'..fmt,assert(rm.guest_read_bytes(p,n)))) end
local function u(p) return rd(p,'I4',4) end
local function h(p) return rd(p,'I2',2) end
local function fl(p) return rd(p,'f',4) end
local function b(p) return rd(p,'B',1) end
local function glob(a) return u(base+a) end
local hero,prev=0,0
assert(rm.hook('game.hit.settle',rm.AFTER,5,function(c)
    local hit=rm.hit_context(c)
    if hero~=0 and hit and hit.hp_confirmed then
        log('loss hero=%x owner=%x shooter=%d hp=%d->%d total=%d local=%s target=%x part=%d motion=%s',hero,hit.attacker,hit.attack_shooter,hit.hp_before,hit.hp_after,hit.hp_loss,tostring(hit.is_local),hit.target,hit.part,tostring(hit.motion_value))
    end
    if hero~=0 and hit and hit.hp_confirmed and hit.attack_shooter==hero and hit.attacker~=hero then
        log('projectile: move=%x hp=%d status=%s id=%d power=%d target=%x before=%d after=%d',h(hero+9482),hit.hp_loss,hit.attribution,hit.settle_id,hit.motion_value,hit.target,hit.hp_before,hit.hp_after)
    end
    if hero~=0 and hit and hit.hp_confirmed and hit.attacker==hero then
        log('settled: move=%x local=%s hp=%d status=%s id=%s power=%s',h(hero+9482),tostring(hit.is_local),hit.hp_loss,tostring(hit.attribution),tostring(hit.settle_id),tostring(hit.motion_value))
    end
end))
assert(rm.event('host.frame',5,function()
    local q=glob(0x188ad90); if q==0 or b(q+80)~=2 then return end
    local party,ctl=glob(0x1885b58),glob(0x188ca48);if party==0 or ctl==0 or u(ctl+48)>3 then return end
    local p=u(party+28+4*u(ctl+48)); if p==0 then return end
    hero=p
    local cmd,action,clip=h(p+9478),h(p+9482),h(p+1204)
    local cur=cmd*65536+action
    if cur~=prev then
        local bank=clip>>8
        local lmt=bank<24 and u(p+3844+4*bank) or 0
        local n=lmt~=0 and rm.guest_read_bytes(lmt+8,64) or ''
        n=(n or ''):match('^[^%z]*'):gsub('[^%w_/%-\\]','.')
        if cmd==16 and action>=32768 then log('motion %x %s/%d frame %.1f',action,n,clip&127,fl(p+1280)) end
        log('sample cmd=%d action=%d clip=%d take=%d frame=%.2f name=%s',cmd,action,clip,clip&255,fl(p+1280),n);prev=cur
    end
end))
