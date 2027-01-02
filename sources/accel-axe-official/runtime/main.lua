-- Author: 艾欧迪奥 / MHRelink项目组
-- Accel Axe official Runtime Mods port for MHGUXX-Relink 1.0-preview.
-- Uses only official Runtime Mods APIs (rm.register_content, rm.hook and
-- guest memory calls). No custom host or extension ABI is used.
--
-- "全生产制造列表无需素材 / Make All Produce List" (a host cheat, not part of
-- this mod) replaces the stock GU instruction at main+0x54fec0 inside the
-- material-total query with MOVW r0,#0x309. Our independent-weapon trade
-- validates its own recipes against real inventory counts, so the host's
-- after-spend comparison sees 777 both before and after the real debit and
-- rolls the transaction back. The cheat-aware adapter in trade_compat.lua
-- keeps content.json's real recipes and real GU deduction, supplying the
-- expected before/after material counts only for the duration of a smithy or
-- upgrade commit. The adapter is always loaded and watches this same code word:
-- the host F1 cheat page can toggle the cheat without restarting the game.
local base = (rm.game_base and rm.game_base()) or 0x200000
local cheat_word = nil
if rm.guest_read_u32 then
  local ok, value = pcall(rm.guest_read_u32, base + 0x54fec0)
  if ok and type(value) == 'number' then cheat_word = value end
end
-- 0xE0800005 = the stock ADD r0,r0,r5 instruction at this site.
local material_free = cheat_word ~= nil and cheat_word ~= 0xE0800005
local content = assert(rm.asset_read('content.json'))
local ok, err = rm.register_content(content)
if not ok then
  rm.log('error', 'accel-axe-official: register_content queue failed: ' .. tostring(err))
  return
end
rm.log('info', 'accel-axe-official: queued ' .. tostring(#content) .. ' bytes')
if cheat_word == nil then
  rm.log('info', 'accel-axe-official: could not read main+0x54fec0; using content.json')
elseif material_free then
  rm.log('info', string.format(
    'accel-axe-official: material-free cheat detected at main+0x54fec0 (%08x); using content.json and scoped trade adapter',
    cheat_word))
else
  rm.log('info', string.format(
    'accel-axe-official: stock material check detected at main+0x54fec0 (%08x); using content.json',
    cheat_word))
end

-- Keep the adapter loaded in both startup states. It installs its four trade
-- hooks only once the named cheat becomes active and then follows that state
-- at runtime, so a later F1 toggle is supported without a restart.
local trade_ok, trade_err = pcall(function()
  local loader = assert(load(rm.asset_read('trade_compat.lua')))
  loader()
end)
if not trade_ok then
  rm.log('error', 'accel-axe-official: trade compatibility unavailable: '
    .. tostring(trade_err))
end

-- Add the Accel Axe book to GU's Hunter's Notes -> weapon operation guide.
-- This is independent of the quest HUD, so it also works from town menus.
local manual_ok, manual_err = pcall(function()
  local loader = assert(load(rm.asset_read('manual.lua')))
  loader()
end)
if not manual_ok then
  rm.log('error', "accel-axe-official: Hunter's Notes guide unavailable: "
    .. tostring(manual_err))
end

-- Restore the weapon's back/hand socket through the official model hook path.
local loader = assert(load(rm.asset_read('weapon_part.lua')))
loader()

-- Official foreground HUD + per-frame controller callbacks for the gauge.
local gauge = assert(load(rm.asset_read('gauge.lua')))
gauge()

-- Mod-owned extended item/equipment save (official rm.save_* API). This
-- never replaces the retail save or the host's relink-content sidecar.
local ext_ok, ext_err = pcall(function()
  local loader = assert(load(rm.asset_read('ext_save.lua')))
  return loader()
end)
if not ext_ok then
  rm.log('error', 'accel-axe-official: extended item/equipment save unavailable: '
    .. tostring(ext_err))
end
