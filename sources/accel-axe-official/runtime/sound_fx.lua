-- Native Accel Axe sound cues for the official Runtime Mods host.
--
-- Loads this port's bundled sound banks (`sound\se\pl\xr_ax\weapon` and
-- `sound\se\pl\xr_ax\common`) through the game resource manager and queues
-- cues on the game's audio queue, at the source cue's actor/weapon joint or
-- blast point (falling back to the hunter's model root).  The banks are
-- supplied by the mod's own accel_axe_resources archive.  Only official
-- rm.guest_* calls are used.
local base = (rm.game_base and rm.game_base()) or 0x200000
local SOUND_KIND = 0x2125bec
local RESOURCE_MANAGER = 0x2126a64
local AUDIO_ENGINE = 0x1896f5c
local CUE_LOOKUP = 0xb68280
local AUDIO_QUEUE = 0x4eeaa4
local JOINT_LOOKUP = 0xc1628
local HUNTER_GROUP = 7
local CUE_BASE = 4096
local position_ptr = 0

local banks = {
  { path = 'sound\\se\\pl\\xr_ax\\weapon', requested = false, ready = false, failed = false, res = 0 },
  { path = 'sound\\se\\pl\\xr_ax\\common', requested = false, ready = false, failed = false, res = 0 },
}
local logged = {}

local function log_once(key, message)
  if not logged[key] then
    logged[key] = true
    rm.log('info', message)
  end
end

local function read_u32(addr)
  local value = rm.guest_read_u32(addr)
  if type(value) ~= 'number' then return 0 end
  return value
end

local function read_u16(addr)
  local bytes = rm.guest_read_bytes and rm.guest_read_bytes(addr, 2) or nil
  if not bytes or #bytes < 2 then return 0 end
  return string.unpack('<I2', bytes)
end

local function joint_position(actor, joint, weapon)
  if not rm.guest_call or not rm.guest_read_bytes then return nil end
  local owner = actor
  if weapon then
    owner = read_u32(actor + 9120)
    if owner == 0 then return nil end
  elseif read_u32(actor + 1172) == 0 or read_u32(actor + 1176) == 0 then
    return nil
  end
  local ok, matrix = pcall(rm.guest_call, base + JOINT_LOOKUP, owner, joint)
  if not ok or type(matrix) ~= 'number' or matrix == 0
      or matrix == owner + 176 then
    return nil
  end
  local bytes = rm.guest_read_bytes(matrix + 48, 12)
  if not bytes or #bytes < 12 then return nil end
  local x, y, z = string.unpack('<fff', bytes)
  -- A live actor is in the arena's coordinate range (centimetres).  Reject
  -- uninitialised or clearly invalid joint matrices rather than queueing a
  -- cue at the origin.
  if math.abs(x) > 100000.0 or math.abs(y) > 100000.0
      or math.abs(z) > 100000.0 then
    return nil
  end
  if x ~= x or y ~= y or z ~= z then return nil end
  return string.pack('<fff', x, y, z), 'actor-joint-' .. tostring(joint)
end

local function sound_position(actor, joint)
  if type(joint) ~= 'number' or joint == 0 or joint == -1 then return nil end
  if joint == -2 then
    -- SHAPE_SHOT: the source uses the weapon joint 5.
    local point = joint_position(actor, 5, true)
    if point then return point, 'weapon-joint-5' end
    return nil
  end
  if joint == -4 then
    -- SHAPE_SLAM: source blast centre = hunter position + 100 cm forward.
    local raw = rm.guest_read_bytes and rm.guest_read_bytes(actor + 64, 12)
    if not raw or #raw < 12 then return nil end
    local x, y, z = string.unpack('<fff', raw)
    local yaw = read_u16(actor + 4076) * math.pi * 2.0 / 65536.0
    return string.pack('<fff', x + 100.0 * math.sin(yaw), y,
      z + 100.0 * math.cos(yaw)), 'slam-center'
  end
  if joint > 0 then
    local point = joint_position(actor, joint, false)
    if point then return point, 'actor-joint-' .. tostring(joint) end
  end
  return nil
end

local function request_bank(bank)
  if bank.requested or bank.failed then return end
  bank.requested = true
  if not rm.guest_alloc or not rm.guest_call then bank.failed = true; return end
  local ptr = rm.guest_alloc(#bank.path + 1)
  if not ptr or ptr == 0 then bank.failed = true; return end
  bank.path_ptr = ptr
  rm.guest_write_bytes(ptr, bank.path .. '\0')
  local manager = read_u32(base + RESOURCE_MANAGER)
  if manager == 0 then bank.failed = true; return end
  local vtable = read_u32(manager)
  if vtable == 0 then bank.failed = true; return end
  local fn = read_u32(vtable + 48)
  if fn == 0 then bank.failed = true; return end
  bank.manager = manager
  bank.fn = fn
  local res = rm.guest_call(fn, manager, base + SOUND_KIND, ptr, 2)
  if type(res) ~= 'number' or res == 0 then
    bank.failed = true
    rm.log('info', 'accel-axe-sfx: sound bank request failed ' .. bank.path
      .. ' (' .. tostring(res) .. ')')
    return
  end
  bank.res = res
  rm.log('info', 'accel-axe-sfx: sound bank queued ' .. bank.path)
end

local function poll_bank(bank)
  if not bank.requested or bank.ready or bank.failed then return end
  if bank.res == 0 then return end
  bank.polls = (bank.polls or 0) + 1
  if bank.polls % 90 == 0 and bank.manager and bank.fn and bank.path_ptr then
    -- Re-issue the native resource request periodically: the game accepts an
    -- asynchronous queue first and a synchronous retry while polling.
    local retried = rm.guest_call(bank.fn, bank.manager, base + SOUND_KIND,
      bank.path_ptr, 1)
    if type(retried) == 'number' and retried ~= 0 then
      if retried ~= bank.res then
        bank.res = retried
      end
    end
  end
  if bank.res == 0 then return end
  local flags = read_u32(bank.res + 80)
  if flags & 0x50 == 0x50 then
    bank.failed = true
    log_once('bankfail:' .. bank.path,
      'accel-axe-sfx: sound bank load failed ' .. bank.path)
    return
  end
  if flags & 0x51 ~= 1 then return end
  bank.ready = true
  rm.log('info', 'accel-axe-sfx: sound bank ready ' .. bank.path)
end

local function play(actor, bank_index, cue, joint)
  local bank = banks[bank_index + 1]
  if not bank then return false end
  if not bank.requested then request_bank(bank) end
  if not bank.ready then poll_bank(bank); return false end
  if not rm.guest_call then return false end
  local engine = read_u32(base + AUDIO_ENGINE)
  if engine == 0 then return false end
  local key = tostring(bank_index) .. ':' .. tostring(cue)
  local positioned, position_source
  local ok, err = pcall(function()
    local found = rm.guest_call(base + CUE_LOOKUP, bank.res, CUE_BASE + cue)
    if type(found) ~= 'number' or found == 0 then
      error('cue missing')
    end
    local point = actor + 64
    position_source = 'root'
    local resolved_source
    positioned, resolved_source = sound_position(actor, joint)
    if positioned then
      if position_ptr == 0 and rm.guest_alloc then
        position_ptr = rm.guest_alloc(16) or 0
      end
      if position_ptr ~= 0 then
        rm.guest_write_bytes(position_ptr, positioned)
        point = position_ptr
        position_source = resolved_source or 'joint'
      end
    end
    rm.guest_call(base + AUDIO_QUEUE, engine, HUNTER_GROUP, bank.res,
      CUE_BASE + cue, actor, point)
  end)
  if ok then
    if not logged['play:' .. key] then
      logged['play:' .. key] = true
      rm.log('info', string.format(
        'accel-axe-sfx: played bank=%d cue=%d actor=%08x', bank_index, cue, actor))
    end
    local spatial_key = 'spatial:' .. key .. ':' .. tostring(actor)
    if not logged[spatial_key] then
      logged[spatial_key] = true
      local bytes
      local x, y, z
      if positioned and position_source ~= 'root' then
        bytes = rm.guest_read_bytes(position_ptr, 12)
      else
        bytes = rm.guest_read_bytes(actor + 64, 12)
      end
      if bytes and #bytes >= 12 then
        x, y, z = string.unpack('<fff', bytes)
        rm.log('info', string.format(
          'accel-axe-sfx: spatial bank=%d cue=%d source=%s x=%.1f y=%.1f z=%.1f actor=%08x',
          bank_index, cue, position_source, x, y, z, actor))
      end
    end
  else
    log_once('fail:' .. key, string.format(
      'accel-axe-sfx: cue unavailable bank=%d cue=%d (%s)',
      bank_index, cue, tostring(err)))
  end
  return ok
end

local function poll()
  for i = 1, 2 do
    request_bank(banks[i])
    poll_bank(banks[i])
  end
end

return { play = play, poll = poll }
