-- Native MHXR Accel Axe VFX playback for the official Runtime Mods host.
--
-- This is an independent Lua implementation for the official Runtime Mods
-- host.  It uses only the official Runtime Mods interfaces (rm.hook,
-- rm.call_arg, rm.guest_*).  The PEL resource
-- `effect\xr_ax\particles` is loaded at runtime from this mod's own mounted
-- accel_axe_resources archive.  The bundled Accel Axe PEL has 45 route rows
-- (0..35 and 46..54), so the normal, wake and blue variants can be addressed
-- directly without a routes.bin.  Selector 7 (charged Jet Dash start) and
-- the blue 48..54 rows are the local-XR extensions beyond MIT's 37 routes.
local base = (rm.game_base and rm.game_base()) or 0x200000
local PEL_KIND = 0x1889fdc
local PEL_PATH = 'effect\\xr_ax\\particles'

local FX = {}
local bank = { requested = false, ready = false, failed = false, res = 0, path_ptr = 0 }
local slots = { [1] = 0, [2] = 0, [3] = 0, [4] = 0 }
local release_hook_ok = false
local last_move = nil
local flame_on = false
local flame_selector = nil
local charge_flame_on = false
local charge_flame_selector = nil
local wake_active = 0
local wake_missing = 0
local logged = {}

local function read_u32(addr)
  local value = rm.guest_read_u32(addr)
  if type(value) ~= 'number' then return 0 end
  return value
end

local function write_u32(addr, value)
  if rm.guest_write_u32 then
    return rm.guest_write_u32(addr, value)
  end
  return rm.guest_write_bytes(addr, string.pack('<I4', value))
end

local function log_once(key, message)
  if not logged[key] then
    logged[key] = true
    rm.log('info', message)
  end
end

-- Preserve GU's stage render bindings around draws of this mod's XR model
-- particles.  The native mhxr-sdk registrar does this for its Rust plugins;
-- a standalone Lua mod has to install the equivalent GU 1.4 draw hook.
-- Without it, a lit map (notably the Ancient Tree camp) reuses the particle
-- draw's fog/state and renders the whole scene pale blue.
local STATE_STACK_DEPTH_OFFSET = 0x308e4
local STATE_STACK_CAPACITY = 5
local FULL_STATE = 1
local render_state_guard_ok = false

local function read_u8(addr)
  local bytes = rm.guest_read_bytes(addr, 1)
  if type(bytes) ~= 'string' or #bytes ~= 1 then return 0 end
  return string.byte(bytes, 1)
end

local function is_accel_model_draw(generator)
  if read_u32(generator + 176) == 0 then return false end
  if read_u8(generator + 70) ~= 5 then return false end
  local params = read_u32(generator + 52)
  if params == 0 then return false end
  return rm.guest_read_bytes(params + 80, 13) == 'effect\\xr_ax\\'
end

local function on_model_draw(call)
  local generator = rm.call_arg(call, 0)
  local context = rm.call_arg(call, 1)
  if type(generator) ~= 'number' or generator == 0
      or type(context) ~= 'number' or context == 0
      or not is_accel_model_draw(generator) then
    return rm.call_next(call)
  end
  local depth = read_u32(context + STATE_STACK_DEPTH_OFFSET)
  if depth >= STATE_STACK_CAPACITY then
    log_once('drawstackfull',
      'accel-axe-fx: GU draw state stack full; preserving the current state')
    return rm.call_next(call)
  end
  rm.guest_call(base + 0x87a7ac, context, FULL_STATE)
  rm.call_next(call)
  rm.guest_call(base + 0x87b778, context, FULL_STATE)
end

local model_draw_handle, model_draw_err = rm.hook(
  base + 0xa956d8, rm.AROUND, 0, on_model_draw)
if model_draw_handle then
  render_state_guard_ok = true
  rm.log('info', string.format(
    'accel-axe-fx: particle draw state guard installed at %08x',
    base + 0xa956d8))
else
  rm.log('info', 'accel-axe-fx: particle draw state guard unavailable; XR FX disabled: '
    .. tostring(model_draw_err))
end

