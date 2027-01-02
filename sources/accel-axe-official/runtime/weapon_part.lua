-- Official Runtime Mods hook for the Accel Axe visual attachment.
--
-- The stock 1.0-preview content registry has no part_pose/part_play fields.
-- This file uses only documented Runtime Mods APIs:
--   * rm.hook on the live weapon-part update (game_base + 0x3078b8)
--   * guest memory reads/writes for the back/left-hand socket
--   * rm.guest_call / rm.guest_call_fp for the stock resource loader, the
--     weapon-part LMT bank and the primary hunter motion layer.
-- No executable/DLL is patched and no new host API is required.

local base = (rm.game_base and rm.game_base()) or 0x200000

local STYLE_ID = 18
local PART_ACTOR = 48
local PART_JOINT = 5068
local PART_OFFSET = 64
local PART_ROTATION = 80
local PART_SCALE = 96
local PART_RESET = 5128
local PART_BANK_BASE = 3844
local PART_CLIP_FIELD = 1204
local PART_FLAGS = 1212
local PART_FRAME_FIELD = 1276
local HATCH_CLOSED = 0
local HATCH_OPENING = 1
local HATCH_CLOSING = 2
local HATCH_STATIC_OPEN = 7
local HATCH_TRANSITION_FRAMES = 11.0
local WEAPON_ATTACH = 72
local ACTOR_PRIMARY = 9120
local ACTOR_SECONDARY = 9124
local ACTOR_ACTION = 0x2506
local ACTOR_ACTION_NO = 0x250a
local ACTOR_TOWN_IDLE = 0x03e8
local ACTOR_FRAME = 1280
local ACTOR_FRAME_END = 1284
local ACTOR_DRAWN = 10057
local ACTOR_SHEATH_1 = 0x4b5
local ACTOR_SHEATH_2 = 0x114c
local ACTOR_EQUIPMENT = 5060
local ACTOR_IDLE_BLEND = 4340
local ACTOR_MOTION_RATE = 5296
local RESOURCE_MANAGER = 0x2126a64
local PART_LMT_KIND = 0x2125210
local ROW_LOOKUP = 0xb49e54
local BANK_BIND = 0x957400
local START_WEAPON_CLIP = 0x954640
local START_HUNTER_MOTION = 0x53a06c
local QUERY_HUNTER_MOTION = 0x53a058

local BACK = {
  joint = 1,
  offset = { -35.0, 26.0, -33.0 },
  rotation = { 0.080047, 0.702561, -0.080047, 0.702561 },
  scale = 0.8,
}
local LEFT = {
  joint = 8,
  offset = { 3.0, -2.0, -4.0 },
  rotation = { -0.212631, -0.212631, 0.674380, 0.674380 },
  scale = 1.0,
}
local RIGHT = {
  joint = 12,
  offset = { -3.0, -2.0, -7.0 },
  rotation = { -0.212631, 0.212631, -0.674380, 0.674380 },
  scale = 1.0,
}

local X2_CATCH_MALE = { 1.620, -2.685, -0.617 }
local X2_CATCH_FEMALE = { 2.639, -2.089, -4.345 }
local X3_CATCH_MALE = { -4.485, -5.455, -7.589 }
local X3_CATCH_FEMALE = { -2.122, -2.884, -9.065 }
local SLAM_CATCH_MALE = { -3.580, -6.193, -4.473 }
local SLAM_CATCH_FEMALE = { -1.767, -3.831, -6.820 }

local logged = {}
local function log_once(key, message)
  if not logged[key] then
    logged[key] = true
    rm.log('info', message)
  end
end

local function u8(addr)
  local b = rm.guest_read_bytes(addr, 1)
  if not b or #b < 1 then return nil end
  return b:byte(1)
end

local function u16(addr)
  local b = rm.guest_read_bytes(addr, 2)
  if not b or #b < 2 then return nil end
  return string.unpack("<I2", b)
end

local function f32(addr)
  local b = rm.guest_read_bytes(addr, 4)
  if not b or #b < 4 then return nil end
  return (string.unpack("<f", b))
end