local function request_bank()
  if bank.requested or bank.failed then return end
  bank.requested = true
  if not rm.guest_alloc or not rm.guest_call then
    bank.failed = true
    return
  end
  local ptr = rm.guest_alloc(#PEL_PATH + 1)
  if not ptr or ptr == 0 then bank.failed = true; return end
  bank.path_ptr = ptr
  rm.guest_write_bytes(ptr, PEL_PATH .. '\0')
  local manager = read_u32(base + 0x2126a64)
  if manager == 0 then bank.failed = true; return end
  local fn = read_u32(read_u32(manager) + 48)
  if fn == 0 then bank.failed = true; return end
  local res = rm.guest_call(fn, manager, base + PEL_KIND, ptr, 2)
  if type(res) ~= 'number' or res == 0 then bank.failed = true; return end
  bank.res = res
  rm.log('info', 'accel-axe-fx: particle bank queued ' .. PEL_PATH)
end

local function poll_bank()
  if not bank.requested or bank.ready or bank.failed then return end
  if bank.res == 0 then return end
  local flags = read_u32(bank.res + 80)
  if flags & 0x50 == 0x50 then
    bank.failed = true
    log_once('bankfailed', 'accel-axe-fx: particle bank load failed')
    return
  end
  if flags & 0x51 ~= 1 then return end
  bank.ready = true
  rm.log('info', 'accel-axe-fx: particle bank ready ' .. PEL_PATH)
end

function FX.prepare()
  request_bank()
  poll_bank()
end

function FX.poll()
  poll_bank()
end

local function on_release(call)
  local unit = rm.call_arg(call, 0)
  if type(unit) ~= 'number' or unit == 0 then return end
  for i = 1, 4 do
    if slots[i] == unit then slots[i] = 0 end
  end
end

local release_handle, release_err = rm.hook(base + 0x32a104, rm.BEFORE, 0, on_release)
if release_handle then
  release_hook_ok = true
  rm.log('info', string.format(
    'accel-axe-fx: particle release hook installed at %08x',
    base + 0x32a104))
else
  rm.log('info', 'accel-axe-fx: particle release hook unavailable; sustained FX disabled: '
    .. tostring(release_err))
end

local function stop_slot(slot)
  local unit = slots[slot]
  if unit and unit ~= 0 then
    slots[slot] = 0
    rm.guest_call(base + 0x32a400, unit, 1)
  end
end

local function stop_slots(first, last)
  for slot = first, last do stop_slot(slot) end
end

local function particle_parent(obj)
  if obj == 0 then return 0 end
  if read_u32(obj + 1172) == 0 or read_u32(obj + 1176) == 0 then return 0 end
  local vtable = read_u32(obj)
  if vtable == 0 then return 0 end
  local fn = read_u32(vtable + 304)
  if fn == 0 then return 0 end
  local parent = rm.guest_call(fn, obj)
  if type(parent) ~= 'number' then return 0 end
  return parent
end

local function anchor_parent(actor, weapon_anchor)
  if weapon_anchor then
    return particle_parent(read_u32(actor + 9120))
  end
  return particle_parent(actor)
end

local function emit_unit(actor, selector, weapon_anchor)
  if not render_state_guard_ok then
    log_once('nostateguard',
      'accel-axe-fx: XR FX skipped (render state guard unavailable)')
    return 0
  end
  if not bank.ready then return 0 end
  if read_u32(base + 0x2126f48) == 0 then return 0 end
  local manager = read_u32(base + 0x188a0d4)
  if manager == 0 then return 0 end
  local parent = anchor_parent(actor, weapon_anchor)
  if parent == 0 then return 0 end
  local handle = rm.guest_call(base + 0x3268d8, manager, bank.res, 0)
  if type(handle) ~= 'number' or handle == 0 then return 0 end
  local id = read_u32(handle + 4)
  if id == 0xffffffff then return 0 end
  local unit = rm.guest_call(base + 0x3288c4, 416, 16)
  if type(unit) ~= 'number' or unit == 0 then
    rm.guest_call(base + 0x326c78, manager, handle, 0)
    return 0
  end
  rm.guest_call(base + 0x328900, unit)
  local proof = unit + 128
  -- Anchor::JointPose { parent, joint = 0 on the weapon root or -1 on the
  -- hunter particle parent, offset = None }.
  write_u32(proof + 4, 0xA8)
  write_u32(proof + 12, 2)
  rm.guest_write_bytes(proof + 66, string.pack('<i2', weapon_anchor and 0 or -1))
  rm.guest_write_bytes(proof + 70, '\0')
  rm.guest_write_bytes(proof + 72, '\0')
  write_u32(proof + 192, parent)
  local spawned = rm.guest_call(base + 0x3267d0, manager, unit, id, 1, selector, 0)
  if type(spawned) ~= 'number' or spawned == 0 then
    local vtable = read_u32(unit)
    local destroy = vtable ~= 0 and read_u32(vtable + 4) or 0
    if destroy ~= 0 then rm.guest_call(destroy, unit) end
    unit = 0
  end
  rm.guest_call(base + 0x326c78, manager, handle, 0)
  return unit or 0
end

local function emit_tracked(slot, actor, selector, weapon_anchor)
  if slot > 1 and not release_hook_ok then
    log_once('nohook', 'accel-axe-fx: sustained FX skipped (no release hook)')
    return false
  end
  if release_hook_ok then stop_slot(slot) end
  local unit = emit_unit(actor, selector, weapon_anchor)
  if unit ~= 0 then
    if release_hook_ok then slots[slot] = unit end
    log_once('emit:' .. tostring(selector),
      string.format('accel-axe-fx: emitted selector=%d slot=%d', selector, slot))
  end
  return unit ~= 0
end

-- DashSpeed::at(age).wake_mask() from the MIT upstream port.  Inner to outer:
-- bit 0 JetCoast (47), bit 1 JetWake (46), bit 2 JetDashLoop (6).
local wake_layers = {
  { bit = 1, slot = 2, selector = 47 },
  { bit = 2, slot = 3, selector = 46 },
  { bit = 4, slot = 4, selector = 6 },
}

local function dash_wake_mask(age)
  age = age or 0.0
  if age <= 48.0 then return 7 end
  if age <= 84.0 then return 3 end
  return 1
end

local function set_wake(actor, wanted)
  for _, layer in ipairs(wake_layers) do
    local bit = layer.bit
    if wanted & bit ~= 0 then
      if wake_active & bit == 0 and wake_missing & bit == 0 then
        if emit_tracked(layer.slot, actor, layer.selector, false) then
          wake_active = wake_active | bit
        else
          wake_missing = wake_missing | bit
        end
      end
    elseif wake_active & bit ~= 0 then
      stop_slot(layer.slot)
      wake_active = wake_active & ~bit
    end
  end
end

local function stop_sustained()
  stop_slots(2, 4)
  charge_flame_on = false
  charge_flame_selector = nil
  wake_active = 0
  wake_missing = 0
end

-- Called once for every accepted custom move, in the same frame the content
-- controller enters it.  The base selectors follow the MIT upstream route
-- table: 0/1 burner, 2/3 charge ring, 8..12 slash and burst attacks,
-- 21/22 full burst, 24 full accel, 26 spinning burst, 28/29/30 flashes.
-- Selector 7 is the local charged-dash start; 48..54 are the local blue rows.
local function is_charge(move)
  return move == 60 or move == 64 or move == 65 or move == 66
    or move == 61 or move == 113 or move == 112 or move == 114
    or move == 108 or move == 125 or move == 126
end

local function is_dash_loop(move)
  return move == 71 or move == 81
end

-- Blue release variants (routes 48..54) are used when the pending Dash
-- Charge stage is at least 1.  Fall back to the normal route if a reduced
-- PEL has no blue row, so the action still has a visible effect.
local function emit_blue_or_normal(slot, actor, blue, blue_selector,
    normal_selector, weapon_anchor)
  if blue and emit_tracked(slot, actor, blue_selector, weapon_anchor) then
    return true
  end
  return emit_tracked(slot, actor, normal_selector, weapon_anchor)
end

function FX.on_action(actor, move, full_accel, blue_fx, dash_opened, dash_stage,
    release_level, carry_tier)
  if not bank.ready then
    last_move = move
    return
  end
  -- A Dash Charge flame lives in slot 1 across 1026 loop restarts.  It is
  -- only legal while the loop still has an opened Dash Charge; any other
  -- action releases it before that action's own particles are emitted.
  local keep_flame = release_hook_ok and (
    (carry_tier or 0) > 0
    or ((is_dash_loop(move) or move == 76 or move == 77 or move == 78)
        and dash_opened == true))
  if flame_on and not keep_flame then
    stop_slot(1)
    flame_on = false
    flame_selector = nil
  end
  local keep_charge = last_move ~= nil and is_charge(last_move) and is_charge(move)
  -- 1026 loops restart every 18 frames.  Keep the wake layers alive across
  -- those restarts instead of stopping and re-emitting them each time.
  local keep_dash = last_move ~= nil and is_dash_loop(last_move)
    and is_dash_loop(move)
  local carry_charge = (move == 62 or move == 68) and (carry_tier or 0) > 0
  if not keep_charge and not keep_dash and not carry_charge then
    stop_sustained()
  elseif carry_charge then
    -- Keep the dorsal charge flame (slot 3) while the release action emits
    -- its own flash/main loop in slots 4 and 2.
    stop_slot(2)
    stop_slot(4)
  end
  if move == 80 then
    -- Authored 1442 draw jet-dash opening; 1025 starts at frame 8.
    emit_tracked(1, actor, 25, false)
  elseif move == 0 then
    emit_tracked(1, actor, 8, false)
  elseif move == 1 then
    emit_tracked(1, actor, 9, false)
  elseif move == 2 then
    emit_tracked(1, actor, 10, false)
  elseif move == 67 then
    -- Special-charge X3 is the ordinary SlashX3 binding.
    emit_tracked(1, actor, 10, false)
  elseif move == 121 or move == 122 then
    -- 1403@26 left-hand/late X3 uses the LateSlashX3 route.
    emit_tracked(1, actor, 33, false)
  elseif move == 29 then
    emit_tracked(1, actor, 10, false)
  elseif move == 102 or move == 103 then
    -- The 1443/1454 bridges only set up the sweep.  MIT emits DashCombo2
    -- (route 31, selector 32) together with the 1402@24 continuation.
    emit_tracked(1, actor, 32, false)
  elseif move == 4 or move == 111 then
    emit_tracked(1, actor, full_accel and 12 or 11, false)
  elseif move == 100 then
    -- The source emits DrawSlash with the follow-up clip, not with the
    -- 1440 wind-up: 1440 -> 1401@20 shares its entry frame with the PEL.
    emit_tracked(1, actor, 31, false)
  elseif move == 101 then
    -- The source emits DrawBurst on the 1404@22 continuation, after the
    -- 1441 draw opening.  Emitting it at 1441 ran ~22 frames too early.
    emit_tracked(1, actor, full_accel and 35 or 34, false)
  elseif move == 5 or move == 116 or move == 117 or move == 118
      or move == 123 or move == 124 then
    emit_blue_or_normal(1, actor, blue_fx, 48, 13, false)
  elseif move == 18 then
    emit_tracked(1, actor, 24, false)
  elseif move == 10 or move == 74 then
    -- 1414: sustained hyper-dash slash (blue on a Dash Charge release).
    emit_blue_or_normal(2, actor, blue_fx, 49, 20, false)
  elseif move == 26 or move == 110 then
    -- 1451 Air Dash Slash.
    emit_blue_or_normal(1, actor, blue_fx, 51, 27, false)
  elseif move == 115 then
    -- 1409 Air Burst Hover; 1410 Dive is emitted by move 51 on its entry.
    emit_blue_or_normal(2, actor, blue_fx, 52, 16, false)
  elseif move == 27 or move == 119 then
    -- 1453 Ground Dash Slash uses the same native route as Air Dash Slash.
    emit_tracked(1, actor, 27, false)
  elseif move == 30 then
    emit_blue_or_normal(1, actor, blue_fx, 50, 15, false)
  elseif move == 51 then
    emit_blue_or_normal(1, actor, blue_fx, 53, 17, false)
  elseif move == 52 then
    emit_blue_or_normal(1, actor, blue_fx, 54, 18, false)
  elseif move == 13 then
    emit_tracked(1, actor, 23, false)
  elseif move == 75 or move == 79 or move == 105 or move == 106 then
    emit_tracked(1, actor, 14, false)
  elseif move == 14 or move == 44 or move == 45 or move == 46 or move == 47 then
    emit_tracked(1, actor, 4, false)
  elseif move == 70 then
    emit_tracked(1, actor, 5, false)
  elseif move == 73 or move == 77 or move == 109 then
    -- Charged Jet Dash start uses the local XR charged-start row.
    emit_tracked(keep_flame and 4 or 1, actor, 7, false)
  elseif move == 76 or move == 78 or move == 120 then
    emit_tracked(keep_flame and 4 or 1, actor, 19, false)
  elseif move == 71 or move == 81 then
    if keep_flame then
      local desired = (dash_stage or 0) >= 2 and 1 or 0
      if not flame_on or flame_selector ~= desired then
        if emit_tracked(1, actor, desired, true) then
          flame_on = true
          flame_selector = desired
        end
      end
    end
    if not keep_dash then
      set_wake(actor, dash_wake_mask(0.0))
    end
  end

  if move == 71 or move == 81 then
    -- Wake layers were handled above; do not treat them as charge moves.
  elseif is_charge(move) then
    -- Charge particles do not start at f0.  FX.sync_charge_open()
    -- starts the ring and dorsal flame when the hatch opens / the loop
    -- begins, and FX.sync_charge_stage() handles later thresholds.
  elseif move == 62 then
    emit_tracked(4, actor, 30, false)
    emit_tracked(2, actor, full_accel and 22 or 21, false)
  elseif move == 68 then
    emit_tracked(4, actor, 30, false)
    emit_tracked(2, actor, 26, false)
  end
  last_move = move
end

-- Charge stage transitions: stage 1 and 2 re-use the stage flash row 28;
-- full charge (stage 3) switches to the full flash row 29.  This mirrors
-- the native stage cues 8/9/10 and is driven only when the stage actually
-- advances, never from action entry (doing it on 60/61 entry put the flash
-- before the charge had begun and left the real stage-ups silent visually).
function FX.charge_tier()
  if not charge_flame_on then return 0 end
  return (charge_flame_selector == 1) and 2 or 1
end

function FX.flame_tier()
  if not flame_on then return 0 end
  return (flame_selector == 1) and 2 or 1
end

function FX.stop_carried_flame()
  if charge_flame_on then
    stop_slot(3)
    charge_flame_on = false
    charge_flame_selector = nil
  end
  if flame_on then
    stop_slot(1)
    flame_on = false
    flame_selector = nil
  end
end

-- Start the charge ring and dorsal burner when the hatch opens (or when a
-- charge loop begins).  Startup frames 0..51 have no charge VFX.
function FX.sync_charge_open(actor, full_accel)
  if not bank.ready then return false end
  local ring = emit_tracked(2, actor, full_accel and 3 or 2, false)
  local flame_selector = full_accel and 1 or 0
  local flame_ok = emit_tracked(3, actor, flame_selector, true)
  if flame_ok then
    charge_flame_on = true
    charge_flame_selector = flame_selector
  end
  return ring or flame_ok
end

function FX.sync_charge_stage(actor, stage)
  if not bank.ready then return false end
  local selector = (stage or 0) >= 3 and 29 or 28
  local ok = emit_tracked(4, actor, selector, false)
  -- The dorsal flame follows the charge stage: ordinary through stage 1,
  -- royal blue from stage 2 on.  Re-emit on each stage like the native
  -- stage loop so the upgrade/refresh is visible at the actual threshold.
  local flame = (stage or 0) >= 2 and 1 or 0
  local flame_ok = emit_tracked(3, actor, flame, true)
  if flame_ok then
    charge_flame_on = true
    charge_flame_selector = flame
  end
  if ok then
    rm.log('info', string.format(
      'accel-axe-fx: charge transition stage=%d flash=%d flame=%d',
      stage, selector, flame))
  end
  return ok or flame_ok
end

-- Same-move loop restarts (70->71->71...) do not change the action key, so
-- no action_start reaches on_action when Dash Charge opens mid-loop.  The
-- gauge calls this when the charge opens or its stage changes; slot 1 is
-- reserved for the carried weapon-root burner during the dash loop.
function FX.sync_dash_charge(actor, opened, stage)
  if not bank.ready then return end
  if not opened or not release_hook_ok then
    if flame_on then
      stop_slot(1)
      flame_on = false
      flame_selector = nil
    end
    return
  end
  local desired = (stage or 0) >= 2 and 1 or 0
  if not flame_on or flame_selector ~= desired then
    if emit_tracked(1, actor, desired, true) then
      flame_on = true
      flame_selector = desired
    end
  end
end

-- MIT upstream retires wake layers as the dash slows: three layers through
-- age 48, two through age 84, then only JetCoast.  The gauge calls this
-- every frame while action 71/81 is active so the transition is not lost on
-- same-action loop restarts.
function FX.sync_dash_wake(actor, age)
  if not bank.ready then return end
  set_wake(actor, dash_wake_mask(age))
end

function FX.on_idle()
  if flame_on then
    stop_slot(1)
    flame_on = false
    flame_selector = nil
  end
  stop_sustained()
  last_move = nil
end

function FX.stop_all()
  stop_slots(1, 4)
  flame_on = false
  flame_selector = nil
  charge_flame_on = false
  charge_flame_selector = nil
  wake_active = 0
  wake_missing = 0
  last_move = nil
end

return FX