local function write_floats(addr, values)
  local fmt = "<" .. string.rep("f", #values)
  return rm.guest_write_bytes(addr, string.pack(fmt, table.unpack(values)))
end

local function read_cstring(addr, limit)
  if not addr or addr == 0 then return "" end
  local b = rm.guest_read_bytes(addr, limit or 64)
  if not b then return "" end
  return b:match("^[^%z]*") or ""
end

-- uPlWeapon (actor+9120/9124) is itself the drawn uFestaChar/uModel.  Its LMT
-- resource path lives at model+0xf0 -> resource+0x08.
local function model_path(model)
  if not model or model == 0 then return "" end
  local resource = rm.guest_read_u32(model + 0xf0)
  if not resource or resource == 0 then return "" end
  return read_cstring(resource + 0x08, 96)
end

local function hunter_is_female(actor)
  local equipment = rm.guest_read_u32(actor + ACTOR_EQUIPMENT) or 0
  return equipment ~= 0 and u8(equipment + 1240) == 1
end

-- Visiting the older villages (Yukumo, Pokke, Kokoto) can leave PL_FLAGS bit
-- 0 set after the town transition even though the actor is already in the
-- sheathed idle (1:1000).  The game's separate weapon-visible bytes say fully
-- stowed in that state: +0x4b5 = 0 and +0x114c = 0.  Genuine drawn states keep
-- at least one of those two bytes non-zero (the host probe measured 5/1 for a
-- stock Hammer; this Accel Axe style shows 15/0 while drawn).  Use the pair to
-- decide the pose, so a stale logical bit cannot hold the axe in one hand
-- while the hunter is sheathed.
local function actor_pose_drawn(flags, actor)
  -- 1:1000 is GU's sheathed town idle.  On a slower startup the display
  -- bytes can themselves still contain transient non-zero values during the
  -- first frames in that action, so the display-byte guard alone can attach
  -- the axe to the left hand briefly.  Trust the action itself here: this
  -- idle is sheathed regardless of any stale actor bytes.
  if (u16(actor + ACTOR_ACTION) or 0) == 1
      and (u16(actor + ACTOR_ACTION_NO) or 0) == ACTOR_TOWN_IDLE then
    return false
  end
  if (flags % 2) == 0 then return false end
  local sheath1 = u8(actor + ACTOR_SHEATH_1) or 0
  local sheath2 = u8(actor + ACTOR_SHEATH_2) or 0
  return sheath1 ~= 0 or sheath2 ~= 0
end

local function apply_socket(part, actor, socket)
  write_floats(part + PART_OFFSET, socket.offset)
  write_floats(part + PART_ROTATION, socket.rotation)
  write_floats(part + PART_SCALE, { socket.scale, socket.scale, socket.scale })
  rm.guest_write_u32(part + PART_RESET, 0)
  if rm.guest_read_u32(part + PART_JOINT) ~= socket.joint then
    local vtable = rm.guest_read_u32(part)
    local attach = vtable and vtable ~= 0 and rm.guest_read_u32(vtable + WEAPON_ATTACH) or 0
    if attach and attach ~= 0 then
      rm.guest_write_u32(part + PART_JOINT, socket.joint)
      rm.guest_call(attach, part, actor, socket.joint)
    end
  end
end

local function copy_socket(socket)
  return {
    joint = socket.joint,
    offset = { socket.offset[1], socket.offset[2], socket.offset[3] },
    rotation = {
      socket.rotation[1], socket.rotation[2],
      socket.rotation[3], socket.rotation[4],
    },
    scale = socket.scale,
  }
end

local function smoothstep(t)
  if t < 0.0 then t = 0.0 elseif t > 1.0 then t = 1.0 end
  return t * t * (3.0 - 2.0 * t)
end

local function lerp(a, b, t)
  return a + (b - a) * t
end

local function nlerp4(a, b, t)
  local bx, by, bz, bw = b[1], b[2], b[3], b[4]
  local dot = a[1] * bx + a[2] * by + a[3] * bz + a[4] * bw
  if dot < 0.0 then
    bx, by, bz, bw = -bx, -by, -bz, -bw
  end
  local q = {
    a[1] + (bx - a[1]) * t,
    a[2] + (by - a[2]) * t,
    a[3] + (bz - a[3]) * t,
    a[4] + (bw - a[4]) * t,
  }
  local len_sq = q[1] * q[1] + q[2] * q[2] + q[3] * q[3] + q[4] * q[4]
  if len_sq <= 1.0e-10 then return { 0.0, 0.0, 0.0, 1.0 } end
  local g = len_sq
  for _ = 1, 6 do g = 0.5 * (g + len_sq / g) end
  return { q[1] / g, q[2] / g, q[3] / g, q[4] / g }
end

-- X2 f36..40 eases from the incoming left-hand blend into the right-hand grip.
local function right_socket(frame)
  local socket = copy_socket(RIGHT)
  if frame < 41.0 then
    local t = smoothstep((frame - 36.0) / 5.0)
    local start_offset = { 0.5, -2.0, -5.5 }
    local start_rotation = { -0.128231, -0.018139, -0.730210, 0.670837 }
    for i = 1, 3 do
      socket.offset[i] = lerp(start_offset[i], RIGHT.offset[i], t)
    end
    socket.rotation = nlerp4(start_rotation, RIGHT.rotation, t)
  end
  return socket
end

-- Pull the weapon back into the left hand over six frames after a right-hand
-- swing.  The left joint stays 8; only its local offset eases to the rest pose.
local function catch_socket(frame, start, origin)
  local socket = copy_socket(LEFT)
  local t = smoothstep((frame - start) / 6.0)
  for i = 1, 3 do
    socket.offset[i] = lerp(origin[i], LEFT.offset[i], t)
  end
  return socket
end

local function choose_socket(group, slot, frame, drawn, move, combo3_left, female)
  -- Stock draw: play the authored 1002 clip and hand the weapon over at f14.
  if group == 1 and slot == 1 then
    return frame < 14.0 and BACK or LEFT
  end
  -- Stock stationary/moving sheathe: keep the weapon in hand until the
  -- authored hand-off frame, then put it on the back.
  if group == 1 and (slot == 2 or slot == 3) then
    local handoff = slot == 2 and 32.0 or 52.0
    return frame < handoff and LEFT or BACK
  end
  if group == 0x10 and move then
    -- Authored draw openings start with the weapon on the back.  1440
    -- hands it to the left hand at f8; 1441/1442 at f10.  Setting drawn=true
    -- at entry alone would put the weapon in the hand from frame zero.
    if move == 3 and frame < 8.0 then
      return BACK
    elseif (move == 21 or move == 80) and frame < 10.0 then
      return BACK
    elseif move == 1 or move == 102 or move == 103 then
      -- X2: right-hand swing, then a six-frame catch back to the left.
      -- 102 (1443 bridge) and 103 (1454 bridge) both continue into the
      -- same 1402 clip at f24, so they use the identical f36 right-hand
      -- switch and f98..104 left-hand catch.  Leaving these on the default
      -- left socket made the axe visibly detach from the right-hand swing
      -- after an A1 -> X turn sweep.
      if frame >= 36.0 and frame < 98.0 then
        return right_socket(frame)
      end
      if frame >= 98.0 and frame < 104.0 then
        return catch_socket(frame, 98.0,
          female and X2_CATCH_FEMALE or X2_CATCH_MALE)
      end
    elseif move == 5 or move == 116 or move == 117 or move == 118
        or move == 123 or move == 124 then
      -- A2: right-hand rising slash at the beginning of the move,
      -- including the three Dash Charge stage variants 116/117/118.
      if frame >= 12.0 and frame < 28.0 then
        return RIGHT
      end
    elseif move == 2 or move == 29 then
      -- X3/LATE_SLAM started from X2 holds in the right hand before the catch.
      -- Starts queued from A2 (combo3_left) stay in the left hand.
      if frame >= 17.0 and frame < 23.0 then
        local origin
        if move == 29 then
          origin = female and SLAM_CATCH_FEMALE or SLAM_CATCH_MALE
        else
          origin = female and X3_CATCH_FEMALE or X3_CATCH_MALE
        end
        return catch_socket(frame, 17.0, origin)
      end
      if not combo3_left and frame < 17.0 then
        return RIGHT
      end
    end
  end
  return drawn and LEFT or BACK
end

local function new_lmt_state(path)
  return { path = path, ptr = nil, path_ptr = nil, failed = false }
end
local part_bank = new_lmt_state("weapon\\xr\\accel_axe\\mot\\0")
local idle_bank = new_lmt_state("player\\mot\\xr_ax\\0")

-- Poll the stock LMT resource loader.  Returns the resource once loaded.
local function ready_lmt(state)
  if state.failed then return nil end
  if state.ptr then
    local flags = rm.guest_read_u32(state.ptr + 80) or 0
    if (flags & 0x51) == 1 then return state.ptr end
    if (flags & 0x51) ~= 0 then
      state.failed = true
      log_once("failed:" .. state.path, string.format(
        "accel-axe-official: LMT %s failed flags=%08x", state.path, flags))
    end
    return nil
  end
  local manager = rm.guest_read_u32(base + RESOURCE_MANAGER)
  if not manager or manager == 0 then return nil end
  local vtable = rm.guest_read_u32(manager)
  local load_fn = vtable and vtable ~= 0 and rm.guest_read_u32(vtable + 48) or 0
  if not load_fn or load_fn == 0 then return nil end
  if not state.path_ptr then
    state.path_ptr = rm.guest_alloc(64)
    if not state.path_ptr then return nil end
    rm.guest_write_bytes(state.path_ptr, state.path .. "\0")
  end
  local ptr, err = rm.guest_call(load_fn, manager, base + PART_LMT_KIND, state.path_ptr, 1)
  if not ptr or ptr == 0 then
    log_once("loadfail:" .. state.path, "accel-axe-official: LMT request failed for " ..
      state.path .. ": " .. tostring(err))
    return nil
  end
  state.ptr = ptr
  local flags = rm.guest_read_u32(ptr + 80) or 0
  if (flags & 0x51) == 1 then return ptr end
  return nil
end

local function has_clip(resource, slot)
  local row = rm.guest_call(base + ROW_LOOKUP, resource, slot)
  return row ~= nil and row ~= 0
end

-- Attach a private LMT to a free runtime motion bank on a live hunter/part.
local function bind_bank(model, resource)
  for bank = 8, 15 do
    if rm.guest_read_u32(model + PART_BANK_BASE + 4 * bank) == resource then
      return bank
    end
  end
  for bank = 15, 8, -1 do
    if (rm.guest_read_u32(model + PART_BANK_BASE + 4 * bank) or 0) == 0 then
      rm.guest_call(base + BANK_BIND, model, resource, bank)
      if rm.guest_read_u32(model + PART_BANK_BASE + 4 * bank) ~= resource then
        return nil
      end
      return bank
    end
  end
  return nil
end

-- The weapon-part LMT has 0=closed, 1=opening (11 frames), 2=closing
-- (11 frames), 6=Full Accel (not wired yet) and 7=static open.
local function ensure_part_clip(part, actor, hatch_slot)
  local resource = ready_lmt(part_bank)
  if not resource then return end
  local bank = bind_bank(part, resource)
  if not bank then return end
  local packed = (bank << 8) | hatch_slot
  local current = u16(part + PART_CLIP_FIELD) or 0
  if current ~= packed then
    if not has_clip(resource, hatch_slot) then return end
    local motion = rm.guest_call(base + QUERY_HUNTER_MOTION, actor)
    if motion then rm.guest_write_u32(part + 5060, motion) end
    local r0, err = rm.guest_call_fp(base + START_WEAPON_CLIP, {
      ints = { part, 0, packed, 0 },
      floats = { 0.0, 0.0, 1.0 },
    })
    if r0 == nil then
      log_once("partclipfail:" .. tostring(part), "accel-axe-official: weapon part clip failed: " .. tostring(err))
      return
    end
    log_once("partclip:" .. tostring(part) .. ":" .. tostring(hatch_slot), string.format(
      "accel-axe-official: weapon part clip slot %d started part=%08x bank=%d",
      hatch_slot, part, bank))
  end
  rm.guest_write_u32(part + PART_FLAGS, (rm.guest_read_u32(part + PART_FLAGS) or 0) | 0x10)
end

local hatch_state = {}

local function set_hatch_slot(state, slot)
  if state.slot ~= slot then
    state.slot = slot
    state.timer = 0.0
  end
end

local function action_hatch_slot(move)
  if move == 4 or move == 5 or move == 10 or move == 18 or move == 27
      or move == 116 or move == 117 or move == 118 or move == 119
      or move == 123 or move == 124
      or move == 105 or move == 106
      or move == 15 or move == 40 or move == 41 or move == 42 or move == 43
      or move == 26 or move == 30 or move == 115 or move == 51 or move == 52
      or move == 74 or move == 75 or move == 79
      or move == 61 or move == 113 or move == 62 or move == 68
      or move == 111 or move == 112 or move == 114
      or move == 125 or move == 126 then
    return HATCH_STATIC_OPEN
  end
  if move == 13 or move == 14 or move == 44 or move == 45 or move == 46
      or move == 47 then
    return HATCH_OPENING
  end
  if move == 16 or move == 31 or move == 32 or move == 38 then
    return HATCH_CLOSING
  end
  return HATCH_CLOSED
end

local function shared_gauge()
  local shared = rawget(_G, 'ACCEL_AXE_SHARED')
  if type(shared) == 'table' then return shared end
  return nil
end

-- Hatch state machine: action windows, 11-frame open/close transitions,
-- overheat forcing the hatch open (slot 7), and the idle Full Accel hatch
-- (slot 6).
local function update_hatch(part, group, act_no, move, frame, drawn)
  local shared = shared_gauge()
  local overheated = drawn and shared ~= nil and shared.overheat == true
  local full_accel = drawn and shared ~= nil and shared.full_accel == true
  local dash_charge_open = drawn and shared ~= nil
    and shared.dash_charge_opened == true
  local state = hatch_state[part]
  if not state then
    state = { slot = HATCH_CLOSED, timer = 0.0, key = nil, overheat_hatch = false }
    hatch_state[part] = state
  end
  local function want(slot)
    if overheated and (slot == HATCH_CLOSED or slot == HATCH_CLOSING) then
      return HATCH_STATIC_OPEN
    end
    return slot
  end
  local key = group * 65536 + act_no
  if state.key ~= key then
    state.key = key
    set_hatch_slot(state, want(group == 0x10 and action_hatch_slot(move) or HATCH_CLOSED))
  end
  if drawn and group == 0x10 and (move == 71 or move == 81) then
    if dash_charge_open then
      if state.slot == HATCH_CLOSED or state.slot == HATCH_CLOSING then
        set_hatch_slot(state, HATCH_OPENING)
      end
    elseif state.slot ~= HATCH_CLOSED and state.slot ~= HATCH_CLOSING then
      set_hatch_slot(state, want(HATCH_CLOSING))
    end
  end
  if overheated then
    if not state.overheat_hatch then
      state.overheat_hatch = true
      if state.slot == HATCH_CLOSED or state.slot == HATCH_CLOSING then
        set_hatch_slot(state, HATCH_OPENING)
      end
    end
  elseif state.overheat_hatch then
    state.overheat_hatch = false
    if move == nil and (state.slot == HATCH_OPENING or state.slot == HATCH_STATIC_OPEN) then
      set_hatch_slot(state, HATCH_CLOSING)
    end
  end
  if drawn and group == 0x10 and move then
    if move == 60 or move == 66 or move == 108 then
      if frame >= 52.0 and state.slot == HATCH_CLOSED then
        set_hatch_slot(state, HATCH_OPENING)
      end
    elseif move == 64 or move == 65 then
      if frame >= 30.0 and state.slot == HATCH_CLOSED then
        set_hatch_slot(state, HATCH_OPENING)
      end
    end
    if move == 62 then
      if frame >= 142.0 then
        set_hatch_slot(state, want(HATCH_CLOSED))
      elseif frame >= 130.0 then
        if state.slot ~= HATCH_CLOSING and state.slot ~= HATCH_CLOSED then
          set_hatch_slot(state, want(HATCH_CLOSING))
        end
      elseif state.slot ~= HATCH_STATIC_OPEN and state.slot ~= HATCH_OPENING then
        set_hatch_slot(state, HATCH_OPENING)
      end
    elseif move == 68 then
      if frame >= 170.0 then
        set_hatch_slot(state, want(HATCH_CLOSED))
      elseif frame >= 158.0 and state.slot ~= HATCH_CLOSING then
        set_hatch_slot(state, want(HATCH_CLOSING))
      end
    elseif move == 10 then
      if frame >= 107.0 then
        set_hatch_slot(state, want(HATCH_CLOSED))
      elseif frame >= 95.0 and state.slot ~= HATCH_CLOSING then
        set_hatch_slot(state, want(HATCH_CLOSING))
      end
    elseif move == 27 then
      if frame >= 64.0 then
        set_hatch_slot(state, want(HATCH_CLOSED))
      elseif frame >= 52.0 and state.slot ~= HATCH_CLOSING then
        set_hatch_slot(state, want(HATCH_CLOSING))
      end
    elseif move == 105 or move == 106 then
      if frame >= 54.0 then
        set_hatch_slot(state, want(HATCH_CLOSED))
      elseif frame >= 42.0 and state.slot ~= HATCH_CLOSING then
        set_hatch_slot(state, want(HATCH_CLOSING))
      end
    end
  end
  -- Overheat redirect for any closing/closed target chosen above.
  if overheated and (state.slot == HATCH_CLOSED or state.slot == HATCH_CLOSING) then
    set_hatch_slot(state, HATCH_STATIC_OPEN)
  end
  if state.slot == HATCH_OPENING or state.slot == HATCH_CLOSING then
    state.timer = state.timer + 1.0
    if state.timer >= HATCH_TRANSITION_FRAMES then
      state.slot = state.slot == HATCH_OPENING and HATCH_STATIC_OPEN or HATCH_CLOSED
      state.timer = 0.0
    end
  end
  local out
  if not drawn then
    out = state.slot == HATCH_CLOSING and HATCH_CLOSING or HATCH_CLOSED
  elseif state.slot ~= HATCH_CLOSED then
    out = state.slot
  elseif overheated then
    out = HATCH_STATIC_OPEN
  elseif full_accel then
    out = 6
  else
    out = HATCH_CLOSED
  end
  if state.last_out ~= out then
    local previous = state.last_out
    state.last_out = out
    local sfx = rawget(_G, 'ACCEL_AXE_SFX')
    if type(sfx) == 'table' and sfx.play and previous ~= nil then
      local was_open = previous == HATCH_OPENING or previous == HATCH_STATIC_OPEN
      local now_open = out == HATCH_OPENING or out == HATCH_STATIC_OPEN
      local actor = rm.guest_read_u32(part + PART_ACTOR) or 0
      if now_open and not was_open then
        sfx.play(actor, 1, 5)
      elseif was_open and not now_open then
        sfx.play(actor, 1, 20)
      end
    end
    rm.log('info', string.format(
      'accel-axe-official: hatch out slot=%d part=%08x group=%04x slot=%04x move=%s full=%s overheat=%s',
      out, part, group, act_no, tostring(move or "-"), tostring(full_accel), tostring(overheated)))
  end
  return out
end

-- Authored hunter body clips from player\mot\xr_ax\0
-- (slot 1 idle, slot 2 draw, slot 4 drawn walk).
local idle_state = {}
local draw_state = {}
local sheathe_state = {}
local combo3_left = {}
local previous_action = {}
local hunter_maps = {}

-- The style's free-drawn motions are requested by GU as 5001 (idle) and
-- 5004 (walk).  Preparing the XR bank and the female slot here lets the
-- native request hook below redirect those requests before they play, just
-- like a motion encoder.  This is kept independent from the fallback that
-- repairs the clip after an action change.
local function ensure_hunter_map(actor)
  local resource = ready_lmt(idle_bank)
  if not resource then return nil end
  local known = hunter_maps[actor]
  if known and known.resource == resource
      and rm.guest_read_u32(actor + PART_BANK_BASE + 4 * known.bank) == resource then
    return known
  end
  local bank = bind_bank(actor, resource)
  if not bank then return nil end
  local female = hunter_is_female(actor)
  local idle = female and has_clip(resource, 129) and 129 or 1
  local walk = female and has_clip(resource, 132) and 132 or 4
  local draw = female and has_clip(resource, 130) and 130 or 2
  local sheathe = female and has_clip(resource, 131) and 131 or 3
  local moving = female and has_clip(resource, 137) and 137 or 9
  local roll_forward = female and has_clip(resource, 139) and 139 or 11
  local roll_left = female and has_clip(resource, 140) and 140 or 12
  local roll_right = female and has_clip(resource, 141) and 141 or 13
  local info = {
    resource = resource,
    bank = bank,
    idle = idle,
    walk = walk,
    draw = draw,
    sheathe = sheathe,
    moving = moving,
    roll_forward = roll_forward,
    roll_left = roll_left,
    roll_right = roll_right,
  }
  hunter_maps[actor] = info
  return info
end

local function start_hunter_clip(actor, slot, blend, start)
  local info = ensure_hunter_map(actor)
  if not info then return false end
  local resource = info.resource
  local bank = info.bank
  local female = hunter_is_female(actor)
  if female and has_clip(resource, slot + 128) then slot = slot + 128 end
  if not has_clip(resource, slot) then return false end
  local request = bank * 1000 + slot
  -- 0x53a06c follows the stock ARM hard-float ABI used by GU's
  -- play_motion(): s0 is the clip start frame, s1 is the crossfade duration
  -- and s2 is the playback rate.  Passing blend first would make "blend=8"
  -- start the clip at frame 8 with an instant cut instead of crossfading.
  local r0, err = rm.guest_call_fp(base + START_HUNTER_MOTION, {
    ints = { actor, 0, request, 0 },
    floats = { start or 0.0, blend, 1.0 },
  })
  if r0 == nil then
    log_once("hunterclipfail:" .. tostring(actor) .. ":" .. tostring(slot),
      "accel-axe-official: hunter clip play failed: " .. tostring(err))
    return false
  end
  write_floats(actor + ACTOR_IDLE_BLEND, { blend })
  write_floats(actor + ACTOR_MOTION_RATE, { 1.0 })
  return bank, slot
end

-- The motion encoder redirects GU's standard drawn idle/walk requests to
-- the XR clips before the native motion starts.  The official RM content API
-- has no encoder field, so use a guest-entry hook on the same native motion
-- layer call: leave all arguments alone except the requested clip.  This
-- avoids creating an original-pose frame that Lua would only repair later.
local native_request_handle, native_request_err = rm.hook(
  base + START_HUNTER_MOTION, rm.BEFORE, 10, function(call)
    local actor = rm.call_arg(call, 0)
    local info = hunter_maps[actor]
    if not info then return end
  local request = rm.call_arg(call, 2)
  local flags = u8(actor + ACTOR_DRAWN) or 0
  local pose_drawn = actor_pose_drawn(flags, actor)
  local slot
    if request == 5001 then
      slot = info.idle
    elseif request == 5004 then
      slot = info.walk
    elseif request == 5002 then
      slot = info.draw
    elseif request == 5003 then
      slot = info.sheathe
    elseif request == 5009 then
      slot = info.moving
    elseif request == 5012 then
      if not pose_drawn then return end
      slot = info.roll_left
    elseif request == 5013 then
      if not pose_drawn then return end
      slot = info.roll_right
    elseif request == 28 then
      if not pose_drawn then return end
      local group = u16(actor + ACTOR_ACTION) or 0
      local action = u16(actor + ACTOR_ACTION_NO) or 0
      if group ~= 1 or action ~= 6 then return end
      local shared = rawget(_G, 'ACCEL_AXE_SHARED')
      local wanted = type(shared) == 'table' and shared.roll_request_slot or nil
      if not wanted and type(shared) == 'table' then
        wanted = shared.roll_direction_slot
      end
      if wanted == 12 then
        slot = info.roll_left
      elseif wanted == 13 then
        slot = info.roll_right
      else
        slot = info.roll_forward
      end
      if type(shared) == 'table' then shared.roll_request_slot = nil end
    else
      return
    end
    -- Idle/walk are drawn-locomotion choices only.  Draw and the two
    -- sheathe requests must be substituted before GU changes the drawn bit,
    -- otherwise the default body clip is already committed.
    if (request == 5001 or request == 5004) and not pose_drawn then
      return
    end
    local mapped = info.bank * 1000 + slot
    if mapped == request then return end
    if rm.call_set_arg(call, 2, mapped) then
      log_once('remap:' .. tostring(actor) .. ':' .. tostring(request)
          .. ':' .. tostring(slot),
        string.format(
          'accel-axe-official: native motion remapped %d -> %d actor=%08x bank=%d slot=%d',
          request, mapped, actor, info.bank, slot))
    end
  end)
if native_request_handle then
  rm.log('info', string.format(
    'accel-axe-official: native motion remap installed at %08x (BEFORE)',
    base + START_HUNTER_MOTION))
else
  rm.log('info', 'accel-axe-official: native motion remap unavailable: '
    .. tostring(native_request_err))
end

-- Start one of the authored drawn-roll clips on the already-bound xr_ax
-- hunter bank.  The gauge calls this at the first update after entering the
-- native 1:6 action (action frame 0); doing it inside the transition is
-- overwritten by the action's initial native motion request.
function accel_axe_roll_clip_play(actor, slot)
  local info = ensure_hunter_map(actor)
  local expected = info and (slot == 12 and info.roll_left
    or slot == 13 and info.roll_right or info.roll_forward) or nil
  local seen = u16(actor + 1204) or 0
  if info and expected and (seen >> 8) == info.bank
      and (seen & 0xff) == expected then
    -- The native 1:6 request was already redirected to this XR roll clip.
    -- Returning the installed pack avoids restarting the same roll at frame 0.
    return info.bank, expected
  end
  return start_hunter_clip(actor, slot, 0.0)
end

local function move_strength()
  if not rm.input_sticks then return 0.0 end
  local sticks = rm.input_sticks()
  if type(sticks) ~= "table" then return 0.0 end
  local lx = tonumber(sticks.lx) or 0.0
  local ly = tonumber(sticks.ly) or 0.0
  return math.min(1.0, math.sqrt(lx * lx + ly * ly))
end

local function is_free_drawn(group, slot)
  -- Keep this identical to the controller's free-drawn table.  These extra
  -- 1:4/1:5/1:46..48 and 32:0/1/6/9 states appear briefly during attack
  -- recoveries and combo transitions; omitting them let the stock default
  -- drawn pose flash through for a few frames.
  return (group == 1 and (slot == 0 or slot == 4 or slot == 5
        or slot == 46 or slot == 47 or slot == 48))
    or (group == 2 and (slot <= 3 or slot == 5 or slot == 16 or slot == 30))
    or (group == 32 and (slot == 0 or slot == 1 or slot == 6 or slot == 9))
end

-- Override only free drawn locomotion.  This port selects slot 4 at 50%
-- tilt or more, otherwise slot 1.  Official stock walking reports group 2;
-- that always uses the authored walk clip even if the input API reports zero.
local function desired_drawn_slot(group, previous_slot)
  local strength = move_strength()
  -- GU reports walking as group 2.  While it settles back through 1:0, keep
  -- the walk clip until the stick is clearly released; otherwise a stick
  -- hovering near 0.5 would restart idle/walk every few frames.
  if group == 2 or strength >= 0.5 then return 4 end
  if previous_slot == 4 and strength >= 0.35 then return 4 end
  return 1
end

local function start_drawn_locomotion(actor, group, slot, blend, label,
    start)
  local strength = move_strength()
  local state = idle_state[actor]
  local desired = desired_drawn_slot(
    group, state and state.slot or nil)
  if not state then
    state = { playing = false, slot = nil, packed = nil }
    idle_state[actor] = state
  end
  local bank, actual = start_hunter_clip(actor, desired, blend, start)
  state.playing = bank and true or false
  state.slot = desired
  state.packed = bank and ((bank << 8) | actual) or nil
  state.phase = start or 0.0
  state.remapped = false
  if blend and blend > 0.0 then
    state.recovery_blend = blend
    state.recovery_until = (start or 0.0) + blend + 2.0
  else
    state.recovery_blend = nil
    state.recovery_until = nil
  end
  if state.playing then
    local seen = u16(actor + 1204) or 0
    rm.log('info', string.format(
      'accel-axe-official: drawn %s actor=%08x action=%04x:%04x clip=%d blend=%.1f start=%.1f packed=%04x seen=%04x',
      label, actor, group, slot, desired, blend, start or 0.0,
      state.packed, seen))
    if desired == 4 then
      log_once("walk:" .. tostring(actor), string.format(
        "accel-axe-official: drawn walk clip started actor=%08x slot=%d bank=%d strength=%.2f",
        actor, desired, bank, strength))
    else
      log_once("idle:" .. tostring(actor), string.format(
        "accel-axe-official: drawn idle clip started actor=%08x slot=%d bank=%d strength=%.2f",
        actor, desired, bank, strength))
    end
  end
end

local function ensure_drawn_locomotion(actor, group, slot, drawn)
  if not drawn or not is_free_drawn(group, slot) then
    idle_state[actor] = nil
    return
  end
  local state = idle_state[actor]
  local frame = f32(actor + ACTOR_FRAME) or 0.0
  local seen = u16(actor + 1204) or 0
  -- The native request hook has already selected the XR idle/walk clip in
  -- this case.  Treat GU's XR request as authoritative and do not restart
  -- the clip just because the stock action group changed between 1:0 and
  -- 2:0.  The Lua handoff below is a fallback only.
  local info = hunter_maps[actor]
  if info and (seen >> 8) == info.bank then
    local actual = seen & 0xff
    local base_slot
    if actual == info.idle then
      base_slot = 1
    elseif actual == info.walk then
      base_slot = 4
    end
    if base_slot then
      if not (state and state.playing and state.slot == base_slot
          and state.packed == seen) then
        state = {
          playing = true,
          slot = base_slot,
          packed = seen,
          phase = frame,
        }
        idle_state[actor] = state
      else
        state.phase = frame
      end
      state.remapped = true
      return
    end
  end
  local desired = desired_drawn_slot(group, state and state.slot or nil)
  local correct = state and state.playing and state.slot == desired
    and state.packed == seen
  if not correct then
    -- A single authoritative request, after GU has finished its native
    -- transition.  Preserve one recovery blend when leaving an attack/draw;
    -- any later overwrite is a hard correction.
    local recovery = 0.0
    local same_clip = state and state.playing and state.slot == desired
    local start = same_clip and (state.phase or 0.0) or 0.0
    local previous = previous_action[actor]
    if not state and previous then
      if previous.group == 0x10 then
        recovery = 8.0
      elseif previous.group == 1 and previous.action_no == 1 then
        recovery = 4.0
      end
    elseif same_clip then
      -- GU briefly re-requests its stock free motion when 1:0 changes to
      -- 2:0.  Re-seat the same authored clip at the cached playhead with no
      -- blend, so the walk/idle cycle continues instead of snapping to
      -- frame 0 on every group transition.  If this happens during the
      -- opening recovery blend (GU often changes 1:0 to 2:0 one frame after
      -- an attack), keep the original blend duration so that second request
      -- does not cut the transition short.
      if (state.recovery_blend or 0.0) > 0.0
          and (state.phase or 0.0) <= (state.recovery_until or 0.0) then
        recovery = state.recovery_blend
      else
        recovery = 0.0
      end
    end
    start_drawn_locomotion(actor, group, slot, recovery,
      'locomotion handoff', start)
    return
  end
  state.phase = frame
  if state.recovery_until and frame > state.recovery_until then
    state.recovery_blend = nil
    state.recovery_until = nil
  end
  local finish = f32(actor + ACTOR_FRAME_END) or 0.0
  if finish > 0 and frame >= finish - 0.25 then
    start_drawn_locomotion(actor, group, slot, 4.0, 'locomotion loop', 0.0)
  end
end

local function ensure_draw(actor, group, slot, label)
  if not (group == 1 and slot == 1) then
    draw_state[actor] = nil
    return
  end
  local state = draw_state[actor]
  if not state then
    state = { playing = false }
    draw_state[actor] = state
  end
  local seen = u16(actor + 1204) or 0
  local info = hunter_maps[actor]
  if info and (seen >> 8) == info.bank and (seen & 0xff) == info.draw then
    if not (state.playing and state.action_key == 65537
        and state.packed == seen) then
      state = {
        playing = true,
        action_key = 65537,
        packed = seen,
        remapped = true,
      }
      draw_state[actor] = state
    end
    state.remapped = true
    return
  end
  local correct = state.playing and state.action_key == 65537
    and state.packed == seen
  if not correct then
    -- Validate the actual packed motion, not only our earlier request.
    local bank, actual = start_hunter_clip(actor, 2, 0.0)
    state.playing = bank and true or false
    state.action_key = 65537
    state.packed = bank and ((bank << 8) | actual) or nil
    if state.playing then
      local now = u16(actor + 1204) or 0
      rm.log('info', string.format(
        "accel-axe-official: draw %s actor=%08x blend=0.0 packed=%04x seen=%04x",
        label or 'clip started', actor, state.packed, now))
    end
  end
end

-- GU's ordinary/moving sheathe requests 5003/5009 are not XR clips.  The
-- official port maps them to XR 1003 (bank 0 slot 3) and 1009 (slot 9).
-- Without this override the native action falls back to the default body
-- pose while moving.  Start the authored clip once per action transition.
local function play_sheathe_clip(actor, action_slot)
  local clip = (action_slot == 3) and 9 or 3
  local bank, actual = start_hunter_clip(actor, clip, 0.0)
  sheathe_state[actor] = {
    key = 65536 + action_slot,
    playing = bank ~= nil,
    slot = clip,
    bank = bank,
    actual = actual,
    packed = bank and ((bank << 8) | actual) or nil,
    started_frame = f32(actor + ACTOR_FRAME) or 0.0,
  }
  if bank then
    rm.log('info', string.format(
      'accel-axe-official: %s sheathe clip started actor=%08x slot=%d bank=%d actual=%s',
      action_slot == 3 and 'moving' or 'ordinary', actor, clip, bank,
      tostring(actual)))
  else
    log_once('sheathefail:' .. tostring(actor) .. ':' .. tostring(action_slot),
      string.format(
        'accel-axe-official: sheathe clip failed actor=%08x slot=%d', actor, clip))
  end
  return bank, actual
end

local function ensure_sheathe(actor, group, slot)
  if not (group == 1 and (slot == 2 or slot == 3)) then
    sheathe_state[actor] = nil
    return
  end
  local key = group * 65536 + slot
  local clip = (slot == 3) and 9 or 3
  local state = sheathe_state[actor]
  local seen = u16(actor + 1204) or 0
  local frame = f32(actor + ACTOR_FRAME) or 0.0
  local info = hunter_maps[actor]
  local mapped_slot = (slot == 3) and info and info.moving
    or info and info.sheathe
  if info and (seen >> 8) == info.bank and (seen & 0xff) == mapped_slot then
    if not (state and state.key == key and state.playing
        and state.packed == seen) then
      sheathe_state[actor] = {
        key = key,
        playing = true,
        slot = clip,
        bank = info.bank,
        actual = mapped_slot,
        packed = seen,
        started_frame = frame,
        remapped = true,
      }
    end
    sheathe_state[actor].remapped = true
    return
  end
  if state and state.key == key and state.playing
      and (state.packed == seen
        or frame <= (state.started_frame or 0.0) + 3.0) then
    return
  end
  play_sheathe_clip(actor, slot)
end

local function on_part_update(call)
  local part = rm.call_arg(call, 0)
  local actor = rm.call_arg(call, 1)
  if not part or not actor or part == 0 or actor == 0 then return end
  if rm.guest_read_u32(part + PART_ACTOR) ~= actor then return end
  local primary = rm.guest_read_u32(actor + ACTOR_PRIMARY)
  local secondary = rm.guest_read_u32(actor + ACTOR_SECONDARY)
  if part ~= primary and part ~= secondary then return end
  local path = model_path(part)
  if not path:find("accel_axe", 1, true) then return end
  -- Bind/prepare the XR idle bank even during attacks, so the native
  -- request hook can redirect GU's first free-motion request of a recovery
  -- without waiting for a Lua fallback to run.
  ensure_hunter_map(actor)

  local act = u16(actor + ACTOR_ACTION) or 0
  local act_no = u16(actor + ACTOR_ACTION_NO) or 0
  local frame = f32(actor + ACTOR_FRAME) or 0.0
  local flags = u8(actor + ACTOR_DRAWN) or 0
  local drawn = actor_pose_drawn(flags, actor)
  local move = nil
  if act == 0x10 and act_no >= 0x8000 then move = act_no - 0x8000 end
  local previous = previous_action[actor]
  local left_start = combo3_left[actor] or false
  if move == 2 or move == 29 then
    local same_series = previous and previous.group == 0x10
      and (previous.move == 2 or previous.move == 29)
    if not same_series then
      if previous and previous.group == 0x10
          and (previous.move == 1 or previous.move == 102 or previous.move == 103) then
        -- X2 f99+ enters X3 with the weapon already caught in the left hand.
        left_start = move == 2 and previous.frame >= 99.0
      elseif previous and previous.group == 0x10
          and (previous.move == 5 or previous.move == 123 or previous.move == 124)
          and move == 2 then
        -- X3 queued from A2 starts from the left hand.
        left_start = true
      else
        left_start = false
      end
    end
  else
    left_start = false
  end
  combo3_left[actor] = left_start
  local female = hunter_is_female(actor)
  local socket = choose_socket(act, act_no, frame, drawn, move, left_start, female)
  apply_socket(part, actor, socket)
  local hatch_slot = update_hatch(part, act, act_no, move, frame, drawn)
  ensure_part_clip(part, actor, hatch_slot)
  ensure_draw(actor, act, act_no)
  ensure_sheathe(actor, act, act_no)
  ensure_drawn_locomotion(actor, act, act_no, drawn)
  log_once("attached:" .. tostring(actor), string.format(
    "accel-axe-official: weapon attachment active actor=%08x part=%08x model=%s",
    actor, part, path))

  local joint_key = "joint:" .. tostring(actor)
  if logged[joint_key] ~= socket.joint then
    logged[joint_key] = socket.joint
    rm.log('info', string.format(
      "accel-axe-official: socket actor=%08x action=%04x:%04x move=%s frame=%.1f drawn=%s -> joint %d",
      actor, act, act_no, tostring(move or "-"), frame,
      tostring(drawn), socket.joint))
  end
  previous_action[actor] = { group = act, move = move, frame = frame }
end

local address = base + 0x3078b8
local handle, err = rm.hook(address, rm.AFTER, 0, on_part_update)
if not handle then
  rm.log('error', string.format(
    'accel-axe-official: weapon part hook failed at %08x: %s', address, tostring(err)))
else
  rm.log('info', string.format(
    'accel-axe-official: weapon part hook installed at %08x', address))
end
