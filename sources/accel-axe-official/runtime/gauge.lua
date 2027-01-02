-- Fuel / Accel / Full Accel gauge for the official Runtime Mods port.
--
-- This file uses only official 1.0-preview Lua APIs:
--   * rm.register_controller_v1(update, hud, nil) for the host-frame update
--     and the foreground custom HUD callback used by the energy gauge
--   * rm.hook("game.hit", rm.BEFORE) for the owner-qualified contact stage
--   * rm.hook("game.hit.damage", rm.BEFORE) + rm.hit_context for local damage
--   * rm.hook(base+0x2ab670, rm.AROUND) to veto denied custom actions before
--     the official content controller enters them
--   * GU's native game-logical button banks (actor+5116/5124) for
--     X/A/B/Y/R/ZL/ZR: the same mapped buttons base GU weapons use, before
--     weapon-specific chord filtering (which would eat our custom X+A/R+X+A)
--   * GU's special-attack bits (virtual 0x1000 plus the game's configured
--     Select/Minus or Plus special-attack mask) for the Full Accel toggle
--   * filtered ZL + ZR for the sole special-charge entry; Y may be
--     pre-held for reverse mode
--   * a dedicated roll pre-input store for recovery derivations
--   * rm.hook(base+0x64571c, rm.AFTER) reads the stock sharpness HUD origin so
--     the foreground gauge follows the native HUD position; no native HUD
--     sprites or groups are created, cloned, or moved
--   * native_fx.lua, which uses the game resource manager for this mod's
--     bundled effect\xr_ax\particles PEL, the official particle-unit calls,
--     and rm.hook(base+0x32a104, rm.BEFORE) for safe release tracking
--   * rm.guest_* for the local hunter/part/action fields
--   * optional rm.shared_get('counter-support-rm.helpers'): the official
--     host shared store lets counter-support-rm publish its helper actors.
--     Only this optional binary roster extends the gauge to additional
--     per-actor states; without the key the original local-player-only path
--     is unchanged.  Helper passes do not drive FX, sound or the HUD; those
--     stay owned by the primary local-player state.
--
-- The gauge maintains fuel 0..100, accel 0..100, the port's overheat loan
-- extension, Full Accel state, hit recovery and per-action fuel costs.
-- Stock content actions start through the official
-- content controller; the action-change veto only denies an entry the gauge
-- rule rejects (fuel/overheat/Accel readiness), it never starts actions.

local base = (rm.game_base and rm.game_base()) or 0x200000

local HUD_LAYOUT = nil
do
  local ok, mod = pcall(function()
    return assert(load(rm.asset_read('hud_layout.lua')))()
  end)
  if ok and type(mod) == 'table' then
    HUD_LAYOUT = mod
  else
    rm.log('info', 'accel-axe-gauge: HUD layout module unavailable: '
      .. tostring(mod))
  end
end

local fx = nil
do
  local ok, mod = pcall(function()
    return assert(load(rm.asset_read('native_fx.lua')))()
  end)
  if ok and type(mod) == 'table' then
    fx = mod
  else
    rm.log('info', 'accel-axe-gauge: native FX module unavailable: ' .. tostring(mod))
  end
end

local sfx = nil
do
  local ok, mod = pcall(function()
    return assert(load(rm.asset_read('sound_fx.lua')))()
  end)
  if ok and type(mod) == 'table' then
    sfx = mod
    rawset(_G, 'ACCEL_AXE_SFX', mod)
  else
    rm.log('info', 'accel-axe-gauge: sound FX module unavailable: ' .. tostring(mod))
  end
end

local ACTOR_ACTION = 0x2506
local ACTOR_ACTION_NO = 0x250a
local ACTOR_PRIMARY = 9120
local ACTOR_FRAME = 1280
local ACTOR_DRAWN = 10057
local ACTOR_MOTION_RATE = 5296
local MANAGER = 0x1885b58
local LOCAL_HUNTER = 0x276278

local FUEL_MAX = 100.0
local ACCEL_MAX = 100.0
-- Air Dash Slash may repeat up to two times per airborne period
-- (XR mDashFallAtkMaxActNum=2).  The XR 1451 clip has 77 frames and content
-- move 26/110 uses end=76, so the official content branch covers 54..75.
-- Remember an earlier R and replay its filtered edge from frame 54; GU can
-- skip a fractional frame, and the active hit frames have finished by
-- frame 36.  After the second use, R is consumed and ignored until landing;
-- it must never fall back to Jet Jump.
local AIR_R_REPLAY_FROM = 54.0
local AIR_R_BRANCH_FROM = 54.0
local AIR_R_BRANCH_END = 76.0
-- Move 115 is the 1409 hover stage of the burst dive.  The stock content
-- schema cannot use next for an air-to-air edge, so its 17..21 window is an
-- internal R branch and the dispatch hook feeds that edge one frame before
-- the 1.45x playback can cross the clip-completion test.
local BURST_HOVER_MOVE = 115
local BURST_HOVER_BRANCH_FROM = 17.0
local BURST_HOVER_BRANCH_END = 22.0

local FUEL_REGEN = 2.0 / 60.0
local ACCEL_DECAY_NORMAL = 0.8 / 60.0
local ACCEL_HOLD_FRAMES = 20.0 * 60.0
local FA_DECAY_PAUSE_FRAMES = 6.0 * 60.0
-- Mod-specific resource extensions.  These are not part of the MIT
-- upstream game data; their timers and thresholds are original to this port.
local OVERHEAT_FRAMES = 12.0 * 60.0
local OVERHEAT_CLEAR_FUEL = 35.0
local OVERHEAT_FADE_FRAMES = 24.0
local OVERBURN_FRAMES = 6.0 * 60.0

-- Attack fuel costs, taken from the MIT upstream action costs.
local ACTION_COST = {
  [4] = 10.0,    -- Burst Combo A1
  [21] = 10.0,   -- sheathed X+A enters Draw Burst
  [5] = 20.0,    -- Rising Slash A2
  [123] = 20.0,  -- A1 hold-A -> A2, soft blend 4
  [124] = 20.0,  -- A1 hold-A -> A2, soft blend 8
  [116] = 20.0,  -- A2, Dash Charge stage 1
  [117] = 20.0,  -- A2, Dash Charge stage 2
  [118] = 20.0,  -- A2, Dash Charge stage 3
  [10] = 20.0,   -- Spinning Combo
  [60] = 30.0,   -- neutral charge entry
  [64] = 30.0,   -- X2 charge entry
  [65] = 30.0,   -- accelerated A2 charge entry
  [108] = 30.0,  -- soft normal-charge entry
  [111] = 10.0,  -- special-charge A1 branch
  [66] = 24.0,   -- mod-specific special-charge entry
}

-- Per-hit fuel/Accel recovery profile by content move id.
local HIT_FUEL = {
  [0] = 25.0, [100] = 25.0,
  [1] = 15.0, [102] = 15.0, [103] = 15.0,
  [2] = 40.0, [29] = 40.0, [67] = 40.0, [121] = 40.0, [122] = 40.0,
  [4] = 5.0 / 3.0, [101] = 5.0 / 3.0, [111] = 5.0 / 3.0,
  [5] = 5.0, [116] = 5.0, [117] = 5.0, [118] = 5.0, [123] = 5.0, [124] = 5.0,
  [75] = 30.0, [79] = 30.0, [105] = 30.0, [106] = 30.0,
  [10] = 5.0 / 6.0, [74] = 5.0 / 6.0,
  [62] = 10.0 / 3.0,
  [68] = 10.0 / 15.0,
  [30] = 45.0, [31] = 45.0,
  [51] = 10.0 / 6.0, [52] = 10.0 / 6.0, [115] = 10.0 / 6.0,
  [26] = 1.0, [110] = 1.0, [27] = 1.0, [119] = 1.0,
}
local HIT_ACCEL = {
  [4] = 10.0 / 3.0,
  [101] = 10.0 / 3.0,
  [111] = 10.0 / 3.0,
  [5] = 5.0, [116] = 5.0, [117] = 5.0, [118] = 5.0, [123] = 5.0, [124] = 5.0,
  [10] = 5.0, [74] = 5.0,
  [26] = 2.5, [110] = 2.5, [27] = 2.5, [119] = 2.5,
  [51] = 5.0, [52] = 5.0, [115] = 5.0,
  [62] = 10.0,
  [68] = 2.0,
  [111] = 10.0 / 3.0,
  [101] = 10.0 / 3.0,
}

-- Mobility fuel costs.  Mobility fuel never loans: it is denied during overheat, free in
-- Full Accel, and otherwise needs the full cost in the tank.  Ground/air dash
-- slashes pay the normal attack fuel cost (loan allowed).
local MOBILITY_COST = {
  [13] = 4.0,  -- Back Avoid (1421)
  [14] = 4.0,  -- Jet Jump (1021)
  [70] = 4.0,  -- Jet Dash start (1025)
  [73] = 4.0,  -- Charged Dash start (1028)
  [109] = 4.0, -- Charged Dash Start mobility cost (blend is in content.json)
  [80] = 4.0,  -- Draw Jet Dash (1442 -> 1025@8)
  [76] = 4.0,  -- Dash Pivot (1412)
  [120] = 4.0, -- repeated Continuous Pivot (alternate content ID)
  [77] = 4.0,  -- Charged Pivot windup (1028)
  [44] = 4.0,  -- Jet Jump windup, tier 1 air variant
  [45] = 4.0,  -- Jet Jump windup, tier 2 air variant
  [46] = 4.0,  -- Jet Jump windup, tier 3 air variant
  [47] = 4.0,  -- Jet Jump windup, tier 4 air variant
}
-- Input and derivation windows.
local HOLD_FRAMES = 8.0
local BUFFER_TTL = 22.0
local X2_FAMILY = { [1] = true, [102] = true, [103] = true }
local X3_FAMILY = { [2] = true, [29] = true, [67] = true }
-- Draw attacks are two authored clips in one action: 1440/1441/1442 open
-- the draw, then the stock `next` edge continues on 1401/1404/1025 from the
-- clip's authored hand-off frame.  The phase IDs keep the real higher action
-- IDs for hit/audio/FX selection but share the normal action's input rules.
local PHASE_BASE = {
  [3] = 0, [21] = 4, [80] = 70,
  [100] = 0, [101] = 4, [104] = 70,
  [116] = 5, [117] = 5, [118] = 5,
  [123] = 5, [124] = 5,
  [119] = 27, [120] = 76,
  [121] = 67, [122] = 67,
}
local function logic_move_of(move)
  return PHASE_BASE[move] or move
end
local DASH_SLASH_FAMILY = {
  [75] = true, [79] = true, [105] = true, [106] = true,
}
-- Protection windows restored from the host-port controller data.  The
-- official RM content schema has no invuln/super_armor fields, so the same
-- timers are written through GU's scene-frame clocks here.
local PROTECT = {}
do
PROTECT.INVULN = 11072
PROTECT.PUSH = 5292
PROTECT.SUPER_ARMOR = 10288
PROTECT.EVADE_STEP = 10.0
PROTECT.EVADE_STEP2 = 20.0
-- Entry invulnerability and body-push protection.  Full Accel is fixed at
-- 30 frames and does not read Evasion; Spinning Burst only ignores pushes.
PROTECT.ENTRY = {
  [10] = { base = 18.0, push = 72.0 }, -- Hyper Dash Slash (1414)
  [74] = { base = 18.0, push = 72.0 }, -- Hyper Dash Slash, dash entry
  [13] = { base = 28.0, push = 37.0 }, -- Back Avoid (1421)
  [14] = { base = 18.0, push = 18.0 }, -- Jet Jump (1021)
  [44] = { base = 18.0, push = 18.0 },
  [45] = { base = 18.0, push = 18.0 },
  [46] = { base = 18.0, push = 18.0 },
  [47] = { base = 18.0, push = 18.0 },
  [18] = { base = 30.0, push = 0.0, fixed = true }, -- Full Accel (1422)
  [26] = { base = 18.0, push = 22.0 }, -- Air Dash Slash (1451)
  [110] = { base = 18.0, push = 22.0 },
  [27] = { base = 18.0, push = 22.0 }, -- Ground Dash Slash (1453)
  [119] = { base = 18.0, push = 22.0 },
  [115] = { base = 18.0, push = 0.0 }, -- Burst Fall loop entry (1409)
  [68] = { base = 0.0, push = 145.0 }, -- Spinning Burst (1452)
  [76] = { base = 18.0, push = 25.0 }, -- Dash Pivot (1412)
  [77] = { base = 18.0, push = 25.0 }, -- Charged Pivot windup (1028)
  [120] = { base = 18.0, push = 25.0 }, -- repeated Dash Pivot
}
-- Normal super-armor grant at a genuine action entry.  70/95/32 are the
-- guard-port action-entry values; 16 is the first tick of a sustained action.
-- Phase hand-offs intentionally keep the preceding action's timer instead of
-- refreshing entry protection.
PROTECT.ARMOR_START = {
  [0] = 70, [1] = 70, [3] = 70, [4] = 70, [20] = 70,
  [21] = 70, [28] = 70, [75] = 70, [79] = 70, [105] = 70,
  [106] = 70, [107] = 70, [111] = 70,
  [2] = 95, [29] = 95, [67] = 95, [121] = 95, [122] = 95,
  [14] = 32, [44] = 32, [45] = 32, [46] = 32, [47] = 32,
  -- Sustained actions: entry 16, then refreshed to 8 on every host tick.
  [5] = 16, [116] = 16, [117] = 16, [118] = 16,
  [123] = 16, [124] = 16,
  [10] = 16, [74] = 16, [18] = 16,
  [26] = 16, [110] = 16, [27] = 16, [119] = 16,
  [30] = 16, [52] = 16,
  [60] = 16, [64] = 16, [65] = 16, [66] = 16, [108] = 16,
  [62] = 16, [68] = 16,
  [70] = 16, [71] = 16, [73] = 16, [109] = 16,
  [80] = 16, [81] = 16, [76] = 16, [77] = 16, [120] = 16,
  [115] = 16,
}
-- Actions that refresh normal super armor for their whole duration.  The
-- phase/loop IDs cover the same upstream action and only refresh 8 frames.
PROTECT.ARMOR_SUSTAIN = {
  [5] = true, [116] = true, [117] = true, [118] = true,
  [123] = true, [124] = true,
  [10] = true, [74] = true, [18] = true,
  [26] = true, [110] = true, [27] = true, [119] = true,
  [30] = true, [52] = true,
  [60] = true, [61] = true, [64] = true, [65] = true,
  [66] = true, [108] = true, [112] = true, [113] = true,
  [114] = true, [125] = true, [126] = true,
  [62] = true, [68] = true,
  [70] = true, [71] = true, [73] = true, [80] = true,
  [81] = true, [104] = true, [109] = true,
  [76] = true, [77] = true, [78] = true, [120] = true,
  [115] = true, [51] = true,
}
PROTECT.BACK_AVOID_ARMOR_FROM = 24.0
-- Strong armor: damage divisor is active only after the invulnerability
-- clock expires, and only for attacks GU considers guardable.
PROTECT.STRONG_ARMOR = {
  [10] = { from = 18.0, to = 88.0, divisor = 2 },
  [74] = { from = 18.0, to = 88.0, divisor = 2 },
  [52] = { from = 0.0, to = 20.0, divisor = 2 },
  [62] = { from = 0.0, to = 165.0, divisor = 5 },
  [68] = { from = 0.0, to = 145.0, divisor = 5 },
}
end
-- Content moves that own the native airborne state (GU 4:14 falling and its
-- landing actions).  The airborne dispatch guard below matches these.
local AIR_MOVES = {
  [15] = true,  -- base 1022
  [26] = true,  -- 1451 air dash slash
  [110] = true, -- second 1451 air dash slash (repeat R)
  [30] = true,  -- 1407 air slash
  [115] = true, -- 1409 air burst hover
  [51] = true,  -- 1410 air burst dive
  [40] = true,  -- 1022, tier 1
  [41] = true,  -- 1022, tier 2
  [42] = true,  -- 1022, tier 3
  [43] = true,  -- 1022, tier 4
}
-- Old Edition-2 air charge: an in-flight Dash Charge may be carried into
-- these airborne attacks (stage MV 1.05/1.18/1.32, blue FX).  The stage is
-- kept through jump/air moves and cleared when a landing action starts.
local AIR_ATTACKS = {
  [26] = true,  -- Air Dash Slash
  [110] = true, -- second Air Dash Slash
  [30] = true,  -- Air Slash
  [115] = true, -- Air Burst Hover
  [51] = true,  -- Air Burst Dive
  [52] = true,  -- Air Burst Land
}
local AIR_CHARGE_KEEP = {
  [14] = true, [15] = true, [44] = true, [45] = true, [46] = true, [47] = true,
  [40] = true, [41] = true, [42] = true, [43] = true,
  [26] = true, [30] = true, [115] = true, [51] = true, [52] = true,
  [110] = true,
}
-- Old round-70 rule: Accel decay is paused while the Jet Jump (windup and air
-- moves) runs, so the selected height tier cannot fall during the rise.
local JETJUMP_ACCEL_PAUSE = {
  [14] = true, [44] = true, [45] = true, [46] = true, [47] = true,
  [15] = true, [40] = true, [41] = true, [42] = true, [43] = true,
  [16] = true,
}
-- Fuel regen pauses only while charging or in the two dash
-- loops.  Accel decay pauses for dash starts/loops/pivots, charge actions,
-- and the whole Jet Jump action; it does NOT pause for the brake.
local FUEL_PAUSE_ACTIONS = {
  [71] = true, [81] = true,
}
local ACCEL_PAUSE_ACTIONS = {
  [70] = true, [71] = true, [73] = true, [81] = true,
  [109] = true, [80] = true, [104] = true,
  [76] = true, [77] = true, [78] = true,
}
-- Content `rate` values that the gauge must keep when it re-applies the
-- motion rate every frame for Full Accel.  Charge startup/loop rates are
-- handled by the charging branch below, so they are not listed here.
local CONTENT_RATE = {
  [115] = 1.45, -- 1409 hover at 145%, matching the source hover startup
  [51] = 0.25,  -- 1410 dive at 25%: 3 source-cadence hits across the short clip
  [122] = 1.20, -- A2-queued left-hand X3 uses action speed 1.2
  [123] = 1.20, -- A1 hold-A -> A2 uses action speed 1.2
  [124] = 1.20, -- A1 hold-A -> A2 uses action speed 1.2
  [71] = 0.85,  -- 1026 normal Jet Dash loop
  [81] = 1.20,  -- 1026 charged Jet Dash loop
  [77] = 1.10,  -- charged pivot windup (1028 rate 110)
  [78] = 1.10,  -- charged pivot body (1412@12 rate 110)
}
-- Mod-specific Dash Charge (A held inside the 1026 loop):
--   fuel drain 4/s (Focus 6/s), capped at 12 total;
--   stage thresholds 4/8/12 fuel spent;
--   A release (A2) MV 100/140/230/340%, X release (spin 1414) MV
--   100/126/158/232%.
local DASH_CHARGE_A2_MULT = { 100, 140, 230, 340 }
local DASH_CHARGE_SPIN_MULT = { 100, 126, 158, 232 }
-- Ground dash slash entry cost (attack fuel; loan allowed).
ACTION_COST[27] = 10.0  -- ground dash slash (1453)
ACTION_COST[119] = 10.0 -- second consecutive ground dash slash (alternate ID)
ACTION_COST[26] = 10.0  -- air dash slash (1451)
ACTION_COST[110] = 10.0 -- second air dash slash in the same airtime
ACTION_COST[115] = 30.0 -- air burst entry (1409 hover); dive 51 is automatic
ACTION_COST[74] = 20.0  -- hyper dash slash (1414 dash profile)

-- Charge state machine.  The stock content chain is
-- 60/64/108 -> 61 -> 113 -> 62 for standard charge,
-- 65 -> 125 -> 126 -> 62 for accelerated charge, and
-- 66 -> 112 -> 114 -> 62 for the port's special charge.
-- for special charge.  The second loop segment gives the stock controller the
-- same wall-clock charge window the old time-based loop had: the charge timer
-- advances at 1.2x (normal) or 0.7x (special), stages at 20/44/70 logical
-- frames, and Full Accel scales the rate.
local CHARGE_STAGE_1 = 15.0
local CHARGE_STAGE_2 = 30.0
local CHARGE_FULL = 60.0
local NORMAL_CHARGE_SPEED = 0.8
local SPECIAL_CHARGE_SPEED = 0.75
local CHARGE_RELEASE_MULT = { [0] = 100, [1] = 108, [2] = 116, [3] = 130 }
local SPECIAL_DEPLETED_MULT = 60
local SPECIAL_Y_MULT = 78
local SPECIAL_FUEL_RATE = { [1] = 4.0 / 60.0, [2] = 8.0 / 60.0, [3] = 12.0 / 60.0 }
local SPECIAL_ACCEL_RATE = { [1] = 3.0 / 60.0, [2] = 6.0 / 60.0, [3] = 10.0 / 60.0 }
local NORMAL_CHARGE_START = {
  [60] = true, [64] = true, [65] = true, [108] = true,
}
local NORMAL_CHARGE_LOOP = {
  [61] = true, [113] = true, [125] = true, [126] = true,
}
local SPECIAL_CHARGE_LOOP = { [112] = true, [114] = true }
local CHARGE_MOVES = {
  [60] = true, [64] = true, [65] = true, [66] = true, [108] = true,
  [61] = true, [113] = true, [112] = true, [114] = true,
  [125] = true, [126] = true,
}

local logged = {}
local frame_counter = 0
local function log_once(key, message)
  if not logged[key] then
    logged[key] = true
    rm.log('info', message)
  end
end

local function clamp(value, low, high)
  if value < low then return low end
  if value > high then return high end
  return value
end

local function read_u8(addr)
  local bytes = rm.guest_read_bytes(addr, 1)
  if not bytes or #bytes < 1 then return 0 end
  return bytes:byte(1)
end

local function read_u16(addr)
  local bytes = rm.guest_read_bytes(addr, 2)
  if not bytes or #bytes < 2 then return 0 end
  return string.unpack('<I2', bytes)
end

local function read_i16(addr)
  local value = read_u16(addr)
  if value >= 0x8000 then value = value - 0x10000 end
  return value
end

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

local function read_f32(addr)
  local bytes = rm.guest_read_bytes(addr, 4)
  if not bytes or #bytes < 4 then return 0.0 end
  return (string.unpack('<f', bytes))
end

-- Extend a GU scene-frame clock without shortening an existing effect.
do
local function grant_frame_timer(actor, offset, frames)
  if frames <= 0.0 then return end
  local current = read_f32(actor + offset) or 0.0
  if current ~= current then current = 0.0 end
  if frames > current then
    rm.guest_write_bytes(actor + offset, string.pack('<f', frames))
  end
end

-- Effective GU Evasion level, including conditional skill bonuses.  The
-- returned value is the level itself; the frame bonus is added by the
-- protection caller so Full Accel can stay fixed at 30 frames.
local function effective_evasion_level(actor)
  if not rm.guest_call or read_u32(actor + 5060) == 0 then return 0 end
  local ok, value = pcall(rm.guest_call, base + 0x2a69dc, actor)
  if not ok or type(value) ~= 'number' then
    log_once('evasion-query-failed:' .. tostring(actor),
      'accel-axe-gauge: Evasion query failed; using level 0 for protection')
    return 0
  end
  return math.floor(value)
end

-- Restore the port's real entry protection: invulnerability, body-push
-- ignore, and normal entry super armor.  Evasion only extends the explicit
-- base i-frames, never the push timer or strong-armor windows.
local function apply_entry_protection(g, move)
  local spec = PROTECT.ENTRY[move]
  local invuln = 0.0
  local push = 0.0
  local evasion_text = 'n/a'
  if spec then
    push = spec.push or 0.0
    if spec.base and spec.base > 0.0 then
      if spec.fixed then
        invuln = spec.base
        evasion_text = 'fixed'
      else
        local eva = effective_evasion_level(g.actor)
        local bonus = 0.0
        if eva >= 2 then
          bonus = PROTECT.EVADE_STEP2
        elseif eva == 1 then
          bonus = PROTECT.EVADE_STEP
        end
        invuln = spec.base + bonus
        evasion_text = tostring(eva)
      end
      grant_frame_timer(g.actor, PROTECT.INVULN, invuln)
    end
    if push > 0.0 then
      grant_frame_timer(g.actor, PROTECT.PUSH, push)
    end
  end
  local armor = PROTECT.ARMOR_START[move] or 0
  if armor > 0 then
    grant_frame_timer(g.actor, PROTECT.SUPER_ARMOR, armor)
  end
  if spec or armor > 0 then
    rm.log('info', string.format(
      'accel-axe-gauge: PROTECT ENTRY move=%d evasion=%s invuln_base=%.0f invuln=%.0f push=%.0f armor=%d',
      move, evasion_text,
      spec and spec.base or 0.0, invuln, push, armor))
  end
end

-- Sustained normal super armor.  A real action entry gets 16 frames from
-- apply_entry_protection(); every following tick refreshes 8 frames, exactly
-- like the host controller's per-tick grant.  Back Avoid starts its normal
-- armor at frame 24.
local function refresh_sustained_armor(g, move, actor, frame)
  if PROTECT.ARMOR_SUSTAIN[move] then
    grant_frame_timer(actor, PROTECT.SUPER_ARMOR, 8.0)
  end
  if move == 13 and frame >= PROTECT.BACK_AVOID_ARMOR_FROM then
    grant_frame_timer(actor, PROTECT.SUPER_ARMOR, 8.0)
    if not g.backavoid_armor_logged then
      g.backavoid_armor_logged = true
      rm.log('info', string.format(
        'accel-axe-gauge: PROTECT ARMOR REFRESH move=13 from_frame=%.0f',
        PROTECT.BACK_AVOID_ARMOR_FROM))
    end
  end
end
PROTECT.apply_entry = apply_entry_protection
PROTECT.refresh_armor = refresh_sustained_armor
end

local function read_cstring(addr, limit)
  local bytes = rm.guest_read_bytes(addr, limit or 64)
  if not bytes then return '' end
  return bytes:match('^[^%z]*') or ''
end

local function model_path(model)
  if model == 0 then return '' end
  local resource = read_u32(model + 0xf0)
  if resource == 0 then return '' end
  return read_cstring(resource + 0x08, 96)
end

local function find_local_actor()
  local manager = read_u32(base + MANAGER)
  if manager == 0 then return 0 end
  local actor = rm.guest_call(base + LOCAL_HUNTER, manager)
  if type(actor) ~= 'number' or actor == 0 then return 0 end
  return actor
end

local function is_accel_actor(actor)
  local part = read_u32(actor + ACTOR_PRIMARY)
  if part == 0 then return false end
  return model_path(part):find('accel_axe', 1, true) ~= nil
end

-- Focus (集中) is skill ids 152/266/284/293 in GU's skill-query function
-- (base+0x2864c4, actor, id).  Slow is 153.  This is a read-only guest
-- function call through the official rm.guest_call interface; a query
-- failure leaves the skill as Normal.
local CHARGE_FOCUS_IDS = { 152, 266, 284, 293 }
local function detect_charge_skill(actor)
  if not rm.guest_call then return 0 end
  local function has(id)
    local ok, result = pcall(rm.guest_call, base + 0x2864c4, actor, id)
    return ok and type(result) == 'number' and result ~= 0
  end
  for _, id in ipairs(CHARGE_FOCUS_IDS) do
    if has(id) then return 1 end
  end
  if has(153) then return 2 end
  return 0
end

local function new_state(actor)
  return {
    actor = actor,
    active = false,
    fuel = FUEL_MAX,
    accel = 0.0,
    full_accel = false,
    accel_decay_hold = 0.0,
    fa_decay_pause = 0.0,
    overheat = 0.0,
    overheat_fade = 0.0,
    overburn = 0.0,
    hit_fuel = 0.0,
    hit_accel = 0.0,
    move = nil,
    key = nil,
    drawn = false,
    group = 0,
    action_no = 0,
    frame = 0.0,
    anim_ticks = 0.0,
    gate_log_key = nil,
    gate_log_frame = -100000,
    fa_toggle_grace = 0.0,
    suppress_fa = 0.0,
    -- Charge state (normal and special share the stage machine).
    charge_active = false,
    charge_special = false,
    charge_stage = 0,
    charge_loop_timer = 0.0,
    charge_full_ready = false,
    charge_primed_spin = false,
    charge_zr_hold = 0.0,
    charge_zr_convert = false,
    charge_y_drained = false,
    charge_accel_depleted = false,
    charge_hatch_opened = false,
    charge_vfx_open = false,
    charge_skill = (actor ~= 0) and detect_charge_skill(actor) or 0,
    charge_auto_release = false,
    charge_carried_dash_bonus = 0,
    special_charge_reverse_y = false,
    special_charge_rearm_lock = false,
    action_release_stage = 0,
    release_stage_pending = nil,
    attack_mult_pct = 100,
    x_hold = 0.0,
    a_hold = 0.0,
    xa_hold = 0.0,
    a1_charge_credit = false,
    buf_cmd = 'none',
    buf_ttl = 0.0,
    a2_x3_queued = false,
    stick_tap_ttl = 0.0,
    stick_double_ttl = 0.0,
    stick_tap_angle = 0,
    stick_prev_active = false,
    flick_phase = 1,
    flick_first_dir = 0,
    flick_first_peak = 0,
    flick_elapsed = 0.0,
    jet_dash_charged = false,
    jet_dash_stick_idle = 0.0,
    jet_dash_loop_time = 0.0,
    dash_age = 0.0,
    dash_turn_remainder = 0.0,
    r_pivot_armed = false,
    r_pivot_hold = 0.0,
    dash_charge_active = false,
    preserve_dash_charge = false,
    dash_charge_timer = 0.0,
    dash_charge_fuel_spent = 0.0,
    dash_charge_stage = 0,
    dash_charge_opened = false,
    dash_release_mult = nil,
    dash_release_blue = false,
    dash_attack_bonus_pct = nil,
    auto_charge_armed = false,
    auto_charge_pending = false,
    a1_back_avoid_queued = false,
    air_a_buffer = false,
    ground_dash_chain = 0,
    burst_fall_dash_buf = 0,
    r_released_since_entry = false,
    pivot_r_hold = 0.0,
    pivot_dc_queued = 0,
    rate_override = nil,
    air_dash_count = 0,
    -- A plain R pressed during move 26/110 is replayed through the filtered
    -- GU input once its content branch opens at frame 54.
    air_r_buffer = false,
    air_r_launch_frame = -1,
    -- Two Air Dash Slash uses arm this lockout until a landing/non-air
    -- action.  It makes R (including R+B) inert instead of falling back to
    -- Jet Jump after the XR repeat limit is reached.
    air_dash_limit_lockout = false,
    -- Aerial X / A / R+X while GU reports a drawn ledge fall (4:14 or 4:23,
    -- actor+9477 == 2).  The next dispatch exposes only the matching content
    -- root button to the stock controller.
    ledge_air_attack = nil,
    -- Air Dash Slash turns once on entry, toward the live stick, and
    -- does not track the stick again until the next action starts.
    air_dash_turn_pending = false,
    air_dash_vel_y = 0.0,
    air_dash_motion_segment = -1,
    -- After the 1451 content clip hands the hunter back to GU's native fall,
    -- R/A remains accepted until landing.  This flag is only set for that
    -- exact native falling hand-off, never for a grounded state.
    air_dash_fall_followthrough = false,
    backavoid_armor_logged = false,
    uppercut_charge = false,
    uppercut_burst = false,
    air_slash_hit = false,
    air_charge_stage = 0,
    air_charge_bonus_pct = 0,
    dash_fall_mount_val = 48,
    air_prev_vy = 0.0,
    air_vy = 0.0,
    air_inherit_vy = nil,
    air_inherit_pending = false,
    roll_clip_pending = nil,
    roll_clip_frame = 0.0,
    -- Roll pre-input: kept separately from the short ordinary command
    -- buffer so it survives the whole native roll and resolves on recovery.
    roll_active = false,
    roll_grace = 0.0,
    roll_cmd = 'none',
    roll_pending_a = false,
    roll_a_hold = 0.0,
    roll_a_released = false,
    roll_dash = nil,
    sheathed_no_stick = 0.0,
    sheathed_r_hold = 0.0,
    draw_chord_pending = nil,
    draw_chord_ttl = 0.0,
    se_mask = 0,
    native_sound_clip = nil,
    native_se_mask = 0,
    allow_sheathe = false,
  }
end

local state = new_state(0)
-- Helper integration lives in one table: keeping these values out of the
-- already nearly full 200-local main chunk is required by Lua 5.4.
ACCEL_HELPER = ACCEL_HELPER or {}
local hx = ACCEL_HELPER
hx.primary_state = state
hx.helper_states = hx.helper_states or {}
hx.helper_roster = hx.helper_roster or {}
hx.helper_roster_at = hx.helper_roster_at or -100000
hx.helper_roster_sig = hx.helper_roster_sig or ''
hx.HELPER_KEY = 'counter-support-rm.helpers'
hx.HELPER_POLL_FRAMES = 30
hx.HELPER_MAX = 3
local SPLAYER = 0x1885b58
hx.SPLAYER_SLOTS = 0x1c
hx.QUEST_PTR = 0x188ad90
hx.ACTOR_MODE = 0x13c8

function hx.state_for_actor(actor)
  if state.active and state.actor == actor then return state end
  if hx.primary_state.active and hx.primary_state.actor == actor then return hx.primary_state end
  local st = hx.helper_states[actor]
  if st and st.active and st.actor == actor then return st end
  return nil
end

-- counter-support-rm publishes an optional helper roster through the official
-- host shared store.  Without that key (or with an invalid/stale roster) the
-- mod behaves exactly as before: only the primary local hunter has a state.
-- Binary protocol: a first 16-byte record whose first u32 is `count` (0..3),
-- followed by `count` 16-byte records {u32 actor,u32 slot,u32 weapon_or_style,
-- u32 flags}.  For compatibility a bare u32 count prefix followed by the same
-- records is also accepted.  count=0, a missing key, or a malformed value
-- disables helpers.
function hx.read_helper_roster(local_actor)
  local now = frame_counter
  if now - hx.helper_roster_at < hx.HELPER_POLL_FRAMES then return end
  hx.helper_roster_at = now
  local next_roster = {}
  local quest, raw = 0, nil
  local published = 0
  if local_actor ~= 0 then
    local qptr = read_u32(base + hx.QUEST_PTR)
    if qptr > 0x10000 and qptr < 0xeffff000 then
      quest = read_u32(qptr + 0xe0)
    end
    if quest ~= 0 and rm.shared_get then
      local ok, value = pcall(rm.shared_get, hx.HELPER_KEY)
      if ok and type(value) == 'string' and #value >= 16 and #value <= 4096 then
        raw = value
      end
    end
  end
  if raw then
    local count = string.unpack('<I4', raw, 1)
    local first_record = nil
    if count <= hx.HELPER_MAX then
      if #raw >= 16 * (count + 1) then
        first_record = 17
      elseif count > 0 and #raw >= 4 + 16 * count then
        first_record = 5
      end
    end
    if first_record then
      published = count
      local seen = {}
      for index = 1, count do
        local actor, slot, weapon_or_style, flags =
          string.unpack('<I4I4I4I4', raw, first_record + 16 * (index - 1))
        if slot >= 0 and slot <= 3 and actor ~= 0 and actor ~= local_actor
            and not seen[actor] then
          local sp = read_u32(base + SPLAYER)
          local slot_actor = sp ~= 0
            and read_u32(sp + hx.SPLAYER_SLOTS + 4 * slot) or 0
          if slot_actor == actor and read_u32(actor + hx.ACTOR_MODE) == 0 then
            seen[actor] = true
            next_roster[#next_roster + 1] = {
              actor = actor,
              slot = slot,
              weapon_or_style = weapon_or_style,
              flags = flags,
            }
          end
        end
      end
    else
      log_once('helper-bad-roster:' .. tostring(#raw) .. ':' .. tostring(count),
        string.format(
          'accel-axe-gauge: ignored malformed helper roster bytes=%d count=%d',
          #raw, count))
    end
  end
  local sig = string.format('q%d:p%d:n%d', quest, published, #next_roster)
  for _, entry in ipairs(next_roster) do
    sig = sig .. string.format(':%08x@%d', entry.actor, entry.slot)
  end
  if sig ~= hx.helper_roster_sig then
    local had = hx.helper_roster_sig ~= ''
    hx.helper_roster_sig = sig
    if had or #next_roster > 0 or published > 0 then
      rm.log('info', string.format(
        'accel-axe-gauge: helper roster quest=%d published=%d accepted=%d',
        quest, published, #next_roster))
    end
  end
  hx.helper_roster = next_roster
end

-- Optional reverse channel for the helper AI. Counter-support uses it to
-- withhold fuel-costly patterns before the tank can reach zero/overheat.
-- No other mod is required: without a reader this publishes nothing unless
-- counter-support-rm is actually loaded, and the standalone path is unchanged.
hx.ENERGY_KEY = 'accel-axe-official.helper-energy'
hx.energy_at = hx.energy_at or -1000
hx.energy_sig = hx.energy_sig or ''
function hx.publish_energy()
  if not rm.shared_set or not rm.mod_loaded then return end
  local ok_mod, loaded = pcall(rm.mod_loaded, 'counter-support-rm')
  if not ok_mod or not loaded then return end
  if frame_counter - hx.energy_at < 15 then return end
  hx.energy_at = frame_counter
  local entries = {}
  for actor, st in pairs(hx.helper_states) do
    if actor ~= 0 and st and st.active then
      entries[#entries + 1] = {
        actor = actor,
        fuel = st.fuel or 0.0,
        accel = st.accel or 0.0,
        overheat = st.overheat or 0.0,
        flags = (st.full_accel and 1 or 0)
          | (((st.overburn or 0.0) > 0.0) and 2 or 0),
      }
    end
  end
  table.sort(entries, function(a, b) return a.actor < b.actor end)
  local parts = {}
  for i, e in ipairs(entries) do
    parts[i] = string.format('%08x:%.1f:%.1f:%.1f:%u',
      e.actor, e.fuel, e.accel, e.overheat, e.flags)
  end
  local sig = tostring(#entries) .. '|' .. table.concat(parts, ',')
  if sig == hx.energy_sig then return end
  hx.energy_sig = sig
  local chunks = { string.pack('<I4I4', 0x41455831, #entries) }
  for _, e in ipairs(entries) do
    chunks[#chunks + 1] = string.pack('<I4fffI4',
      e.actor, e.fuel, e.accel, e.overheat, e.flags)
  end
  local ok, err = pcall(rm.shared_set, hx.ENERGY_KEY, table.concat(chunks))
  if not ok then
    hx.energy_sig = ''
    log_once('helper-energy-write-fail',
      'accel-axe-gauge: helper energy publish failed: ' .. tostring(err))
  end
end

-- Temporarily make a per-actor state the legacy `state` view for callbacks
-- that predate the actor table.  Always restored, including on error.
function hx.with_active_state(st, fn)
  local previous = state
  state = st
  local results = table.pack(pcall(fn))
  state = previous
  if not results[1] then error(results[2]) end
  return table.unpack(results, 2, results.n)
end

-- ---------------------------------------------------------------------------
-- Strong armor.  The host port used GU's in-place guard eligibility
-- (0x2F2BA0) and settlement callback (0x2F0670).  The official RM Lua API has
-- no guard-policy slot, so the same two public GU entries are hooked and
-- answered only for this mod's strong-armor action windows.  All other calls
-- continue to the next handler / original function unchanged.
-- ---------------------------------------------------------------------------
do
local function read_i32(addr)
  local bytes = rm.guest_read_bytes(addr, 4)
  if not bytes or #bytes < 4 then return 0 end
  return (string.unpack('<i4', bytes))
end

local function write_i32(addr, value)
  return rm.guest_write_bytes(addr, string.pack('<i4', value))
end

local function strong_armor_for_actor(actor)
  if not state.active or state.actor ~= actor then return nil end
  local group = read_u16(actor + ACTOR_ACTION)
  local action_no = read_u16(actor + ACTOR_ACTION_NO)
  if group ~= 0x10 or action_no < 0x8000 then return nil end
  local move = action_no - 0x8000
  local rule = PROTECT.STRONG_ARMOR[move]
  if not rule then return nil end
  local frame = read_f32(actor + ACTOR_FRAME) or 0.0
  if frame < rule.from or frame >= rule.to then return nil end
  -- Invulnerability has priority: never turn an evaded hit into chip damage.
  local invuln = read_f32(actor + PROTECT.INVULN) or 0.0
  if invuln > 0.0 then return nil end
  return rule, move, frame
end

local function actor_has_guard_up(actor)
  if not rm.guest_call then return false end
  if (read_u8(actor + 5068) & 8) ~= 0 then
    local ok, value = pcall(rm.guest_call, base + 0x2864e0, actor, 18)
    return ok and type(value) == 'number' and value ~= 0
  end
  if read_u32(actor + 5060) == 0 then return false end
  for _, id in ipairs({ 171, 317 }) do
    local ok, value = pcall(rm.guest_call, base + 0x2864c4, actor, id)
    if ok and type(value) == 'number' and value ~= 0 then return true end
  end
  return false
end

-- GU 0x2F2BA0's hit exclusions, Guard Up requirement and directional test.
-- The strong-armor rules use half_angle 0x8000, i.e. all directions.
local function actor_guardable(actor, angle, half_angle)
  local flags = read_u16(actor + 12820)
  local kind = read_u8(actor + 12822)
  if read_i16(actor + 12828) < 0 or (flags & 0x100) ~= 0 then
    return false
  end
  if (kind >= 0x19 and kind <= 0x1d)
      or kind == 0x3a or kind == 0x43 or kind == 0x44 or kind == 0x46 then
    return false
  end
  if (flags & 0x20) ~= 0 and not actor_has_guard_up(actor) then
    return false
  end
  if (flags & 0x40) ~= 0 then return true end
  local facing = read_u16(actor + 5280)
  local diff = ((facing or 0) - (angle or 0)) & 0xffff
  if diff >= 0x8000 then diff = 0x10000 - diff end
  return diff <= (half_angle or 0x8000)
end

local function on_strong_armor_eligible(call)
  local actor = rm.call_arg(call, 0)
  if type(actor) ~= 'number' or actor == 0 then return rm.call_next(call) end
  local st = hx.state_for_actor(actor)
  if not st or not st.active then return rm.call_next(call) end
  return hx.with_active_state(st, function()
    local rule, move = strong_armor_for_actor(actor)
    if not rule then return rm.call_next(call) end
    local angle = rm.call_arg(call, 1)
    if type(angle) ~= 'number' then angle = read_u16(actor + 12824) end
    local guardable = actor_guardable(actor, angle & 0xffff, 0x8000)
    log_once('strong-armor-query:' .. tostring(actor) .. ':' .. tostring(move),
      string.format(
        'accel-axe-gauge: STRONG ARMOR QUERY move=%d guardable=%s; in-place all-direction guard policy',
        move, tostring(guardable)))
    rm.call_skip(call, guardable and 1 or 0)
  end)
end

local function on_strong_armor_settle(call)
  local actor = rm.call_arg(call, 0)
  if type(actor) ~= 'number' or actor == 0 then return rm.call_next(call) end
  local st = hx.state_for_actor(actor)
  if not st or not st.active then return rm.call_next(call) end
  return hx.with_active_state(st, function()
    local rule, move, frame = strong_armor_for_actor(actor)
    if not rule then return rm.call_next(call) end
    local angle = read_u16(actor + 12824)
    if not actor_guardable(actor, angle, 0x8000) then
      log_once('strong-armor-rejected:' .. tostring(actor) .. ':' .. tostring(move),
        string.format(
          'accel-axe-gauge: STRONG ARMOR REJECT move=%d frame=%.1f reason=unguardable',
          move, frame))
      rm.call_skip(call, 0)
      return
    end
    local damage_ptr = rm.call_arg(call, 2)
    local special_ptr = rm.call_arg(call, 3)
    if type(damage_ptr) ~= 'number' or damage_ptr == 0 then
      return rm.call_next(call)
    end
    local before = read_i32(damage_ptr)
    local after = 0
    if before > 0 then
      after = math.floor((before + math.floor(rule.divisor / 2)) / rule.divisor)
      if after < 1 then after = 1 end
    end
    write_i32(damage_ptr, after)
    if type(special_ptr) == 'number' and special_ptr ~= 0 then
      rm.guest_write_bytes(special_ptr, string.char(0))
    end
    log_once('strong-armor-hit:' .. tostring(actor) .. ':' .. tostring(move)
        .. ':' .. tostring(before) .. ':' .. tostring(after),
      string.format(
        'accel-axe-gauge: STRONG ARMOR HIT move=%d frame=%.1f divisor=%d damage=%d->%d stamina_sharpness=skipped',
        move, frame, rule.divisor, before, after))
    rm.call_skip(call, 1)
  end)
end

  local eligible_handle, eligible_err = rm.hook(
    base + 0x2f2ba0, rm.AROUND, 0, on_strong_armor_eligible)
  if not eligible_handle then
    rm.log('error',
      'accel-axe-gauge: strong armor eligibility hook failed: ' ..
      tostring(eligible_err))
  else
    rm.log('info', string.format(
      'accel-axe-gauge: strong armor eligibility hook installed at %08x (AROUND)',
      base + 0x2f2ba0))
  end
  local settle_handle, settle_err = rm.hook(
    base + 0x2f0670, rm.AROUND, 0, on_strong_armor_settle)
  if not settle_handle then
    rm.log('error',
      'accel-axe-gauge: strong armor settlement hook failed: ' ..
      tostring(settle_err))
  else
    rm.log('info', string.format(
      'accel-axe-gauge: strong armor settlement hook installed at %08x (AROUND)',
      base + 0x2f0670))
  end
end

-- Share the live gauge flags with weapon_part.lua (same mod Lua state) so
-- the hatch can follow Full Accel (slot 6) and Overheat (forced open).
local function sync_shared_state(g)
  local shared = rawget(_G, 'ACCEL_AXE_SHARED')
  if type(shared) ~= 'table' then
    shared = {}
    rawset(_G, 'ACCEL_AXE_SHARED', shared)
  end
  shared.actor = g.actor
  shared.full_accel = g.full_accel == true
  shared.overheat = g.overheat > 0.0
  shared.fuel = g.fuel
  shared.accel = g.accel
  shared.dash_charge_opened = g.dash_charge_active == true
    and g.dash_charge_opened == true
end

local function reset_charge(g)
  g.charge_active = false
  g.charge_special = false
  g.charge_stage = 0
  g.charge_loop_timer = 0.0
  g.charge_full_ready = false
  g.charge_primed_spin = false
  g.charge_zr_hold = 0.0
  g.charge_zr_convert = false
  g.charge_y_drained = false
  g.charge_accel_depleted = false
  g.charge_hatch_opened = false
  g.charge_vfx_open = false
  g.charge_auto_release = false
  g.charge_carried_dash_bonus = 0
  g.special_charge_reverse_y = false
end

local function is_charge_move(move)
  return move ~= nil and CHARGE_MOVES[move] == true
end

local function is_special_charge_loop(move)
  return move ~= nil and SPECIAL_CHARGE_LOOP[move] == true
end

local function is_normal_charge_loop(move)
  return move ~= nil and NORMAL_CHARGE_LOOP[move] == true
end

local function is_special_charge_start(move)
  return move == 66
end

local function is_normal_charge_start(move)
  return move ~= nil and NORMAL_CHARGE_START[move] == true
end

local function attack_bonus_pct(g)
  return g.full_accel and 15 or 0
end

local function speed_rate(g)
  return g.full_accel and 1.10 or 1.0
end

-- A2 has one authored damage profile per Dash Charge release stage: the
-- stun/hitstop columns differ while the base motion value stays 42/13.
-- The Lua controller selects the matching content row at release time.
local function a2_variant_for_stage(stage)
  if stage >= 3 then return 118 end
  if stage == 2 then return 117 end
  if stage == 1 then return 116 end
  return 5
end

local function spinning_burst_eligible(g)
  return g.full_accel or g.accel >= 99.5
end

-- Focus affects only the charging loop of normal charge and Dash Charge
-- drain; Special Charge and charge startup are unchanged.
local function charge_focus_rate(g)
  if g.charge_skill == 1 then return 1.2 end
  if g.charge_skill == 2 then return 0.8 end
  return 1.0
end

local function normal_charge_speed(g)
  if g.charge_auto_release then return 1.3 end
  return NORMAL_CHARGE_SPEED
end

local function spend_fuel(g, cost)
  if cost <= 0.0 then return 1 end
  if g.overheat > 0.0 then return 0 end
  if g.fuel + 0.001 >= cost then
    g.fuel = clamp(g.fuel - cost, 0.0, FUEL_MAX)
    return 1
  end
  if g.fuel > 0.001 then
    g.fuel = 0.0
    g.overheat = OVERHEAT_FRAMES
    g.overheat_fade = 0.0
    return 2
  end
  return 0
end

local function spin_spend(g)
  if g.full_accel then
    g.accel = 0.0
    g.full_accel = false
    g.accel_decay_hold = 0.0
    g.fa_decay_pause = 0.0
    if g.charge_active or g.dash_charge_active then
      g.overburn = OVERBURN_FRAMES
    end
    return 1
  end
  if g.accel >= 99.5 then
    g.accel = 0.0
    g.full_accel = false
    g.accel_decay_hold = 0.0
    g.fa_decay_pause = 0.0
    if g.charge_active or g.dash_charge_active then
      g.overburn = OVERBURN_FRAMES
    end
    return 2
  end
  return 0
end

-- Mobility fuel: never loans, free during Full Accel, denied while overheated.
local function spend_mobility_fuel(g, cost)
  if cost <= 0.0 then return true end
  if g.overheat > 0.0 then return false end
  if g.full_accel then return true end
  if g.fuel + 0.001 >= cost then
    g.fuel = clamp(g.fuel - cost, 0.0, FUEL_MAX)
    return true
  end
  return false
end

local function gain_on_hit(g, fuel_gain, accel_gain)
  if fuel_gain > 0.0 then
    g.fuel = clamp(g.fuel + fuel_gain, 0.0, FUEL_MAX)
  end
  if accel_gain > 0.0 and g.overburn <= 0.0 then
    if g.full_accel then
      local previous = g.accel
      g.accel = clamp(g.accel + accel_gain * 2.0, 0.0, ACCEL_MAX)
      if previous < 99.5 and g.accel >= 99.5 then
        g.fa_decay_pause = FA_DECAY_PAUSE_FRAMES
      end
    else
      local before = g.accel
      g.accel = clamp(g.accel + accel_gain, 0.0, ACCEL_MAX)
      if g.accel >= 99.5 then
        g.accel = ACCEL_MAX
        if before < 99.5 then
          rm.log('info', string.format(
            'accel-axe-gauge: FULL READY actor=%08x fuel=%.1f accel=%.1f',
            g.actor, g.fuel, g.accel))
        end
      end
      g.accel_decay_hold = ACCEL_HOLD_FRAMES
    end
  end
end

-- Riding buildup applies only to Air Slash X (1407) hits: the
-- airborne strike and its 1401@40 landing fallback carry the same
-- 45/60/75/90 value selected by the inherited air charge stage.  The three GU
-- predicates below are the same eligibility checks used by the native riding
-- clamp: already mounted, trapped, or mount-immune targets are skipped.
local function full_accel_decay_per_frame(accel)
  return 1.6 / 60.0
end

local function tick_gauge(g, frames, pause_fuel, pause_accel)
  g.anim_ticks = (g.anim_ticks + frames) % 6000.0
  if g.overheat > 0.0 then
    g.overheat = math.max(0.0, g.overheat - frames)
    if g.overheat <= 0.0 or g.fuel + 0.001 >= OVERHEAT_CLEAR_FUEL then
      g.overheat = 0.0
      g.overheat_fade = OVERHEAT_FADE_FRAMES
      rm.log('info', string.format(
        'accel-axe-gauge: OVERHEAT END actor=%08x fuel=%.1f',
        g.actor, g.fuel))
    end
  elseif g.overheat_fade > 0.0 then
    g.overheat_fade = math.max(0.0, g.overheat_fade - frames)
  end

  if g.overburn > 0.0 then
    g.overburn = math.max(0.0, g.overburn - frames)
  end
  if g.fa_toggle_grace > 0.0 then
    g.fa_toggle_grace = math.max(0.0, g.fa_toggle_grace - frames)
  end
  if g.suppress_fa > 0.0 then
    g.suppress_fa = math.max(0.0, g.suppress_fa - frames)
  end

  if g.overheat <= 0.0 and not pause_fuel and g.fuel < FUEL_MAX then
    g.fuel = clamp(g.fuel + frames * FUEL_REGEN, 0.0, FUEL_MAX)
  end

  if not pause_accel then
    if g.full_accel then
      if g.fa_decay_pause > 0.0 then
        g.fa_decay_pause = math.max(0.0, g.fa_decay_pause - frames)
      else
        g.accel = clamp(g.accel - frames * full_accel_decay_per_frame(g.accel), 0.0, ACCEL_MAX)
        if g.accel <= 0.001 then
          g.accel = 0.0
          g.full_accel = false
          g.accel_decay_hold = 0.0
          g.fa_decay_pause = 0.0
          rm.log('info', string.format(
            'accel-axe-gauge: FULL ACCEL END (depleted) actor=%08x', g.actor))
        end
      end
    elseif g.accel >= 99.5 then
      g.accel = ACCEL_MAX
    elseif g.accel > 0.0 then
      if g.accel_decay_hold > 0.0 then
        g.accel_decay_hold = math.max(0.0, g.accel_decay_hold - frames)
      else
        g.accel = clamp(g.accel - frames * ACCEL_DECAY_NORMAL, 0.0, ACCEL_MAX)
      end
    end
  end
end

-- Advance the charge stage machine from logical loop frames.  The timer is
-- accumulated in update() from the wall-clock step multiplied by the charge
-- speed and the Full Accel speed tier.
local function update_charge_stage(g)
  local stage = 0
  if g.charge_loop_timer >= CHARGE_STAGE_1 then stage = 1 end
  if g.charge_loop_timer >= CHARGE_STAGE_2 then stage = 2 end
  if g.charge_loop_timer >= CHARGE_FULL then
    stage = 3
    g.charge_full_ready = true
  end
  if stage > g.charge_stage then
    g.charge_stage = stage
    rm.log('info', string.format(
      'accel-axe-gauge: charge stage=%d special=%s timer=%.1f actor=%08x',
      stage, tostring(g.charge_special), g.charge_loop_timer, g.actor))
    if sfx then
      local cue = 10
      if stage == 1 then cue = 8 elseif stage == 2 then cue = 9 end
      sfx.play(g.actor, 1, cue)
    end
    if fx and fx.sync_charge_stage then
      fx.sync_charge_stage(g.actor, stage)
    end
  end
end

local function prime_spinning_burst(g, source)
  if g.charge_primed_spin then return false end
  if not (g.charge_active and g.charge_full_ready
      and spinning_burst_eligible(g)) then
    return false
  end
  g.charge_primed_spin = true
  if sfx then sfx.play(g.actor, 1, 17) end
  if fx and fx.sync_charge_stage then fx.sync_charge_stage(g.actor, 3) end
  rm.log('info', string.format(
    'accel-axe-gauge: SPINNING_BURST primed source=%s actor=%08x stage=%d timer=%.1f ydrain=%s',
    source or 'charge', g.actor, g.charge_stage, g.charge_loop_timer,
    tostring(g.charge_y_drained)))
  return true
end

local function read_y_held(g)
  local actor = g and g.actor or 0
  if actor == 0 then return false end
  return (read_u16(actor + 5116) & 0x10) ~= 0
end

-- Special Charge conversion (mod-specific):
-- default Accel -> Fuel at 4/8/12 fuel/s and 3/6/10 accel/s by stage,
-- stopping the Accel drain while Fuel is full.  Holding Y reverses it:
-- Fuel -> Accel at the same rates, stopping when Fuel is empty or Accel is
-- full.  Overburn blocks reverse Accel gain but not fuel loss.
local function tick_special_charge(g, frames)
  local stage = g.charge_stage
  if stage < 1 then return end
  local fuel_rate = SPECIAL_FUEL_RATE[stage] or 0.0
  local accel_rate = SPECIAL_ACCEL_RATE[stage] or 0.0
  if fuel_rate <= 0.0 and accel_rate <= 0.0 then return end

  if g.special_charge_reverse_y or read_y_held(g) then
    local drained = false
    if g.fuel > 0.001 then
      if g.accel < ACCEL_MAX - 0.01 then
        local previous_fuel = g.fuel
        g.fuel = math.max(0.0, g.fuel - frames * fuel_rate)
        if g.fuel <= 0.001 then g.fuel = 0.0 end
        drained = g.fuel < previous_fuel
        if g.overburn <= 0.0 then
          local previous_accel = g.accel
          g.accel = clamp(g.accel + frames * accel_rate, 0.0, ACCEL_MAX)
          if g.full_accel then
            if g.fa_decay_pause <= 0.0 then
              g.fa_decay_pause = FA_DECAY_PAUSE_FRAMES
            end
          else
            g.accel_decay_hold = ACCEL_HOLD_FRAMES
            if previous_accel < 99.5 and g.accel >= 99.5 then
              g.accel = ACCEL_MAX
              rm.log('info', string.format(
                'accel-axe-gauge: FULL READY (Y reverse) actor=%08x fuel=%.1f accel=%.1f',
                g.actor, g.fuel, g.accel))
            end
          end
        end
      end
    else
      g.fuel = 0.0
    end
    if drained and not g.charge_y_drained then
      g.charge_y_drained = true
      rm.log('info', string.format(
        'accel-axe-gauge: SPECIAL CHARGE Y reverse draining fuel=%.1f accel=%.1f stage=%d actor=%08x',
        g.fuel, g.accel, stage, g.actor))
    end
    return
  end

  if g.fuel < FUEL_MAX and g.accel > 0.001 then
    g.fuel = clamp(g.fuel + frames * fuel_rate, 0.0, FUEL_MAX)
    if g.overheat > 0.0 and g.fuel + 0.001 >= OVERHEAT_CLEAR_FUEL then
      g.overheat = 0.0
      g.overheat_fade = OVERHEAT_FADE_FRAMES
      rm.log('info', string.format(
        'accel-axe-gauge: OVERHEAT END (special charge) actor=%08x fuel=%.1f',
        g.actor, g.fuel))
    end
  end
  if g.fuel < FUEL_MAX - 0.01 then
    if g.accel > 0.0 then
      g.accel = clamp(g.accel - frames * accel_rate, 0.0, ACCEL_MAX)
      if g.accel <= 0.001 then
        g.accel = 0.0
        if not g.charge_accel_depleted then
          rm.log('info', string.format(
            'accel-axe-gauge: SPECIAL CHARGE Accel depleted (release x0.60) actor=%08x stage=%d',
            g.actor, stage))
        end
        g.charge_accel_depleted = true
        if g.full_accel then
          g.full_accel = false
          g.fa_decay_pause = 0.0
          rm.log('info', string.format(
            'accel-axe-gauge: FULL ACCEL END (special charge depleted) actor=%08x',
            g.actor))
        end
      end
    else
      g.charge_accel_depleted = true
    end
  end
end

-- Fuel paid when the stock controller enters a charge release.  Both charge
-- entries have already paid their action cost, so release itself is free.
local function release_cost(move, prev_move)
  if move == 10 and (is_special_charge_loop(prev_move)
      or is_normal_charge_loop(prev_move)) then
    return 0.0, false
  end
  if move == 62 and (is_special_charge_loop(prev_move)
      or is_normal_charge_loop(prev_move)) then
    return 0.0, false
  end
  return ACTION_COST[move] or 0.0, false
end

-- Defined later (it uses the action-change guest call).  Forward-declared so
-- action_start can substitute the missed Air Slash landing follow-up.
local start_content_move

local function action_start(g, move, prev_move)
  local logic_move = logic_move_of(move)
  g.air_dash_fall_followthrough = false
  g.ledge_air_attack = nil
  g.backavoid_armor_logged = false
  -- Reaching the ground or starting a new jump/attack ends the airborne
  -- R lockout.  AIR_MOVES keeps it armed across the second dash, hover/dive
  -- and the native falling hand-off.
  if not AIR_MOVES[move] then
    g.air_dash_limit_lockout = false
  end
  local auto_charge_pending = g.auto_charge_pending == true
  local auto_charge_bonus = g.dash_attack_bonus_pct or 0
  local prev_charge_special = g.charge_active == true and g.charge_special == true
  local charge_release_level = 0
  g.auto_charge_pending = false
  g.action_release_stage = g.release_stage_pending or 0
  g.release_stage_pending = nil
  if move == 62 then
    g.uppercut_burst = g.uppercut_charge == true
  elseif move == 65 or move == 61 or move == 113
      or move == 125 or move == 126 then
    g.uppercut_burst = false
    if move == 61 or move == 113 then
      g.uppercut_charge = false
    end
  else
    g.uppercut_charge = false
    g.uppercut_burst = false
  end
  local preserve_dash = g.preserve_dash_charge
  g.preserve_dash_charge = false
  -- Air Slash takes the hunter's current vertical speed with it.  The
  -- content schema cannot vary a static air.vertical per input, so the
  -- previous host-frame vertical speed is stored here and injected at the
  -- game's own first airborne integration (see on_actor_integrate).
  if move == 30 then
    local vy = g.air_prev_vy or 0.0
    if vy ~= vy then vy = 0.0 end
    g.air_inherit_vy = clamp(vy, -14.0, 8.0)
    g.air_inherit_pending = true
  else
    g.air_inherit_vy = nil
    g.air_inherit_pending = false
  end
  if move == 30 then
    g.air_slash_hit = false
  end
  -- Air Slash always plays the 1401@40 landing strike on
  -- touchdown, whether the airborne hit connected or not.  The stock
  -- content `next` still points at 32 for reachability; substitute 31 on
  -- every landing transition.
  if move == 32 and prev_move == 30 then
    if start_content_move(g.actor, 31, 'air-slash-land-hit') then
      return
    end
  end
  local cost, special_release = release_cost(move, prev_move)
  if g.a1_charge_credit and move == 60 then
    -- A1 already paid 10 attack fuel; the MIT upstream chain charge asks
    -- for the remaining 20 at its entry.
    cost = 20.0
  end
  g.a1_charge_credit = false
  local outcome = 1
  local spin_outcome = nil
  if cost > 0.0 then
    outcome = spend_fuel(g, cost)
  end
  local mobility_cost = MOBILITY_COST[move] or 0.0
  if mobility_cost > 0.0 then
    if not spend_mobility_fuel(g, mobility_cost) then outcome = 0 end
  end
  local release_mult = 100
  local release_info = nil
  local blue_fx = false
  if move == 68 then
    spin_outcome = spin_spend(g)
    if g.charge_active and not g.charge_special then
      -- MIT upstream: normal-charge ZR conversion uses 1.35x MV; the
      -- accelerated A2 charge uses 1.0x.
      if prev_move ~= 125 and prev_move ~= 126 then
        release_mult = 135
      end
    elseif spin_outcome ~= nil and g.charge_active and g.charge_special
        and g.charge_accel_depleted then
      release_mult = SPECIAL_Y_MULT
    end
  elseif move == 62 and g.charge_active then
    local stage = g.charge_stage
    if stage < 0 then stage = 0 elseif stage > 3 then stage = 3 end
    charge_release_level = stage
    release_mult = CHARGE_RELEASE_MULT[stage] or 100
    if g.charge_special and g.charge_accel_depleted then
      release_mult = SPECIAL_DEPLETED_MULT
    end
    release_info = string.format(
      ' special=%s stage=%d timer=%.1f depleted=%s ydrain=%s',
      tostring(g.charge_special), stage, g.charge_loop_timer,
      tostring(g.charge_accel_depleted), tostring(g.charge_y_drained))
  end
  if g.dash_release_mult ~= nil then
    if move == 5 or move == 74 or move == 116 or move == 117 or move == 118
        or move == 123 or move == 124 then
      release_mult = g.dash_release_mult
      blue_fx = g.dash_release_blue == true
    end
    g.dash_release_mult = nil
  end
  g.dash_release_blue = false
  -- Charged-Dash follow-up bonus (+15%): consumed by the first action
  -- started after a dash follow-up input.  It is multiplicative with a
  -- pending Dash Charge MV and with the Full Accel tier bonus in on_damage.
  if g.dash_attack_bonus_pct ~= nil then
    local bonus = g.dash_attack_bonus_pct
    g.dash_attack_bonus_pct = nil
    if bonus > 0 then
      release_mult = math.floor(release_mult * (100 + bonus) / 100 + 0.5)
    end
  end
  -- A Charged-Dash auto-charge carries its +15% mark through the charge
  -- chain into Full Burst or Spinning Burst.  The bonus is applied once at
  -- the final release, like the charge stage multiplier.
  if (move == 62 or move == 68) and g.charge_active
      and (g.charge_carried_dash_bonus or 0) > 0 then
    release_mult = math.floor(release_mult
      * (100 + g.charge_carried_dash_bonus) / 100 + 0.5)
  end
  -- Carried Dash Charge: only the airborne attacks consume the stage
  -- multiplier; the +15 charged-dash mark is added additively in on_damage.
  local air_charge_stage = 0
  if AIR_ATTACKS[move] and (g.air_charge_stage or 0) > 0 then
    air_charge_stage = math.min(3, g.air_charge_stage)
    local stage_mult = air_charge_stage >= 3 and 132
      or (air_charge_stage == 2 and 118 or 105)
    release_mult = math.floor(release_mult * stage_mult / 100 + 0.5)
    blue_fx = true
  end
  -- Air Slash keeps one mount value for both its mid-air hit and the
  -- later 1401@40 landing hit.  Compute it when the air action starts so the
  -- landing phase still has it after air_charge_stage is cleared.
  if move == 30 then
    local stage = clamp(g.air_charge_stage or 0, 0, 3)
    if stage >= 3 then
      g.dash_fall_mount_val = 90
    elseif stage == 2 then
      g.dash_fall_mount_val = 76
    elseif stage == 1 then
      g.dash_fall_mount_val = 62
    else
      g.dash_fall_mount_val = 48
    end
  end
  g.attack_mult_pct = release_mult
  if not AIR_CHARGE_KEEP[move] then
    g.air_charge_stage = 0
    g.air_charge_bonus_pct = 0
  end

  -- Charge-chain transitions.  The startup moves begin a new chain; the two
  -- loop segments keep the accumulated timer; anything else ends it.
  if is_normal_charge_start(move) or is_special_charge_start(move) then
    reset_charge(g)
    g.charge_active = true
    g.charge_special = is_special_charge_start(move)
  elseif is_normal_charge_loop(move) then
    if not g.charge_active or g.charge_special then
      reset_charge(g)
      g.charge_active = true
      g.charge_special = false
    end
  elseif is_special_charge_loop(move) then
    if not g.charge_active or not g.charge_special then
      reset_charge(g)
      g.charge_active = true
      g.charge_special = true
    end
    g.charge_hatch_opened = true
  else
    reset_charge(g)
  end
  if auto_charge_pending and move == 60 then
    g.charge_auto_release = true
    g.charge_carried_dash_bonus = auto_charge_bonus
    rm.log('info', string.format(
      'accel-axe-gauge: AUTO_CHARGE start speed=160 bonus=%.0f actor=%08x',
      auto_charge_bonus, g.actor))
  end
  if move == 66 and g.charge_active and g.charge_special
      and read_y_held(g) then
    g.special_charge_reverse_y = true
  end
  if (move == 67 or move == 111) and prev_charge_special then
    g.special_charge_rearm_lock = true
  end
  if move ~= 75 and move ~= 79 then
    g.auto_charge_armed = false
  end

  g.a1_back_avoid_queued = false
  g.air_a_buffer = false
  g.rate_override = nil
  if logic_move == 27 then
    if prev_move == 27 then
      g.ground_dash_chain = math.min(2, (g.ground_dash_chain or 0) + 1)
    else
      g.ground_dash_chain = 1
    end
  else
    g.ground_dash_chain = 0
  end
  if logic_move ~= 115 and logic_move ~= 51 and logic_move ~= 52 then
    g.burst_fall_dash_buf = 0
  end
  g.r_released_since_entry = false
  if logic_move == 76 or logic_move == 78 then
    g.pivot_r_hold = 0.0
    g.pivot_dc_queued = 0
  end
  if logic_move == 76 then g.jet_dash_charged = false end
  if logic_move == 70 or logic_move == 73 or logic_move == 109
      or logic_move == 80 or logic_move == 104
      or logic_move == 71 or logic_move == 81
      or logic_move == 76 or logic_move == 77 or logic_move == 78 then
    -- Matches the flick reset on Jet Dash entries so a held stick cannot
    -- immediately submit a second buffered dash.
    g.flick_phase = 0
    g.flick_elapsed = 0.0
    g.stick_double_ttl = 0.0
  end

  g.buf_cmd = 'none'
  g.buf_ttl = 0.0
  g.a2_x3_queued = false
  -- Dash Charge survives the 1026 loop restart; entering a dash start or
  -- leaving the dash actions clears it.  The A2/spin release multiplier is
  -- consumed above before these fields are cleared.
  if (logic_move == 70 or logic_move == 73
      or (logic_move ~= 71 and logic_move ~= 81))
      and not preserve_dash then
    g.dash_charge_active = false
    g.dash_charge_timer = 0.0
    g.dash_charge_fuel_spent = 0.0
    g.dash_charge_stage = 0
    g.dash_charge_opened = false
  end
  if logic_move == 70 or logic_move == 73 or logic_move == 109
      or logic_move == 71 or logic_move == 81 then
    g.jet_dash_loop_time = 0.0
  end
  if logic_move == 71 or logic_move == 81 then
    if prev_move ~= 71 and prev_move ~= 81 then g.dash_age = 0.0 end
  else
    g.dash_age = 0.0
  end
  g.dash_turn_remainder = 0.0
  if logic_move == 70 or logic_move == 73 or logic_move == 109 then
    g.jet_dash_charged = (logic_move ~= 70)
    g.jet_dash_stick_idle = 0.0
  end
  if logic_move ~= 71 and logic_move ~= 81 then
    g.r_pivot_armed = false
    g.r_pivot_hold = 0.0
  end
  if move == 14 or move == 44 or move == 45 or move == 46 or move == 47 then
    g.air_dash_count = 0
  elseif move == 26 or move == 110 then
    g.air_dash_count = (g.air_dash_count or 0) + 1
    g.air_r_buffer = false
    g.air_r_launch_frame = frame_counter
    g.air_dash_turn_pending = true
    g.air_dash_vel_y = 0.0
    g.air_dash_motion_segment = -1
    g.air_dash_steer_logged = false
    rm.log('info', string.format(
      'accel-axe-gauge: AIR DASH START move=%d count=%d yaw=%d',
      move, g.air_dash_count, read_u16(g.actor + 4076)))
    if g.air_dash_count >= 2 then
      g.air_dash_limit_lockout = true
      if g.air_dash_count == 2 then
        rm.log('info', string.format(
          'accel-axe-gauge: AIR R LIMIT count=2; R/B-Jump locked until landing actor=%08x',
          g.actor))
      end
    end
  else
    g.air_dash_vel_y = 0.0
  end
  g.hit_fuel = HIT_FUEL[move] or 0.0
  g.hit_accel = HIT_ACCEL[move] or 0.0
  g.move = move
  PROTECT.apply_entry(g, move)
  g.se_mask = 0
  if fx then
    local carry_tier = 0
    if (move == 62 or move == 68) and fx.charge_tier then
      carry_tier = math.max(fx.charge_tier(),
        fx.flame_tier and fx.flame_tier() or 0)
    end
    fx.on_action(g.actor, move, g.full_accel, blue_fx,
      g.dash_charge_opened, g.dash_charge_stage,
      charge_release_level, carry_tier)
  end
  local extra = ''
  if spin_outcome ~= nil then extra = string.format(' spin=%d', spin_outcome) end
  if release_mult ~= 100 then extra = extra .. string.format(' mult=%d', release_mult) end
  if mobility_cost > 0.0 then extra = extra .. string.format(' mobility=%.0f', mobility_cost) end
  if outcome == 0 then
    extra = extra .. ' DENIED'
  elseif outcome == 2 then
    extra = extra .. ' loan-overheat'
  end
  rm.log('info', string.format(
    'accel-axe-gauge: action=%d prev=%s fuel=%.1f accel=%.1f cost=%.1f full=%s overheat=%.0f%s',
    move, tostring(prev_move), g.fuel, g.accel, cost,
    tostring(g.full_accel), g.overheat, extra))
  if release_info then
    rm.log('info', string.format(
      'accel-axe-gauge: charge release move=%d%s mult=%d actor=%08x',
      move, release_info, release_mult, g.actor))
  end
  if outcome == 0 then
    log_once('denied:' .. tostring(move) .. ':' .. tostring(math.floor(g.actor)),
      string.format('accel-axe-gauge: WARNING action=%d entered but failed the gauge cost check',
        move))
  end
end

-- Action-entry gate.  The official stock content controller starts every
-- custom move through the guest function base+0x2ab670(actor, group, slot,
-- flags).  Hooking that function as AROUND and calling call_skip makes the
-- controller's own p.start() fail, so a denied input never enters the action
-- and its gauge cost is never charged.  Allowed calls go through call_next;
-- the gauge cost is still paid once by update() when the action is observed.
local function gate_denial(move, prev_move)
  if (move == 26 or move == 110) and (state.air_dash_count or 0) >= 2 then
    return 'air-dash-limit'
  end
  if state.air_dash_limit_lockout
      and (move == 14 or move == 44 or move == 45 or move == 46 or move == 47) then
    return 'air-dash-r-lockout'
  end
  if move == 66 and state.special_charge_rearm_lock then
    return 'special-charge-rearm-lock'
  end
  local mobility_cost = MOBILITY_COST[move]
  if mobility_cost then
    if state.overheat > 0.0 then
      return string.format('overheat mobility cost=%.0f', mobility_cost)
    end
    if not state.full_accel and state.fuel + 0.001 < mobility_cost then
      return string.format('no-fuel mobility cost=%.0f', mobility_cost)
    end
    return nil
  end
  if move == 18 then
    if state.suppress_fa > 0.0 then
      return 'full-accel-chord'
    end
    if state.full_accel or state.accel >= 99.5 or state.fa_toggle_grace > 0.0 then
      return nil
    end
    return 'full-accel-not-ready'
  end
  if move == 68 then
    -- Full-accel Spinning Burst conversion: only a full charge can be primed.
    if state.charge_active and not state.charge_full_ready then
      return string.format('charge-not-full stage=%d timer=%.1f',
        state.charge_stage, state.charge_loop_timer)
    end
    if state.full_accel then
      if state.accel > 0.001 then
        if state.charge_active then
          state.charge_primed_spin = true
          rm.log('info', string.format(
            'accel-axe-gauge: SPINNING_BURST primed actor=%08x stage=%d timer=%.1f ydrain=%s',
            state.actor, state.charge_stage, state.charge_loop_timer,
            tostring(state.charge_y_drained)))
        end
        return nil
      end
      return 'spinning-burst-no-accel'
    end
    if state.accel >= 99.5 then
      if state.charge_active then
        state.charge_primed_spin = true
        rm.log('info', string.format(
          'accel-axe-gauge: SPINNING_BURST primed actor=%08x stage=%d timer=%.1f ydrain=%s',
          state.actor, state.charge_stage, state.charge_loop_timer,
          tostring(state.charge_y_drained)))
      end
      return nil
    end
    return 'spinning-burst-not-ready'
  end
  local cost = release_cost(move, prev_move)
  if cost > 0.0 then
    if state.overheat > 0.0 then
      return string.format('overheat cost=%.0f', cost)
    end
    if state.fuel <= 0.001 then
      return string.format('no-fuel cost=%.0f', cost)
    end
  end
  return nil
end

local function attack_action(g)
  return g.move ~= nil and (g.hit_fuel > 0.0 or g.hit_accel > 0.0)
end

local function on_damage(call)
  local h = rm.hit_context and rm.hit_context(call) or nil
  if not h then return end
  local st = hx.state_for_actor(h.attacker)
  if not st or not st.active then return end
  return hx.with_active_state(st, function()
    if h.attacker ~= state.actor then return end
    if type(h.damage) ~= 'number' or h.damage <= 0 then return end
    if not state.move then return end

    local bonus = state.full_accel and attack_bonus_pct(state) or 0
    if AIR_ATTACKS[state.move] then
      bonus = bonus + (state.air_charge_bonus_pct or 0)
    end
    local mult = state.attack_mult_pct or 100
    if bonus > 0 or mult ~= 100 then
      local raw = tonumber(rm.call_arg(call, 2)) or 0
      if raw > 0 then
        -- Full Accel bonus and the charge-release multiplier combine.
        local scaled = math.floor(raw * (100 + bonus) * mult / 10000)
        if scaled < 1 then scaled = 1 end
        rm.call_set_arg(call, 2, scaled)
      end
    end

    if state.move == 30 then
      state.air_slash_hit = true
    end
  end)
end

-- Successful contacts report one game.hit call per resolved target hit.  The
-- guest contact object stores its owning hunter at +12.  This is the official
-- RM contact callback, earlier than game.hit.damage (where the damage arg can
-- still be rewritten), so the meter follows the contact timing while all
-- damage multipliers stay on the damage callback.
local function on_contact(call)
  local contact = rm.call_arg(call, 1)
  if type(contact) ~= 'number' or contact == 0 then return end
  local st = hx.state_for_actor(read_u32(contact + 12))
  if not st or not st.active then return end
  return hx.with_active_state(st, function()
    if read_u32(contact + 12) ~= state.actor then return end
    -- The MHXR HIT rows carry 0xFE in two GU hit-class bytes:
    --   attack+0x52 = hit-impact VFX class.  GU treats 0 and 0xFE as
    --                 "no native hit effect" and rejects the contact before
    --                 its hit-impact effect dispatcher runs; that dispatcher
    --                 also records GU's native critical-hit marker.
    --   attack+0x55 = hit-impact SE class.  GU's native hit-SE dispatcher
    --                 accepts only 0..0x13 and returns silently for 0xFE.
    -- Restore the stock cutting classes for our own direct melee contacts.
    -- GU still decides affinity, critical hits and every native hit VFX/SE.
    if read_u8(contact + 0x52) == 0xFE
        and read_u8(contact + 0x6d) == 1
        and read_u8(contact + 0x10) == 0 then
      rm.guest_write_bytes(contact + 0x52, string.pack('<I2', 2))
      log_once('hit_effect_class',
        'accel-axe-gauge: restored GU native hit effect class 0xfe -> 2')
      if read_u8(contact + 0x55) == 0xFE then
        rm.guest_write_bytes(contact + 0x55, string.pack('<I1', 0))
        log_once('hit_se_class',
          'accel-axe-gauge: restored GU native hit sound class 0xfe -> 0')
      end
    end
    if not state.move or not attack_action(state) then return end
    local gain_fuel, gain_accel = state.hit_fuel, state.hit_accel
    gain_on_hit(state, gain_fuel, gain_accel)
  end)
end

-- The closest official post-hit stage: the whole GU
-- hit function has completed, so writing the mount buildup here is not
-- overwritten by that hit's own resolution.  arg1 is the GU contact (owner at
-- +12) and arg2 is the target.  The actor effect bank is absent for this
-- custom weapon type, so only the buildup is applied; no bank is fabricated.
local function read_actor(actor)
  local group = read_u16(actor + ACTOR_ACTION)
  local action_no = read_u16(actor + ACTOR_ACTION_NO)
  local frame = read_f32(actor + ACTOR_FRAME)
  local drawn = (read_u8(actor + ACTOR_DRAWN) % 2) == 1
  local move = nil
  if group == 0x10 and action_no >= 0x8000 then
    move = action_no - 0x8000
  end
  return group, action_no, frame, drawn, move
end

local function is_free_standing(group, action_no, drawn)
  return drawn and group == 1 and action_no == 0
end

local function set_motion_rate(actor, rate)
  local current = read_f32(actor + ACTOR_MOTION_RATE)
  if math.abs(current - rate) > 0.0001 then
    rm.guest_write_bytes(actor + ACTOR_MOTION_RATE, string.pack('<f', rate))
  end
end

-- Free drawn states (group/slot of the stock hunter action machine).
local function is_free_drawn(group, action_no)
  return (group == 1 and (action_no == 0 or action_no == 4 or action_no == 5
        or action_no == 46 or action_no == 47 or action_no == 48))
    or (group == 2 and (action_no <= 3 or action_no == 5 or action_no == 16
        or action_no == 30))
    or (group == 32 and (action_no == 0 or action_no == 1 or action_no == 6
        or action_no == 9))
end

-- Native drawn-roll cancellation.  The stock 1:6 action supplies the GU
-- roll animation, movement, stamina deduction and evade invulnerability,
-- but it does not refuse a start when stamina is short (a probe at 100
-- internal stamina deducted to 0 and still rolled).  Check the observed
-- 150-unit nominal cost first; skills/food that reduce the cost are not
-- modelled here.  This uses the same official action-change entry as the
-- stock-draw helper above.  The frame gates follow the official host's
-- Accel Axe port (the built-in controller variant); stock/GU still owns the
-- actual roll motion, stamina, invulnerability and recovery.
local ROLL_CANCEL_MIN_FRAME = {
  [0] = 48.0, [1] = 64.0, [102] = 64.0, [103] = 64.0,
  [2] = 88.0, [29] = 88.0, [67] = 88.0,
  [4] = 60.0, [111] = 60.0, [5] = 64.0,
  [123] = 64.0, [124] = 64.0,
  [10] = 104.0, [74] = 104.0, [13] = 76.0, [27] = 38.0,
  [18] = 64.0, [52] = 74.0,
  [16] = 20.0, [38] = 10.0,
    [60] = 0.0, [61] = 0.0, [64] = 0.0, [65] = 0.0, [108] = 0.0,
    [112] = 0.0, [113] = 0.0, [114] = 0.0, [125] = 0.0, [126] = 0.0,
  [62] = 152.0, [68] = 200.0,
  [116] = 64.0, [117] = 64.0, [118] = 64.0,
  [119] = 38.0, [120] = 24.0,
  [70] = 20.0, [73] = 0.0, [109] = 0.0,
  [71] = 0.0, [81] = 0.0, [72] = 24.0,
  [75] = 54.0, [79] = 54.0, [105] = 54.0, [106] = 54.0,
  [76] = 24.0, [78] = 24.0,
}
local ROLL_CANCEL_STAMINA = 150.0
-- GU applies Constitution to the fixed 25-point evade cost.  Its internal
-- stamina scale is 6x: base 150 internal units, 112.5 at Constitution +1 and
-- 75 at +2.  The host's has_evade_stamina helper uses the same skill/meal
-- sets and multipliers (Constitution ids 156/275/293 = +2,
-- 157/286/313 = +1, 158 = -1, 159 = -2; Felyne Black Belt is food id 4 and
-- adds one level).  Dash Juice waives the check entirely.
local ROLL_CONSTITUTION_PLUS2 = { 156, 275, 293 }
local ROLL_CONSTITUTION_PLUS1 = { 157, 286, 313 }
local function has_active_skill(actor, id)
  if not rm.guest_call then return false end
  if read_u32(actor + 5060) == 0 then return false end
  local ok, result = pcall(rm.guest_call, base + 0x2864c4, actor, id)
  return ok and type(result) == 'number' and result ~= 0
end

local function has_any_skill(actor, ids)
  for _, id in ipairs(ids) do
    if has_active_skill(actor, id) then return true end
  end
  return false
end

local function roll_stamina_multiplier(actor)
  local level = 0
  if has_any_skill(actor, ROLL_CONSTITUTION_PLUS2) then
    level = 2
  elseif has_any_skill(actor, ROLL_CONSTITUTION_PLUS1) then
    level = 1
  elseif has_active_skill(actor, 158) then
    level = -1
  elseif has_active_skill(actor, 159) then
    level = -2
  end
  if rm.guest_call and read_u32(actor + 5060) ~= 0 then
    -- GU 2A3E50's meal flag for fixed stamina costs (Felyne Black Belt).
    local ok, result = pcall(rm.guest_call, base + 0x2864d4, actor, 4)
    if ok and type(result) == 'number' and result ~= 0 then
      level = level + 1
    end
  end
  if level >= 2 then return 0.5, level end
  if level == 1 then return 0.75, level end
  if level == -1 then return 1.2, level end
  if level == -2 then return 1.35, level end
  return 1.0, level
end

-- Relative facing yaw for a directional action.  Mirrors the official host's
-- attack_turn_yaw: fixed-direction input uses 0x4000 - the raw stick angle;
-- live input uses body yaw minus camera aim, including GU's held-input camera
-- lock correction when actor+11990 is set.
local function live_camera_yaw()
  local singleton = read_u32(base + 0x2126504)
  if singleton == 0 then return nil end
  local camera = read_u32(singleton + 84)
  if camera == 0 then return nil end
  local dx = read_f32(camera + 96) - read_f32(camera + 64)
  local dz = read_f32(camera + 104) - read_f32(camera + 72)
  if dx == 0.0 and dz == 0.0 then return nil end
  -- Lua 5.4 spells atan2 as the two-argument math.atan(y, x).
  local angle = math.atan(dx, dz) * 10430.3779296875 + 0.5
  local integral = math.modf(angle)
  return integral & 0xFFFF
end

local function attack_turn_yaw(actor)
  if not rm.guest_call then return 0, 'no-guest' end
  local ok_dir, direction = pcall(rm.guest_call, base + 0x27e608, actor, 0)
  if not (ok_dir and type(direction) == 'number' and direction ~= 0) then
    return 0, 'no-stick'
  end
  local fixed = read_u32(actor + 9536) ~= 0
    or (read_u32(actor + 9488) & 0x4000) ~= 0
  if fixed then
    return (0x4000 - read_u16(actor + 5132)) & 0xFFFF, 'fixed'
  end
  local ok_aim, aim = pcall(rm.guest_call, base + 0x27f5d0, actor)
  if not (ok_aim and type(aim) == 'number') then return 0, 'no-aim' end
  local relative = (read_u16(actor + 4076) - (aim & 0xFFFF)) & 0xFFFF
  if read_u8(actor + 11990) ~= 1 then return relative, 'live' end
  local live = live_camera_yaw()
  local locked = read_u16(actor + 12016)
  if not live then
    return (relative + locked) & 0xFFFF, 'live-lock-no-camera'
  end
  return (relative + locked - live) & 0xFFFF,
    'live-lock-camera'
end

-- Live stick direction relative to the hunter facing for Jet Dash steering.
-- This mirrors the public GU movement helper: the stick only steers when the
-- game reports directional input, and the camera-lock correction replaces
-- the stale aim term while the held-input lock is active.
local function live_relative_stick_yaw(actor)
  if not rm.guest_call then return nil end
  local ok_dir, direction = pcall(rm.guest_call, base + 0x27e608, actor, 0)
  if not (ok_dir and type(direction) == 'number' and direction ~= 0) then
    return nil
  end
  local ok_aim, aim = pcall(rm.guest_call, base + 0x27f5d0, actor)
  if not (ok_aim and type(aim) == 'number') then return nil end
  local relative = (read_u16(actor + 4076) - (aim & 0xFFFF)) & 0xFFFF
  if read_u8(actor + 11990) ~= 1 then return relative end
  local locked = read_u16(actor + 12016)
  local live = live_camera_yaw() or 0
  return (relative + locked - live) & 0xFFFF
end

-- Air Dash Slash entry rule: snap the facing toward the
-- live camera-relative left-stick direction once, with no angle clamp.  The
-- move itself does not call the continuous steering helper after entry, so a
-- later stick movement must not curve the active slash.  The next R/A action
-- takes a fresh direction when it enters.
local function turn_air_dash_entry(g, actor)
  local relative = live_relative_stick_yaw(actor)
  if not relative then return end
  local turn = (-relative) & 0xFFFF
  local yaw = (read_u16(actor + 4076) + turn) & 0xFFFF
  write_u32(actor + 4076, yaw)
  write_u32(actor + 5280, yaw)
  if not g.air_dash_steer_logged then
    g.air_dash_steer_logged = true
    rm.log('info', string.format(
      'accel-axe-gauge: AIR DASH TURN yaw=%d source=%d count=%d',
      yaw, relative, g.air_dash_count or 0))
  end
end

-- Drawn Jet Dash steering.  Start actions use the base 90 deg/s turn rate;
-- the 1026 loop ramps it toward 150 deg/s over its first two seconds.  The
-- fractional remainder is retained so high-refresh/frame-batched updates do
-- not lose small corrections.  This changes the hunter facing only; GU's
-- own terrain, root motion and momentum remain in charge.
local function steer_jet_dash(g, actor, strength, frames)
  local logic_move = logic_move_of(g.move)
  local loop = logic_move == 71 or logic_move == 81
  if not (loop or logic_move == 70 or logic_move == 73
      or logic_move == 109) then return end
  if frames > 0.0 then
    local rel = (strength >= 48.0) and live_relative_stick_yaw(actor) or nil
    if rel then
      local signed = rel & 0xFFFF
      if signed >= 0x8000 then signed = signed - 0x10000 end
      local delta = -signed
      if math.abs(delta) > 910 then
        local age = loop and (g.dash_age + frames * 0.5) or 0.0
        local rate = 90.0
          + clamp(age - 24.0, 0.0, 36.0) * (30.0 / 36.0)
          + clamp(age - 60.0, 0.0, 60.0) * 0.5
        local units = g.dash_turn_remainder
          + frames * rate * (65536.0 / 21600.0)
        local limit = math.floor(units)
        g.dash_turn_remainder = units - limit
        if limit > 0 then
          local step = clamp(delta, -limit, limit)
          if step ~= 0 then
            local yaw = (read_u16(actor + 4076) + step) & 0xFFFF
            -- GU movement::turn updates both the current and target yaw.
            write_u32(actor + 4076, yaw)
            write_u32(actor + 5280, yaw)
          end
        end
      end
    end
  end
  if loop then
    g.dash_age = math.min(120.0, g.dash_age + frames)
  end
end

-- MIT upstream run-rate curve: speed decays over the dash lifetime while the
-- 1026 stride eases from 1.10 to 0.80 and the late coast lowers it further.
local function dash_rate_for(g, frame)
  local function smoothstep(t)
    t = clamp(t, 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)
  end
  local age = g.dash_age or 0.0
  local speed
  if age <= 84.0 then
    speed = 1.15 - math.max(age - 24.0, 0.0) / 240.0
  else
    local t = clamp((age - 84.0) / 36.0, 0.0, 1.0)
    speed = 0.90 - t * (0.15 + t * (0.75 - 0.55 * t))
  end
  local stride = 1.10 - 0.30 * smoothstep((frame - 20.0) / 72.0)
  local coast = smoothstep((frame - 70.0) / 38.0)
  stride = stride - 0.20 * coast
  return 0.85 * speed / stride
end

local function dash_speed_bonus(g)
  local age = g.dash_age or 0.0
  if age <= 48.0 then return 10 end
  if age <= 84.0 then return 5 end
  return 0
end

local function roll_clip_for_yaw(relative_yaw)
  -- The authored xr_ax bank has only forward/left/right roll clips
  -- (11/12/13); GU's own roll_direction folds rear angles into the right
  -- clip.  Match its signed integer degree ranges exactly.
  local signed = relative_yaw & 0xFFFF
  if signed >= 0x8000 then signed = signed - 0x10000 end
  local angle = math.modf(signed * 360.0 / 65536.0)
  if (angle >= 45 and angle <= 135)
      or (angle >= -180 and angle <= -136) then
    return 13, angle, 'right'
  elseif (angle >= -135 and angle <= -45)
      or (angle >= 136 and angle <= 179) then
    return 12, angle, 'left'
  end
  return 11, angle, 'forward'
end

-- During a held charge the generic buffer deliberately treats B+X/A as a
-- non-roll command, so use the raw B edge for charge/dash-charge states.
local ROLL_CANCEL_RAW_B = {
    [60] = true, [61] = true, [64] = true, [65] = true, [108] = true,
    [112] = true, [113] = true, [114] = true, [125] = true, [126] = true,
    [71] = true, [81] = true,
}

local function try_roll_cancel(actor, from_move)
  if not rm.guest_call then return false end
  local stamina = read_f32(actor + 5088)
  local waived = read_f32(actor + 10500) > 0.0
  local multiplier, constitution = roll_stamina_multiplier(actor)
  local required = ROLL_CANCEL_STAMINA * multiplier
  if not waived and stamina < required then
    rm.log('info', string.format(
      'accel-axe-gauge: ROLL_CANCEL_DENIED move=%s stamina=%.1f required=%.1f mult=%.2f level=%d',
      tostring(from_move), stamina, required, multiplier, constitution))
    return false
  end
  local relative_yaw, yaw_source = attack_turn_yaw(actor)
  local clip_slot, angle, direction = roll_clip_for_yaw(relative_yaw)
  local shared = rawget(_G, 'ACCEL_AXE_SHARED')
  if type(shared) == 'table' then
    shared.roll_request_slot = clip_slot
  end
  local ok = pcall(rm.guest_call, base + 0x2ab670, actor, 1, 6, 0)
  if type(shared) == 'table' and shared.roll_request_slot == clip_slot then
    shared.roll_request_slot = nil
  end
  local g2, a2 = read_actor(actor)
  if not (ok and g2 == 1 and a2 == 6) then return false end
  state.buf_cmd = 'none'
  state.buf_ttl = 0.0
  state.air_charge_stage = 0
  state.air_charge_bonus_pct = 0
  state.dash_charge_active = false
  state.dash_charge_opened = false
  state.dash_charge_stage = 0
  state.dash_release_mult = nil
  state.dash_release_blue = false
  reset_charge(state)
  state.roll_clip_pending = clip_slot
  state.roll_clip_frame = 0.0
  rm.log('info', string.format(
    'accel-axe-gauge: ROLL_CANCEL move=%s action=0001:0006 stamina=%.1f required=%.1f mult=%.2f level=%d waived=%s dir=%s yaw=%d angle=%d clip=%d source=%s',
    tostring(from_move), stamina, required, multiplier, constitution,
    tostring(waived), direction, relative_yaw, angle, clip_slot, yaw_source))
  return true
end

-- GU 1:3 owns the drawn flag and selects the native moving-sheathe motion
-- (5009).  This is the same stock action transition used by the pool's
-- Jet Dash loop; only valid while the hunter is in that loop.
local function try_moving_sheathe(actor, from_move)
  if not rm.guest_call then return false end
  state.allow_sheathe = true
  local ok = pcall(rm.guest_call, base + 0x2ab670, actor, 1, 3, 0)
  state.allow_sheathe = false
  local g2, a2 = read_actor(actor)
  if not (ok and g2 == 1 and a2 == 3) then return false end
  state.buf_cmd = 'none'
  state.buf_ttl = 0.0
  state.air_charge_stage = 0
  state.air_charge_bonus_pct = 0
  state.dash_charge_active = false
  state.dash_charge_opened = false
  state.dash_charge_stage = 0
  state.dash_release_mult = nil
  state.dash_release_blue = false
  reset_charge(state)
  rm.log('info', string.format(
    'accel-axe-gauge: MOVING_SHEATHE move=%s action=0001:0003',
    tostring(from_move)))
  return true
end

start_content_move = function(actor, move, kind, flags)
  if not rm.guest_call then return false end
  -- Offline helper actors live in the quest party without the local-control
  -- bit. GU accepts a content action entered from a stock idle state for the
  -- local hunter, but reverts it on the following tick for a party actor.
  -- Hold the bit only for the action-entry call (as the helper host's input
  -- bridge already does for pad/move calls), then restore it immediately.
  -- The primary local hunter already has the bit and is never changed.
  local local_word = read_u32(actor + 0x13cc)
  local helper_entry = (local_word & 1) == 0
  -- Safety net for an offline helper driven by counter-support-rm.  The
  -- helper AI already withholds fuel-costly patterns from its telemetry
  -- (with a reserve), so this normally never fires.  It protects the tank
  -- against a stale telemetry sample or an unexpected derivation reaching
  -- the action entry: never let a helper start an action whose entry cost
  -- could exhaust the remaining fuel and overheat, and never start another
  -- paid action while overheated.  The local player's path is unchanged.
  if helper_entry and state and state.active and state.actor == actor then
    local need = (ACTION_COST[logic_move_of(move)] or 0.0)
      + (MOBILITY_COST[move] or 0.0)
    if need > 0.0 then
      local fuel = state.fuel or 0.0
      local overheat = state.overheat or 0.0
      if overheat > 0.0 or fuel + 0.001 < need + 2.0 then
        local key = 'helper-fuel-guard:' .. tostring(move) .. ':' .. tostring(kind)
        if state.gate_log_key ~= key or frame_counter - state.gate_log_frame >= 30 then
          state.gate_log_key = key
          state.gate_log_frame = frame_counter
          rm.log('info', string.format(
            'accel-axe-gauge: HELPER FUEL GUARD withheld %s move=%d fuel=%.1f need=%.1f overheat=%.1f actor=%08x',
            tostring(kind), move, fuel, need, overheat, actor))
        end
        return false
      end
    end
  end
  if helper_entry then write_u32(actor + 0x13cc, local_word | 1) end
  local ok = pcall(rm.guest_call, base + 0x2ab670, actor, 0x10,
    0x8000 + move, flags or 0)
  if helper_entry then write_u32(actor + 0x13cc, local_word) end
  local g2, a2 = read_actor(actor)
  local started = ok and g2 == 0x10 and a2 == 0x8000 + move
  if started then
    rm.log('info', string.format(
      'accel-axe-gauge: LUA START %s move=%d action=%04x:%04x',
      kind, move, g2, a2))
  else
    local key = 'luastartfail:' .. tostring(move) .. ':' .. tostring(kind)
    if state.gate_log_key ~= key or frame_counter - state.gate_log_frame >= 30 then
      state.gate_log_key = key
      state.gate_log_frame = frame_counter
      rm.log('info', string.format(
        'accel-axe-gauge: LUA START %s move=%d not entered action=%04x:%04x',
        kind, move, g2, a2))
    end
  end
  return started
end

-- Official `enter_draw_attack`: pass GU's draw-attack flag (0x80) so the
-- private action is accepted from the sheathed state, then make the normal
-- drawn flag explicit exactly as the official port does for draw actions.
-- This is the same public action/drawn entry pair used by GU itself; no
-- host filter or custom hook is involved.
local function start_draw_attack(actor, move, kind)
  local started = start_content_move(actor, move, kind, 0x80)
  if started and rm.guest_call then
    pcall(rm.guest_call, base + 0x2a2560, actor, 1)
  end
  return started
end

-- Frame-timed cues generated from the MIT upstream sound event table.
-- Entry format: { cue_index, clip_frame, bank, cue, joint }.
-- bank 0 = weapon, bank 1 = common; -2 selects the Shot blast point,
-- -4 selects the BurstFinish slam centre, and positive values select
-- hunter joints.  One-shot phases skip cues before their continuation frame.
local SOUND_CUES = {
  [0] = { { 0, 24.0, 0, 1, 12 }, { 1, 74.0, 0, 4, 12 }, { 2, 98.0, 0, 3, 12 } }, -- 1401
  [1] = { { 0, 32.0, 0, 1, 8 }, { 1, 106.0, 0, 4, 12 }, { 2, 146.0, 0, 3, 12 } }, -- 1402
  [2] = { { 0, 14.0, 0, 4, 12 }, { 1, 70.0, 0, 1, 12 }, { 2, 80.0, 1, 1, 12 }, { 3, 132.0, 0, 4, 12 }, { 4, 172.0, 0, 3, 12 } }, -- 1403
  [3] = { { 0, 14.0, 0, 2, 12 } }, -- 1440
  [4] = { { 0, 24.0, 0, 6, 12 }, { 1, 26.0, 1, 5, -2 }, { 2, 38.0, 0, 6, 12 }, { 3, 122.0, 0, 4, 8 }, { 4, 168.0, 0, 2, 12 } }, -- 1404
  [5] = { { 0, 10.0, 0, 4, 12 }, { 1, 16.0, 0, 1, 12 }, { 2, 22.0, 0, 6, 12 }, { 3, 26.0, 1, 5, 12 }, { 4, 56.0, 0, 3, 12 }, { 5, 156.0, 0, 3, -1 } }, -- 1405
  [10] = { { 0, 10.0, 1, 2, 12 }, { 1, 16.0, 0, 1, 12 }, { 2, 16.0, 1, 5, 12 }, { 3, 46.0, 0, 6, 12 }, { 4, 50.0, 1, 6, 12 }, { 5, 58.0, 0, 6, 12 }, { 6, 68.0, 0, 6, 12 }, { 7, 136.0, 0, 4, 8 }, { 8, 150.0, 1, 3, 12 }, { 9, 174.0, 0, 3, 12 } }, -- 1414
  [13] = { { 0, 1.0, 1, 2, 12 }, { 1, 14.0, 1, 9, 12 }, { 2, 38.0, 0, 4, 12 }, { 3, 64.0, 0, 1, 12 }, { 4, 98.0, 0, 4, 12 }, { 5, 108.0, 1, 3, 12 }, { 6, 118.0, 0, 3, 12 } }, -- 1421
  [14] = { { 0, 2.0, 0, 4, 12 }, { 1, 28.0, 1, 9, 12 } }, -- 1021
  [18] = { { 0, 12.0, 0, 4, 12 }, { 1, 14.0, 1, 3, 12 }, { 2, 20.0, 1, 20, 2 }, { 3, 76.0, 0, 3, 12 } }, -- 1422
  [20] = { { 0, 6.0, 0, 4, 12 } }, -- 1443
  [21] = { { 0, 10.0, 0, 2, 12 } }, -- 1441
  [26] = { { 0, 2.0, 1, 7, 12 }, { 1, 6.0, 0, 1, 12 }, { 2, 16.0, 0, 5, 12 }, { 3, 30.0, 0, 1, 12 }, { 4, 30.0, 1, 7, 12 } }, -- 1451
  [27] = { { 0, 2.0, 1, 7, 12 }, { 1, 6.0, 0, 1, 12 }, { 2, 16.0, 0, 5, 12 }, { 3, 30.0, 0, 1, 12 }, { 4, 30.0, 1, 7, 12 } }, -- 1453
  [29] = { { 0, 14.0, 0, 4, 12 }, { 1, 70.0, 0, 1, 12 }, { 2, 80.0, 1, 1, 12 }, { 3, 132.0, 0, 4, 12 }, { 4, 172.0, 0, 3, 12 } }, -- 1455
  [30] = { { 0, 20.0, 0, 1, 12 } }, -- 1407
  [31] = { { 0, 74.0, 0, 4, 12 }, { 1, 98.0, 0, 3, 12 } }, -- 1401
  [32] = { { 0, 74.0, 0, 4, 12 }, { 1, 98.0, 0, 3, 12 } }, -- 1401
  [44] = { { 0, 2.0, 0, 4, 12 }, { 1, 28.0, 1, 9, 12 } }, -- 1021
  [45] = { { 0, 2.0, 0, 4, 12 }, { 1, 28.0, 1, 9, 12 } }, -- 1021
  [46] = { { 0, 2.0, 0, 4, 12 }, { 1, 28.0, 1, 9, 12 } }, -- 1021
  [47] = { { 0, 2.0, 0, 4, 12 }, { 1, 28.0, 1, 9, 12 } }, -- 1021
  [52] = { { 0, 1.0, 0, 1, 12 }, { 1, 2.0, 1, 1, 12 }, { 2, 4.0, 1, 8, 12 }, { 3, 76.0, 1, 3, 12 }, { 4, 98.0, 0, 4, 12 }, { 5, 134.0, 0, 3, 12 } }, -- 1411
  [60] = { { 0, 4.0, 0, 4, 12 }, { 1, 52.0, 1, 2, 12 }, { 2, 56.0, 0, 3, 12 } }, -- 1415
  [61] = { { 0, 0.0, 1, 12, 2 } }, -- 1419
  [62] = { { 0, 0.0, 1, 17, 2 }, { 1, 18.0, 0, 1, 12 }, { 2, 24.0, 1, 18, 2 }, { 3, 48.0, 0, 1, 12 }, { 4, 48.0, 1, 18, 2 }, { 5, 68.0, 0, 6, 12 }, { 6, 99.0, 1, 18, 2 }, { 7, 104.0, 0, 1, 12 }, { 8, 106.0, 1, 8, -4 }, { 9, 108.0, 1, 1, 12 }, { 10, 214.0, 0, 4, 12 }, { 11, 236.0, 1, 3, 12 }, { 12, 260.0, 0, 3, 12 } }, -- 1420
  [64] = { { 0, 4.0, 0, 4, 12 }, { 1, 52.0, 1, 2, 12 }, { 2, 56.0, 0, 3, 12 } }, -- 1415
  [65] = { { 0, 6.0, 0, 4, 12 }, { 1, 26.0, 0, 4, -1 }, { 2, 30.0, 1, 2, 12 } }, -- 1418
  [66] = { { 0, 4.0, 0, 4, 12 }, { 1, 52.0, 1, 2, 12 }, { 2, 56.0, 0, 3, 12 } }, -- 1415
  [67] = { { 0, 70.0, 0, 1, 12 }, { 1, 80.0, 1, 1, 12 }, { 2, 132.0, 0, 4, 12 }, { 3, 172.0, 0, 3, 12 } }, -- 1403
  [68] = { { 0, 0.0, 1, 21, 2 }, { 1, 2.0, 0, 2, 12 }, { 2, 4.0, 1, 2, 12 }, { 3, 26.0, 0, 1, 12 }, { 4, 32.0, 0, 2, 12 }, { 5, 36.0, 0, 5, 12 }, { 6, 60.0, 0, 1, 12 }, { 7, 68.0, 1, 9, -1 }, { 8, 70.0, 1, 22, 2 }, { 9, 78.0, 0, 1, 12 }, { 10, 88.0, 0, 1, 12 }, { 11, 102.0, 0, 1, 12 }, { 12, 108.0, 0, 1, 12 }, { 13, 120.0, 0, 1, 12 }, { 14, 132.0, 0, 1, 12 }, { 15, 140.0, 0, 1, 12 }, { 16, 140.0, 1, 23, 2 }, { 17, 142.0, 1, 15, 12 }, { 18, 146.0, 1, 1, 12 }, { 19, 240.0, 0, 5, 12 }, { 20, 270.0, 1, 3, 12 }, { 21, 284.0, 0, 2, 12 } }, -- 1452
  [70] = { { 0, 6.0, 1, 7, 12 } }, -- 1025
  [72] = { { 0, 32.0, 0, 4, 12 }, { 1, 52.0, 0, 3, 12 } }, -- 1027
  [74] = { { 0, 10.0, 1, 2, 12 }, { 1, 16.0, 0, 1, 12 }, { 2, 16.0, 1, 5, 12 }, { 3, 46.0, 0, 6, 12 }, { 4, 50.0, 1, 6, 12 }, { 5, 58.0, 0, 6, 12 }, { 6, 68.0, 0, 6, 12 }, { 7, 136.0, 0, 4, 8 }, { 8, 150.0, 1, 3, 12 }, { 9, 174.0, 0, 3, 12 } }, -- 1414
  [75] = { { 0, 28.0, 0, 1, 12 }, { 1, 82.0, 0, 4, 12 }, { 2, 100.0, 0, 3, 12 } }, -- 1406
  [76] = { { 0, 12.0, 1, 7, 12 } }, -- 1412
  [78] = { { 0, 12.0, 1, 7, 12 } }, -- 1412
  [79] = { { 0, 28.0, 0, 1, 12 }, { 1, 82.0, 0, 4, 12 }, { 2, 100.0, 0, 3, 12 } }, -- 1406
  [80] = { { 0, 10.0, 0, 2, 12 }, { 1, 14.0, 1, 7, 12 } }, -- 1442
  [100] = { { 0, 24.0, 0, 1, 12 }, { 1, 74.0, 0, 4, 12 }, { 2, 98.0, 0, 3, 12 } }, -- 1401
  [101] = { { 0, 24.0, 0, 6, 12 }, { 1, 26.0, 1, 5, -2 }, { 2, 38.0, 0, 6, 12 }, { 3, 122.0, 0, 4, 8 }, { 4, 168.0, 0, 2, 12 } }, -- 1404
  [102] = { { 0, 32.0, 0, 1, 8 }, { 1, 106.0, 0, 4, 12 }, { 2, 146.0, 0, 3, 12 } }, -- 1402
  [103] = { { 0, 32.0, 0, 1, 8 }, { 1, 106.0, 0, 4, 12 }, { 2, 146.0, 0, 3, 12 } }, -- 1402
  [105] = { { 0, 28.0, 0, 1, 12 }, { 1, 82.0, 0, 4, 12 }, { 2, 100.0, 0, 3, 12 } }, -- 1406
  [106] = { { 0, 28.0, 0, 1, 12 }, { 1, 82.0, 0, 4, 12 }, { 2, 100.0, 0, 3, 12 } }, -- 1406
  [107] = { { 0, 6.0, 0, 4, 12 } }, -- 1443
  [108] = { { 0, 4.0, 0, 4, 12 }, { 1, 52.0, 1, 2, 12 }, { 2, 56.0, 0, 3, 12 } }, -- 1415
  [110] = { { 0, 2.0, 1, 7, 12 }, { 1, 6.0, 0, 1, 12 }, { 2, 16.0, 0, 5, 12 }, { 3, 30.0, 0, 1, 12 }, { 4, 30.0, 1, 7, 12 } }, -- 1451
  [111] = { { 0, 24.0, 0, 6, 12 }, { 1, 26.0, 1, 5, -2 }, { 2, 38.0, 0, 6, 12 }, { 3, 122.0, 0, 4, 8 }, { 4, 168.0, 0, 2, 12 } }, -- 1404
  [112] = { { 0, 0.0, 1, 12, 2 } }, -- 1419
  [113] = { { 0, 0.0, 1, 12, 2 } }, -- 1419
  [114] = { { 0, 0.0, 1, 12, 2 } }, -- 1419
  [115] = { { 0, 1.0, 1, 2, 12 }, { 1, 14.0, 1, 10, 12 }, { 2, 14.0, 0, 1, 12 }, { 3, 18.0, 1, 11, 2 } }, -- 1409
  [116] = { { 0, 10.0, 0, 4, 12 }, { 1, 16.0, 0, 1, 12 }, { 2, 22.0, 0, 6, 12 }, { 3, 26.0, 1, 5, 12 }, { 4, 56.0, 0, 3, 12 }, { 5, 156.0, 0, 3, -1 } }, -- 1405
  [117] = { { 0, 10.0, 0, 4, 12 }, { 1, 16.0, 0, 1, 12 }, { 2, 22.0, 0, 6, 12 }, { 3, 26.0, 1, 5, 12 }, { 4, 56.0, 0, 3, 12 }, { 5, 156.0, 0, 3, -1 } }, -- 1405
  [118] = { { 0, 10.0, 0, 4, 12 }, { 1, 16.0, 0, 1, 12 }, { 2, 22.0, 0, 6, 12 }, { 3, 26.0, 1, 5, 12 }, { 4, 56.0, 0, 3, 12 }, { 5, 156.0, 0, 3, -1 } }, -- 1405
  [119] = { { 0, 2.0, 1, 7, 12 }, { 1, 6.0, 0, 1, 12 }, { 2, 16.0, 0, 5, 12 }, { 3, 30.0, 0, 1, 12 }, { 4, 30.0, 1, 7, 12 } }, -- 1453
  [120] = { { 0, 12.0, 1, 7, 12 } }, -- 1412
  [121] = { { 0, 70.0, 0, 1, 12 }, { 1, 80.0, 1, 1, 12 }, { 2, 132.0, 0, 4, 12 }, { 3, 172.0, 0, 3, 12 } }, -- 1403
  [122] = { { 0, 70.0, 0, 1, 12 }, { 1, 80.0, 1, 1, 12 }, { 2, 132.0, 0, 4, 12 }, { 3, 172.0, 0, 3, 12 } }, -- 1403
  [123] = { { 0, 10.0, 0, 4, 12 }, { 1, 16.0, 0, 1, 12 }, { 2, 22.0, 0, 6, 12 }, { 3, 26.0, 1, 5, 12 }, { 4, 56.0, 0, 3, 12 }, { 5, 156.0, 0, 3, -1 } }, -- 1405
  [124] = { { 0, 10.0, 0, 4, 12 }, { 1, 16.0, 0, 1, 12 }, { 2, 22.0, 0, 6, 12 }, { 3, 26.0, 1, 5, 12 }, { 4, 56.0, 0, 3, 12 }, { 5, 156.0, 0, 3, -1 } }, -- 1405
  [125] = { { 0, 0.0, 1, 12, 2 } }, -- 1419
  [126] = { { 0, 0.0, 1, 12, 2 } }, -- 1419
}
-- 1420 uses the accelerated-charge cue set after an A2 entry.
local SOUND_CUES_UPPERCUT = {
  [62] = { { 0, 0.0, 1, 14, 2 }, { 1, 18.0, 0, 1, 12 }, { 2, 24.0, 1, 15, 2 }, { 3, 48.0, 0, 1, 12 }, { 4, 48.0, 1, 15, 2 }, { 5, 68.0, 0, 6, 12 }, { 6, 99.0, 1, 15, 2 }, { 7, 104.0, 0, 1, 12 }, { 8, 106.0, 1, 16, -4 }, { 9, 108.0, 1, 1, 12 }, { 10, 214.0, 0, 4, 12 }, { 11, 236.0, 1, 3, 12 }, { 12, 260.0, 0, 3, 12 } }, -- 1420
}
local SOUND_START = {
  [31] = 40.0, [32] = 40.0, [67] = 24.0, [78] = 12.0,
  [121] = 26.0, [122] = 26.0,
  [100] = 20.0, [101] = 22.0, [102] = 24.0, [103] = 24.0,
  [104] = 8.0,
}
-- Native GU draw/sheathe/roll actions have their own authored XR clips and
-- source tracks.  These are separate from move-keyed custom attack cues.
local NATIVE_SOUND_CUES = {
  [1002] = { { 0, 20.0, 0, 2, 12 }, { 1, 52.0, 0, 3, 12 } },
  [1003] = { { 0, 16.0, 0, 5, 12 } },
  [1009] = { { 0, 38.0, 0, 5, 12 } },
  [1012] = { { 0, 20.0, 0, 4, 8 } },
}
local function update_sounds(g, move, frame)
  if not sfx or not move then return end
  local cues = SOUND_CUES[move]
  if move == 62 and g.uppercut_burst then
    cues = SOUND_CUES_UPPERCUT[62]
  end
  if not cues then return end
  local clip_start = SOUND_START[move] or 0.0
  for _, cue in ipairs(cues) do
    local bit = 1 << cue[1]
    if (g.se_mask & bit) == 0 and cue[2] >= clip_start
        and frame >= cue[2] then
      g.se_mask = g.se_mask | bit
      sfx.play(g.actor, cue[3], cue[4], cue[5])
    end
  end
end
local function update_native_sounds(g, clip, frame)
  if g.native_sound_clip ~= clip then
    g.native_sound_clip = clip
    g.native_se_mask = 0
  end
  if not clip or not sfx then return end
  local cues = NATIVE_SOUND_CUES[clip]
  if not cues then return end
  for _, cue in ipairs(cues) do
    local bit = 1 << cue[1]
    if (g.native_se_mask & bit) == 0 and frame >= cue[2] then
      g.native_se_mask = g.native_se_mask | bit
      sfx.play(g.actor, cue[3], cue[4], cue[5])
    end
  end
end

-- ===== input / derivation controller (Lua) =====
-- The stock content controller only accepts button roots in ground idle and
-- cannot express the hold thresholds, tap/hold priority, R chords or input
-- buffering.  These rules are handled here; actions are entered through base+0x2ab670 on
-- moves that carry a replace slot.
--
-- GU 2A79CC writes its game-logical low button banks after the controller
-- layout mapping and gameplay suppression.  The native banks live at
-- actor+5116 (held/released) and actor+5124 (pressed/previous_pressed);
-- actor+5108 is the later filtered copy.  We must read the native banks:
-- this Lua controller implements its own X+A and R+X+A chords, and GU's
-- later weapon-specific filtering may already have consumed those edges.
-- The low word uses Y=0x10, X=0x20, R=0x40, B=0x80, A=0x100, ZL=0x200,
-- ZR=0x800 and the virtual Special Attack key at 0x1000.  The configured
-- physical Special Attack key (Minus/Select by default, or Plus when
-- swapped in the game options) is resolved like the official host does.
local GU_BTN_Y = 0x10
local GU_BTN_X = 0x20
local GU_BTN_R = 0x40
local GU_BTN_B = 0x80
local GU_BTN_A = 0x100
local GU_BTN_ZL = 0x200
local GU_BTN_ZR = 0x800
local GU_BTN_SPECIAL_VIRTUAL = 0x1000
local GU_SETTINGS_ENTRY = 0x1897f78
local GU_SETTINGS_SPECIAL_SWAP = 17517

local function gu_special_attack_mask()
  local settings = read_u32(base + GU_SETTINGS_ENTRY)
  if settings ~= 0
      and read_u8(settings + GU_SETTINGS_SPECIAL_SWAP) == 1 then
    return 0x2000
  end
  return 0x4000
end

local function read_pad(actor)
  local held = read_u16(actor + 5116)
  local pressed = read_u16(actor + 5124)
  -- The game promotes its configured Special Attack button to the virtual
  -- 0x1000 bit.  Include the resolved physical bit as well so this matches
  -- both the generic GU special command and the stock weapon filter.
  local special_mask = GU_BTN_SPECIAL_VIRTUAL | gu_special_attack_mask()
  return {
    x_down = (held & GU_BTN_X) ~= 0,
    a_down = (held & GU_BTN_A) ~= 0,
    b_down = (held & GU_BTN_B) ~= 0,
    r_down = (held & GU_BTN_R) ~= 0,
    y_down = (held & GU_BTN_Y) ~= 0,
    zl_down = (held & GU_BTN_ZL) ~= 0,
    zr_down = (held & GU_BTN_ZR) ~= 0,
    x_p = (pressed & GU_BTN_X) ~= 0,
    a_p = (pressed & GU_BTN_A) ~= 0,
    b_p = (pressed & GU_BTN_B) ~= 0,
    r_p = (pressed & GU_BTN_R) ~= 0,
    y_p = (pressed & GU_BTN_Y) ~= 0,
    zl_p = (pressed & GU_BTN_ZL) ~= 0,
    zr_p = (pressed & GU_BTN_ZR) ~= 0,
    -- The original table calls this Select/Minus.  In the game it is
    -- the configured Special Attack button (Minus by default), so following
    -- GU's own mask keeps it a true base-game binding when + is swapped in.
    minus_p = (pressed & special_mask) ~= 0,
  }
end

-- Left-stick double push.  A push must reach 52, neutral is <10,
-- the two pushes must be within +-0x2400 angle units, and the window is
-- 24 frames (30 while R is held).  The neutral reset and peak re-arming are
-- kept explicitly rather than relying on edge detection alone.
local function update_stick_taps(g, actor, frames)
  local strength = math.abs(read_i16(actor + 5136))
  local angle = read_u16(actor + 5132)
  local neutral = strength < 10
  local pushed = strength >= 52
  local pad = read_pad(actor)
  local window = (pad.r_down or pad.r_p) and 30.0 or 24.0
  local phase = g.flick_phase or 1
  local function same_dir(a, b)
    local delta = (a - b) & 0xFFFF
    if delta > 0x8000 then delta = delta - 0x10000 end
    return delta <= 0x2400 and delta >= -0x2400
  end
  if phase == 0 then
    if neutral then phase = 1 end
  elseif phase == 1 then
    if pushed then
      phase = 2
      g.flick_first_dir = angle
      g.flick_first_peak = strength
      g.flick_elapsed = 0.0
    end
  elseif phase == 2 then
    g.flick_elapsed = g.flick_elapsed + frames
    if neutral then
      if g.flick_elapsed <= window then
        phase = 3
      else
        phase = 1
      end
    else
      if pushed then
        if not same_dir(angle, g.flick_first_dir) then
          g.flick_first_dir = angle
          g.flick_first_peak = strength
          g.flick_elapsed = 0.0
        elseif strength >= g.flick_first_peak then
          g.flick_first_peak = strength
          g.flick_first_dir = angle
        end
      end
      if g.flick_elapsed > window then phase = 0 end
    end
  else -- WaitSecond
    g.flick_elapsed = g.flick_elapsed + frames
    if g.flick_elapsed > window then
      phase = neutral and 1 or 0
    elseif pushed then
      if same_dir(angle, g.flick_first_dir) then
        phase = 0
        g.stick_double_ttl = BUFFER_TTL
        g.stick_tap_ttl = 0.0
        rm.log('info', string.format(
          'accel-axe-gauge: STICK DOUBLE TAP angle=%d strength=%d window=%.0f',
          angle, strength, window))
      else
        phase = 2
        g.flick_first_dir = angle
        g.flick_first_peak = strength
        g.flick_elapsed = 0.0
      end
    end
  end
  g.flick_phase = phase
  if g.stick_tap_ttl > 0.0 then
    g.stick_tap_ttl = math.max(0.0, g.stick_tap_ttl - frames)
  end
  if g.stick_double_ttl > 0.0 then
    g.stick_double_ttl = math.max(0.0, g.stick_double_ttl - frames)
  end
  return strength, strength >= 10
end

-- Old gauge charged-dash loop tick: drains 2 Fuel/s even in Full Accel,
-- recovers 1 Accel/s unless overburned, pauses passive regen/decay.
-- Returns false when the loop must brake (overheat or fuel exhausted).
local function tick_charged_dash(g, frames)
  if g.overheat > 0.0 then return false end
  g.fuel = clamp(g.fuel - frames * (1.5 / 60.0), 0.0, FUEL_MAX)
  if g.overburn <= 0.0 then
    local previous = g.accel
    g.accel = clamp(g.accel + frames * (0.8 / 60.0), 0.0, ACCEL_MAX)
    if g.accel >= 99.5 then
      g.accel = ACCEL_MAX
    if previous < 99.5 then g.fa_toggle_grace = 600.0 end
      if g.full_accel then
        if g.fa_decay_pause <= 0.0 then
          g.fa_decay_pause = FA_DECAY_PAUSE_FRAMES
        end
      else
        g.accel_decay_hold = ACCEL_HOLD_FRAMES
      end
    end
  end
  return g.fuel > 0.01
end

-- Mod-specific Dash Charge drain: 4 Fuel/s (6/s with Focus), capped at 12
-- total.  A small reserve is kept so the release can still pay its loan.
local function tick_dash_charge(g, frames)
  local remaining = math.max(0.0, 12.0 - g.dash_charge_fuel_spent)
  if remaining <= 0.001 then return 0.0 end
  if g.overheat > 0.0 then return 0.0 end
  local rate = (g.charge_skill == 1) and (6.0 / 60.0) or (4.0 / 60.0)
  local want = math.min(frames * rate, remaining)
  local available = math.max(0.0, g.fuel - 0.20)
  local taken = math.min(want, available)
  g.fuel = math.max(0.0, g.fuel - taken)
  return taken
end

local function update_holds(g, pad, frames)
  if pad.x_down and not pad.a_down then
    g.x_hold = math.min(120.0, g.x_hold + frames)
  else
    g.x_hold = 0.0
  end
  if pad.a_down and not pad.x_down then
    g.a_hold = math.min(120.0, g.a_hold + frames)
  else
    g.a_hold = 0.0
  end
  if pad.x_down and pad.a_down and not pad.r_down and not pad.zl_down then
    g.xa_hold = math.min(120.0, g.xa_hold + frames)
  else
    g.xa_hold = 0.0
  end
end

local function latch_command(g, pad, frames)
  g.buf_ttl = math.max(0.0, g.buf_ttl - frames)
  if g.buf_ttl <= 0.0 then g.buf_cmd = 'none' end
  if pad.zl_down then return end
  local r_any = pad.r_down or pad.r_p
  local xa = (pad.x_down and pad.a_p) or (pad.a_down and pad.x_p)
  local spin = pad.r_down and pad.x_down and pad.a_down
    and (pad.r_p or pad.x_p or pad.a_p)
  local cmd = 'none'
  if spin then
    cmd = 'spin'
  elseif (r_any and pad.a_p) or (pad.a_down and pad.r_p) then
    cmd = 'backavoid'
  elseif (r_any and pad.b_p) or (pad.b_down and pad.r_p) then
    cmd = 'jetjump'
  elseif (r_any and (pad.x_p or pad.y_p))
      or ((pad.x_down or pad.y_down) and pad.r_p) then
    cmd = 'dashslash'
  elseif xa and not r_any then
    cmd = 'xa'
  elseif pad.a_p and not r_any and not pad.x_down then
    cmd = 'a'
  elseif pad.x_p and not r_any and not pad.a_down then
    cmd = 'x'
  elseif pad.b_p and not r_any and not pad.x_down and not pad.a_down
      and not pad.y_down then
    cmd = 'roll'
  end
  if cmd ~= 'none' then
    g.buf_cmd = cmd
    g.buf_ttl = BUFFER_TTL
  end
end

local function special_charge_chord(pad)
  return (pad.zl_down and pad.zr_p) or (pad.zr_down and pad.zl_p)
end

-- Drop a roll pre-input once it has been consumed or superseded by newer
-- input.  Nothing here is shared with the ordinary 22-frame attack buffer.
local function clear_roll_follow(g)
  g.roll_cmd = 'none'
  g.roll_pending_a = false
  g.roll_a_hold = 0.0
  g.roll_a_released = false
  g.roll_dash = nil
  g.roll_grace = 0.0
end

-- The former test-only gate is retired: Jet Jump is part of this release.
local function jetjump_enabled()
  return true
end

-- Mod-specific Full Accel jump-height tiers:
--   not Full Accel -> 1.00
--   Full Accel, Accel <40 -> 1.03
--   40..70 -> 1.07, 70..90 -> 1.12, >=90 -> 1.22
local function jetjump_height_mult(g)
  if not g.full_accel then return 1.0 end
  if g.accel >= 90.0 then return 1.22 end
  if g.accel >= 70.0 then return 1.12 end
  if g.accel >= 40.0 then return 1.07 end
  return 1.03
end

-- The windup is a separate content move per tier (14/44/45/46/47).  The stock
-- next edge then enters the matching air variant (15/40/41/42/43).
local function jetjump_root_for(g)
  local mult = jetjump_height_mult(g)
  if mult >= 1.215 then return 47, mult end
  if mult >= 1.115 then return 46, mult end
  if mult >= 1.065 then return 45, mult end
  if mult >= 1.025 then return 44, mult end
  return 14, mult
end

local function try_toggle_full_accel(g, actor)
  if g.full_accel then
    g.fa_toggle_grace = 600.0
    g.full_accel = false
    g.accel_decay_hold = 0.0
    g.fa_decay_pause = 0.0
    rm.log('info', string.format(
      'accel-axe-gauge: FULL ACCEL OFF actor=%08x accel=%.1f', g.actor, g.accel))
    return start_content_move(actor, 18, 'full-accel-off')
  end
  if g.accel >= 99.5 then
    g.fa_toggle_grace = 600.0
    g.full_accel = true
    g.accel = ACCEL_MAX
    g.accel_decay_hold = 0.0
    g.fa_decay_pause = FA_DECAY_PAUSE_FRAMES
    rm.log('info', string.format(
      'accel-axe-gauge: FULL ACCEL ON actor=%08x accel=%.1f', g.actor, g.accel))
    return start_content_move(actor, 18, 'full-accel-on')
  end
  return start_content_move(actor, 18, 'full-accel-not-ready')
end

local function controller_frame(g, actor, group, action_no, frame, drawn, move, frames)
  local pad = read_pad(actor)
  g.rate_override = nil
  PROTECT.refresh_armor(g, move, actor, frame)
  if not (pad.zl_down and pad.zr_down) then
    g.special_charge_rearm_lock = false
  end
  -- Special Charge startup is uninterruptible until its clip completes and
  -- the 1419 loop begins.  Y is latched as reverse mode for this charge.
  if move == 66 then
    if read_y_held(g) then g.special_charge_reverse_y = true end
    return
  end
  local in_air_dash = (move == 26 or move == 110)
  if g.air_dash_turn_pending then
    g.air_dash_turn_pending = false
    turn_air_dash_entry(g, actor)
  end
  -- Third and later R presses after two Air Dash Slash uses are consumed.
  -- R+B is also inert; A/X/Y chords remain available for their own moves.
  -- This is the only guaranteed way a rejected R cannot fall through to the
  -- Jet Jump production path.
  if g.air_dash_limit_lockout then
    g.air_r_buffer = false
    local chord_a_or_attack = pad.a_p or pad.x_p or pad.y_p
    local r_only = pad.r_p and not chord_a_or_attack
    local held_r_b = (pad.r_down or pad.r_p)
      and (pad.b_down or pad.b_p)
      and not pad.a_down and not pad.x_down and not pad.y_down
    if r_only or held_r_b then
      g.buf_cmd = 'none'
      g.buf_ttl = 0.0
      if pad.r_p then
        rm.log('info', string.format(
          'accel-axe-gauge: AIR R IGNORED move=%s frame=%.1f count=%d actor=%08x',
          tostring(move), frame, g.air_dash_count or 0, actor))
      end
      return
    end
  end
  if not in_air_dash
      and not (g.air_dash_fall_followthrough and move == nil) then
    g.air_r_buffer = false
  end
  -- Plain R for the next air dash.  There is no per-jump allowance: every
  -- accepted repeat pays 10 attack fuel and may chain from frame 54 onward
  -- until landing.  Remember every R edge here (including one pressed in the
  -- same frame as the opening of the branch window) and let the dispatch hook
  -- feed the filtered GU button bank while 54..75 is active.
  if pad.r_p and not pad.b_down and in_air_dash
      and not g.air_dash_limit_lockout
      and g.air_r_launch_frame ~= frame_counter then
    g.buf_cmd = 'none'
    g.buf_ttl = 0.0
    g.air_r_buffer = true
    rm.log('info', string.format(
      'accel-axe-gauge: AIR R BUFFERED actor=%08x move=%d frame=%.1f count=%d',
      actor, move, frame, g.air_dash_count or 0))
    return
  end
  if pad.r_p and move == 15 then
    rm.log('info', string.format(
      'accel-axe-gauge: AIR R INPUT move=%d frame=%.1f count=%d yaw=%d',
      move, frame, g.air_dash_count or 0, read_u16(actor + 4076)))
  end
  local stick_strength, stick_active = update_stick_taps(g, actor, frames)
  -- The native roll transition always requests motion 28.  Publish the live
  -- relative stick direction so the request-layer mapping can select the
  -- same XR forward/left/right roll that GU is about to perform.
  local shared = rawget(_G, 'ACCEL_AXE_SHARED')
  if type(shared) == 'table' then
    if stick_active and stick_strength >= 10.0 then
      local relative = live_relative_stick_yaw(actor)
      local slot = relative and roll_clip_for_yaw(relative)
      shared.roll_direction_slot = slot
    else
      shared.roll_direction_slot = nil
    end
  end
  steer_jet_dash(g, actor, stick_strength, frames)
  update_holds(g, pad, frames)
  latch_command(g, pad, frames)
  local in_native_roll = drawn and group == 1 and action_no == 6
  local fresh_cmd = g.buf_ttl >= BUFFER_TTL - 0.001
  if in_native_roll then
    if not g.roll_active then
      clear_roll_follow(g)
      g.roll_active = true
    end
    -- Keep the whole roll's input instead of letting the ordinary buffer
    -- expire mid-roll.  A is special: hold gives A1 and release gives A2.
    if fresh_cmd then
      if g.buf_cmd == 'a' then
        if not g.roll_pending_a then
          g.roll_pending_a = true
          g.roll_a_hold = 0.0
          g.roll_a_released = false
        end
        g.roll_cmd = 'none'
      elseif g.buf_cmd ~= 'none' and g.buf_cmd ~= 'roll' then
        g.roll_cmd = g.buf_cmd
        g.roll_pending_a = false
        g.roll_a_hold = 0.0
        g.roll_a_released = false
      end
    end
    if g.roll_pending_a then
      if pad.a_down and not pad.x_down and not pad.r_down then
        g.roll_a_hold = math.min(120.0, g.roll_a_hold + frames)
      elseif not pad.a_down then
        g.roll_a_released = true
      end
    end
    if g.stick_double_ttl > 0.0 then
      g.roll_dash = (pad.r_down or pad.r_p) and 'charged' or 'normal'
      if pad.r_down then g.roll_dash = 'charged' end
    end
    -- ZL+ZR is the only special-charge entry; face chords on ZL keep their
    -- higher priority, and Y may be pre-held for reverse mode.
    if special_charge_chord(pad) and not g.special_charge_rearm_lock
        and not pad.r_down
        and not pad.x_down and not pad.a_down and not pad.b_down then
      g.roll_cmd = 'special'
      g.roll_pending_a = false
      g.roll_a_hold = 0.0
      g.roll_a_released = false
    end
    return
  end
  if g.roll_active then
    g.roll_active = false
    g.roll_grace = BUFFER_TTL
  end
  if g.roll_grace > 0.0 then
    g.roll_grace = math.max(0.0, g.roll_grace - frames)
  end
  if g.roll_pending_a then
    if pad.a_down and not pad.x_down and not pad.r_down then
      g.roll_a_hold = math.min(120.0, g.roll_a_hold + frames)
    elseif not pad.a_down then
      g.roll_a_released = true
    end
  end
  -- A newer press after the roll supersedes any pre-input still waiting.
  if fresh_cmd and g.roll_grace > 0.0 then
    if g.buf_cmd == 'a' then
      if not g.roll_pending_a then clear_roll_follow(g) end
    elseif g.buf_cmd ~= 'none' and g.buf_cmd ~= 'roll' then
      clear_roll_follow(g)
    end
  end
  if g.roll_grace <= 0.0
      and (g.roll_cmd ~= 'none' or g.roll_pending_a or g.roll_dash) then
    clear_roll_follow(g)
  end
  local x_still = pad.x_down and not pad.a_down and not pad.r_down
  local a_still = pad.a_down and not pad.x_down and not pad.r_down
  local x_hold_ready = x_still and g.x_hold + 0.001 >= HOLD_FRAMES
  local a_hold_ready = a_still and g.a_hold + 0.001 >= HOLD_FRAMES
  local a_chain_ready = a_still and g.a_hold + 0.001 >= 12.0
  local function take(target, kind)
    if not target then return false end
    local started = start_content_move(actor, target, kind or 'move')
    g.buf_cmd = 'none'
    g.buf_ttl = 0.0
    return started
  end
  local function take_jetjump(kind)
    if g.air_dash_limit_lockout then
      rm.log('info', string.format(
        'accel-axe-gauge: JET JUMP BLOCKED reason=air-dash-limit actor=%08x move=%s',
        actor, tostring(g.move)))
      return false
    end
    local root, mult = jetjump_root_for(g)
    rm.log('info', string.format(
      'accel-axe-gauge: JET JUMP tier root=%d mult=%.2f accel=%.1f full=%s',
      root, mult, g.accel, tostring(g.full_accel)))
    return take(root, kind or 'jet-jump')
  end
  local function take_dash_attack(target, kind)
    local logic = logic_move_of(g.move)
    local in_dash = logic == 70 or logic == 71 or logic == 72
      or logic == 73 or logic == 76 or logic == 77 or logic == 78
      or logic == 81 or logic == 109 or logic == 120
    if in_dash then
      if g.jet_dash_charged then
        g.dash_attack_bonus_pct = 12
      else
        g.dash_attack_bonus_pct = dash_speed_bonus(g)
      end
    end
    local started = take(target, kind or 'dash-attack')
    if not started then g.dash_attack_bonus_pct = nil end
    return started
  end
  local function take_double_dash()
    if (g.stick_double_ttl or 0.0) <= 0.0 then return false end
    local charged = pad.r_down or pad.r_p
    g.stick_double_ttl = 0.0
    g.stick_tap_ttl = 0.0
    if take(charged and 73 or 70,
        charged and 'charged-dash' or 'jet-dash') then
      g.jet_dash_charged = charged
      g.jet_dash_stick_idle = 0.0
      return true
    end
    return false
  end
  local function take_a2(stage, kind)
    local variant = a2_variant_for_stage(stage or 0)
    local started = take(variant, kind or 'a2')
    return started
  end

  -- Draw attacks use GU's own draw-attack flag (0x80), the same public
  -- action-entry contract as the official port.  The authored 1440/1441/1442
  -- clips start immediately and hand off to 1401/1404/1025 through the
  -- stock content `next` edge.  No native draw clip is played first.
  if not drawn then
    local still_state = (group == 1 and (action_no == 0 or action_no == 46))
      or (group == 2 and (action_no == 0 or action_no == 30))
    local stick = stick_strength
    if still_state and stick <= 2 then
      g.sheathed_no_stick = math.min(1000.0, g.sheathed_no_stick + frames)
    else
      g.sheathed_no_stick = 0.0
    end
    local r_any = pad.r_down or pad.r_p
    local b_any = pad.b_down or pad.b_p
    if r_any then
      g.sheathed_r_hold = math.min(120.0, g.sheathed_r_hold + frames)
    else
      g.sheathed_r_hold = 0.0
    end
    local x_any = pad.x_down or pad.x_p
    local a_any = pad.a_down or pad.a_p
    local xa = (pad.x_down and pad.a_p) or (pad.a_down and pad.x_p)
      or (pad.x_p and pad.a_p)
    local chord_edge = pad.r_p or pad.x_p or pad.a_p
    -- This function owns every supported sheathed entry.  Keep the ordinary
    -- buffer clear so an unsupported R+A/A or a direct draw start cannot
    -- surface later as a delayed custom action after GU's own draw.
    g.buf_cmd = 'none'
    g.buf_ttl = 0.0
    -- Official two-frame completion window for R+X+A: when R+X is seen
    -- first, keep it pending briefly so the A edge still selects the draw
    -- jet dash instead of starting the plain draw dash slash.  Release or
    -- timeout commits the original R+X chord.
    if g.draw_chord_pending == 'rx' then
      if b_any then
        g.draw_chord_pending = nil
        g.draw_chord_ttl = 0.0
        return
      end
      if a_any then
        local target = (g.sheathed_r_hold >= 8.0) and 109 or 80
        g.draw_chord_pending = nil
        g.draw_chord_ttl = 0.0
        start_draw_attack(actor, target, 'draw-rxa')
        rm.log('info', string.format(
          'accel-axe-gauge: sheathed R+X+A completed hold=%.0f -> direct %s',
          g.sheathed_r_hold,
          target == 109 and 'charged dash' or 'draw jet dash'))
        return
      end
      g.draw_chord_ttl = math.max(0.0, g.draw_chord_ttl - frames)
      if g.draw_chord_ttl > 0.0 and r_any and x_any then
        return
      end
      g.draw_chord_pending = nil
      g.draw_chord_ttl = 0.0
      local target = 75
      start_draw_attack(actor, target, 'draw-rx')
      rm.log('info', 'accel-axe-gauge: sheathed R+X -> direct draw dash slash')
      return
    end
    if not b_any and r_any then
      if x_any and a_any and chord_edge then
        local target = (g.sheathed_r_hold >= 8.0) and 109 or 80
        start_draw_attack(actor, target, 'draw-rxa')
        rm.log('info', string.format(
          'accel-axe-gauge: sheathed R+X+A hold=%.0f -> direct %s',
          g.sheathed_r_hold, target == 109 and 'charged dash' or 'draw jet dash'))
      elseif x_any and not a_any and (pad.x_p or pad.r_p) then
        g.draw_chord_pending = 'rx'
        g.draw_chord_ttl = 2.0
      end
    elseif not r_any and not b_any then
      if xa and (pad.x_down or pad.x_p) then
        start_draw_attack(actor, 21, 'draw-burst')
        rm.log('info', 'accel-axe-gauge: sheathed X+A -> direct draw burst')
      elseif pad.x_p and not pad.a_down then
        local idle_gate = still_state and stick <= 2
          and g.sheathed_no_stick >= 30.0
        if idle_gate then
          rm.log('info', 'accel-axe-gauge: sheathed X idle -> draw only')
        else
          start_draw_attack(actor, 3, 'draw-slash')
          rm.log('info', 'accel-axe-gauge: sheathed X -> direct draw slash')
        end
      end
    end
    return
  end
  g.draw_chord_pending = nil
  g.draw_chord_ttl = 0.0
  g.sheathed_r_hold = 0.0

  local cmd = g.buf_cmd

  -- Source 1440 draw slash allows a short completion into the draw burst or
  -- draw jet dash while the opening clip is still in its first ten frames.
  -- This is what lets an X press followed by A a frame or two later become
  -- X+A, without delaying the plain X draw attack by a chord window.
  if g.move == 3 and frame < 10.0 and pad.x_down and pad.a_down then
    local target = pad.r_down and 80 or 21
    local kind = target == 80 and 'draw-slash-jetdash' or 'draw-slash-burst'
    if start_content_move(actor, target, kind) then
      g.buf_cmd = 'none'
      g.buf_ttl = 0.0
      return
    end
  end

  if move == nil then
    -- The Air Dash Slash action stays alive in its falling sub-phase
    -- until touchdown, so R/A remain available after clip completion.  The
    -- official content controller instead returns the hunter to GU's native
    -- 4:14 fall here.  Preserve only that hand-off: R repeats the air dash
    -- (10 Fuel), A enters 1409 (30 Fuel), and all other inputs wait.  Landing
    -- changes the native action and clears the flag/buffers, so none of this
    -- can become a ground attack.
    if g.air_dash_fall_followthrough
        and (group ~= 4 or action_no ~= 14) then
      g.air_dash_fall_followthrough = false
      g.air_charge_stage = 0
      g.air_charge_bonus_pct = 0
    end
    if g.air_dash_fall_followthrough then
      if pad.r_p and not pad.b_down and not g.air_dash_limit_lockout then
        g.buf_cmd = 'none'
        g.buf_ttl = 0.0
        g.air_r_buffer = true
        rm.log('info', string.format(
          'accel-axe-gauge: AIR R BUFFERED (native fall) actor=%08x frame=%.1f count=%d',
          actor, frame, g.air_dash_count or 0))
      end
      if pad.a_p or cmd == 'a' or cmd == 'backavoid' then
        g.air_a_buffer = true
      end
      -- The official content roots 26 (button r) and 115 (button a) own the
      -- actual entry from native falling.  They must be started through the
      -- stock controller so it creates its own Running record and calls
      -- start_airborne_weapon_state; a bare Lua action-change call cannot.
      -- The dispatch hook below makes the buffered button visible to them.
      return
    end
    -- A normal ledge/step drop uses GU's native falling action rather than
    -- one of this mod's airborne content moves.  X, A and R+X must still
    -- select the same three XR aerial attacks as a Jet Jump.  The stock
    -- controller only creates the Running record and airborne weapon state
    -- when its own root button is visible, so buffer the intent and let the
    -- dispatch hook expose exactly one matching root (30, 115 or 26).
    if drawn and group == 4 and (action_no == 14 or action_no == 23)
        and read_u8(actor + 9477) == 2 then
      local r_any = pad.r_down or pad.r_p
      local x_any = pad.x_down or pad.x_p
      local y_any = pad.y_down or pad.y_p
      local target = nil
      if (r_any and (pad.x_p or pad.y_p))
          or (pad.r_p and (x_any or y_any)) then
        target = 'dash'
      elseif pad.a_p then
        target = 'hover'
      elseif pad.x_p then
        target = 'slash'
      end
      if target then
        g.ledge_air_attack = target
        g.buf_cmd = 'none'
        g.buf_ttl = 0.0
        rm.log('info', string.format(
          'accel-axe-gauge: LEDGE AIR BUFFERED target=%s action=%04x:%04x seen=%.0f actor=%08x',
          target, group, action_no, frame, actor))
      end
      return
    end
    if not is_free_drawn(group, action_no) then return end
    -- Resolve the dedicated roll pre-input first.  After a roll, X is
    -- X2 (not X1), hold A is A1 and tap A is A2; the same list also allows
    -- special charge, dash, back-avoid and jet-jump pre-inputs.
    if g.roll_cmd ~= 'none' then
      local roll_cmd = g.roll_cmd
      local roll_target, roll_kind
      if roll_cmd == 'x' then
        roll_target, roll_kind = 1, 'roll-x2'
      elseif roll_cmd == 'xa' or roll_cmd == 'spin' then
        roll_target, roll_kind = 10, 'roll-spin'
      elseif roll_cmd == 'backavoid' then
        roll_target, roll_kind = 13, 'roll-back-avoid'
      elseif roll_cmd == 'dashslash' then
        roll_target, roll_kind = 27, 'roll-dash-slash'
      elseif roll_cmd == 'special' then
        roll_target, roll_kind = 66, 'roll-special-charge'
      end
      if roll_target then
        -- Jet-jump has Full Accel height tiers, so resolve it separately.
        if take(roll_target, roll_kind) then
          clear_roll_follow(g)
          return
        end
      elseif roll_cmd == 'jetjump' then
        if jetjump_enabled() and take_jetjump('roll-jet-jump') then
          clear_roll_follow(g)
          return
        end
      end
    end
    if g.roll_pending_a then
      if g.roll_a_hold + 0.001 >= 12.0 then
        if take(4, 'roll-a1') then clear_roll_follow(g); return end
      elseif g.roll_a_released or not pad.a_down then
        if take(5, 'roll-a2') then clear_roll_follow(g); return end
      end
      -- Still inside the hold threshold: wait, never downgrade it to A2.
      if g.roll_pending_a then return end
    end
    if g.roll_dash then
      local charged = g.roll_dash == 'charged' or pad.r_down or pad.r_p
      g.roll_dash = nil
      g.stick_double_ttl = 0.0
      g.stick_tap_ttl = 0.0
      if take(charged and 73 or 70,
          charged and 'roll-charged-dash' or 'roll-jet-dash') then
        clear_roll_follow(g)
        g.jet_dash_charged = charged
        g.jet_dash_stick_idle = 0.0
        return
      end
      clear_roll_follow(g)
    end
    if cmd == 'spin' then
      if take(10, 'spin') then return end
    elseif cmd == 'xa' then
      if g.full_accel then
        if take(68, 'full-accel-xa') then return end
      elseif pad.x_down and pad.a_down and g.xa_hold + 0.001 >= HOLD_FRAMES then
        if take(60, 'charge-xa') then return end
      end
    elseif cmd == 'backavoid' then
      if take(13, 'back-avoid') then return end
    elseif cmd == 'jetjump' then
      if jetjump_enabled() and take_jetjump('jet-jump') then return end
    elseif cmd == 'dashslash' then
      if take(27, 'dash-slash') then return end
    elseif cmd == 'a' then
      if take(4, 'a1') then return end
    elseif cmd == 'x' then
      if take(0, 'x1') then return end
    end
    -- L2+R2 is the sole special-charge entry.  Y may be pre-held to
    -- select reverse mode; X/A/B on ZL take higher priority.
    if special_charge_chord(pad) and not g.special_charge_rearm_lock
        and not pad.r_down
        and not pad.a_down and not pad.x_down and not pad.b_down then
      if take(66, 'special-charge') then return end
    end
    if take_double_dash() then return end
    -- Select/Minus toggles Full Accel in neutral.  This is the game's
    -- logical Minus button exposed by the host input API, not a per-pad
    -- face-button remap.
    if pad.minus_p and not pad.zl_down then
      try_toggle_full_accel(g, actor)
    end
    return
  end

  -- The draw phases are real content/action IDs for hit, audio and FX
  -- selection; input rules use the regular action they continue from.
  -- Keep g.move/state.move on the real ID for those selectors.
  move = logic_move_of(move)
  local raw_b_roll = pad.b_p and not pad.r_down and not pad.r_p
    and not pad.y_down and not pad.zl_down
  local roll_min = ROLL_CANCEL_MIN_FRAME[move]
  if (cmd == 'roll' or (raw_b_roll and ROLL_CANCEL_RAW_B[move]))
      and roll_min ~= nil and frame >= roll_min then
    if raw_b_roll and (move == 112 or move == 114) then
      -- Special-charge B cancel locks re-entry until both ZL and ZR are
      -- released, while the roll itself still succeeds.
      g.special_charge_rearm_lock = true
    end
    if try_roll_cancel(actor, move) then return end
  end
  if (move == 71 or move == 81) and pad.y_p
      and not pad.r_down and not pad.r_p and not pad.zl_down then
    if try_moving_sheathe(actor, move) then return end
  end

  if move == 0 then
    if frame < 12.0 and g.move ~= 3 and pad.x_down and pad.a_down
        and not pad.r_down and g.xa_hold + 0.001 >= HOLD_FRAMES then
      if take(60, 'chain-charge-neutral') then return end
    end
    if cmd == 'spin' and frame >= 48.0 then
      if take(10, 'spin') then return end
    end
    if cmd == 'jetjump' and frame >= 48.0 and jetjump_enabled() then
      if take_jetjump('jet-jump') then return end
    end
    if frame >= 48.0 then
      if take_double_dash() then return end
      if g.full_accel and cmd == 'xa' then
        if take(68, 'full-accel-xa') then return end
      end
      if cmd == 'backavoid' then
        if take(13, 'back-avoid') then return end
      end
      if cmd == 'dashslash' then
        if take(27, 'dash-slash') then return end
      end
      if cmd == 'x' and not x_still and frame < 72.0 then
        if take(1, 'x2') then return end
      end
    end
    return
  end

  if X2_FAMILY[move] then
    if cmd == 'spin' and frame >= 50.0 then
      if take(10, 'spin') then return end
    end
    if cmd == 'jetjump' and frame >= 50.0 and jetjump_enabled() then
      if take_jetjump('jet-jump') then return end
    end
    if frame >= 50.0 and frame < 99.0 then
      if cmd == 'backavoid' then
        if take(13, 'back-avoid') then return end
      end
      if cmd == 'dashslash' and frame >= 58.0 then
        if take(27, 'dash-slash') then return end
      end
      if cmd == 'x' and frame >= 58.0 and frame < 88.0 and not x_still then
        local target = 2
        if frame >= 74.0 then target = 29 end
        if take(target, 'x3') then return end
      end
      if frame >= 64.0 then
        if take_double_dash() then return end
      end
    elseif frame >= 99.0 then
      if take_double_dash() then return end
      if cmd == 'backavoid' then
        if take(13, 'back-avoid') then return end
      end
      if cmd == 'dashslash' then
        if take(27, 'dash-slash') then return end
      end
    end
    return
  end

  if X3_FAMILY[move] then
    if cmd == 'spin' and frame >= 88.0 then
      if take(10, 'spin') then return end
    end
    if cmd == 'jetjump' and frame >= 88.0 and jetjump_enabled() then
      if take_jetjump('jet-jump') then return end
    end
    if frame >= 88.0 then
      if take_double_dash() then return end
      if cmd == 'backavoid' then
        if take(13, 'back-avoid') then return end
      end
      if cmd == 'dashslash' then
        if take(27, 'dash-slash') then return end
      end
      if cmd == 'a' and not a_still then
        if take_a2(0, 'a2') then return end
      end
    end
    return
  end

  if move == 4 or move == 111 then
    if frame < 12.0 and pad.x_down and pad.a_down and not pad.r_down
        and g.xa_hold + 0.001 >= HOLD_FRAMES then
      g.a1_charge_credit = true
      if take(60, 'a1-chain-charge') then return end
      g.a1_charge_credit = false
    end
    if cmd == 'spin' and frame >= 60.0 then
      if take(10, 'spin') then return end
    end
    if cmd == 'jetjump' and frame >= 60.0 and jetjump_enabled() then
      if take_jetjump('jet-jump') then return end
    end
    if frame >= 60.0 then
      if take_double_dash() then return end
      if cmd == 'backavoid' then
        if frame >= 148.0 and take(13, 'back-avoid') then return end
      end
      if cmd == 'dashslash' then
        if take(27, 'dash-slash') then return end
      end
      if g.full_accel and cmd == 'xa' then
        if take(68, 'full-accel-xa') then return end
      end
      if a_chain_ready then
        -- A1 hold-A soft-blends into A2: blend 4 before f88 and
        -- blend 8 from f88 onward, with next_action_speed 1.2 on both.
        local target = (frame < 88.0) and 123 or 124
        if take(target, 'a2') then return end
      end
      if cmd == 'x' and frame >= 70.0 and frame < 92.0 and not x_still then
        if take(28, 'x2-bridge') then return end
      end
      if cmd == 'a' and not a_still then
        if take_a2(0, 'a2') then return end
      end
    end
    return
  end

  if move == 5 or move == 123 or move == 124 then
    if cmd == 'spin' and frame >= 64.0 then
      if take(10, 'spin') then return end
    end
    if cmd == 'jetjump' and frame >= 64.0 and jetjump_enabled() then
      if take_jetjump('jet-jump') then return end
    end
    if frame >= 64.0 then
      if take_double_dash() then return end
      if cmd == 'backavoid' then
        if take(13, 'back-avoid') then return end
      end
      if cmd == 'dashslash' then
        if take(27, 'dash-slash') then return end
      end
      if pad.x_down and pad.a_down and g.xa_hold + 0.001 >= 12.0 then
        if take(65, 'charge-a2') then
          g.uppercut_charge = true
          return
        end
      end
      if cmd == 'a' and frame >= 146.0 and not a_still then
        if take(4, 'a1') then return end
      end
    end
    return
  end

  if move == 10 then
    if frame >= 104.0 then
      if cmd == 'spin' then
        if take(10, 'hyper-spin') then return end
      end
      if take_double_dash() then return end
      if g.full_accel and cmd == 'xa' then
        if take(68, 'full-accel-xa') then return end
      end
      if cmd == 'backavoid' then
        if take(13, 'back-avoid') then return end
      end
      if cmd == 'dashslash' then
        if take(27, 'dash-slash') then return end
      end
      if cmd == 'a' and not a_still then
        if take_a2(0, 'a2') then return end
      end
      if cmd == 'x' then
        if take(1, 'x2') then return end
      end
    end
    return
  end

  if move == 13 then
    if cmd == 'spin' and frame >= 76.0 then
      if take(10, 'spin') then return end
    end
    if cmd == 'jetjump' and frame >= 76.0 and jetjump_enabled() then
      if take_jetjump('jet-jump') then return end
    end
    if frame >= 76.0 then
      if take_double_dash() then return end
      if cmd == 'a' or a_hold_ready then
        if take(4, 'a1') then return end
      end
      if cmd == 'x' then
        if take(75, 'back-avoid-lunge') then return end
      end
    end
    return
  end

  if move == 18 then
    if cmd == 'spin' and frame >= 64.0 then
      if take(10, 'full-accel-spin') then return end
    end
    if cmd == 'jetjump' and frame >= 64.0 and jetjump_enabled() then
      if take_jetjump('jet-jump') then return end
    end
    if frame >= 64.0 then
      if take_double_dash() then return end
      if cmd == 'dashslash' then
        if take(27, 'dash-slash') then return end
      end
      if cmd == 'x' then
        if take(0, 'x1') then return end
      end
    end
    return
  end

  if move == 31 or move == 32 then
    -- 1401@40 landing recovery opens these derivations from frame 48 on
    -- both the hit and miss landings.
    if frame >= 48.0 then
      if cmd == 'spin' then
        if take(10, 'air-land-spin') then return end
      end
      if take_double_dash() then return end
      if cmd == 'backavoid' then
        if take(13, 'air-land-back-avoid') then return end
      elseif cmd == 'dashslash' then
        if take(27, 'air-land-ground-slash') then return end
      elseif cmd == 'jetjump' then
        if jetjump_enabled() and take_jetjump('air-land-jet-jump') then return end
      elseif cmd == 'a' then
        if take(4, 'air-land-a1') then return end
      elseif cmd == 'x' and not x_still then
        if take(1, 'air-land-x2') then return end
      end
    end
    return
  end

  -- Air Burst dive landing (51 -> 52): its recovery owns the air-A table's
  -- X -> X2, hold A -> A1 and tap A -> A2 follow-ups.  The recovery gate
  -- matches the existing 52 roll-cancel gate.
  if move == 26 or move == 110 then
    -- Air Dash Slash queues A (or R+A, which is also the Air Burst chord)
    -- until frame 38, then enters 1409 hover in mid-air.  The stock R
    -- repeat branch is evaluated earlier in the dispatch hook.
    if pad.a_p or cmd == 'a' or cmd == 'backavoid' then
      g.air_a_buffer = true
    end
    return
  end

  if move == 115 or move == 51 then
    -- A double-flick Jet Dash / Charged Dash is pre-input while the Air
    -- Burst hover or dive is running, then fires it when landing recovery
    -- opens.  No airborne dash starts directly from these phases.
    if (g.stick_double_ttl or 0.0) > 0.0 then
      local charged = pad.r_down or pad.r_p
      g.burst_fall_dash_buf = charged and 2 or 1
      g.stick_double_ttl = 0.0
      g.stick_tap_ttl = 0.0
      rm.log('info', string.format(
        'accel-axe-gauge: AIR BURST pre-dash buffered mode=%d move=%d',
        g.burst_fall_dash_buf, move))
    end
    return
  end

  if move == 52 then
    if (g.stick_double_ttl or 0.0) > 0.0 then
      local charged = pad.r_down or pad.r_p
      g.burst_fall_dash_buf = charged and 2 or 1
      g.stick_double_ttl = 0.0
      g.stick_tap_ttl = 0.0
    end
    if frame >= 58.0 then
      if cmd == 'a' then
        if take_a2(0, 'air-burst-land-a2') then return end
      end
    end
    if frame >= 74.0 then
      if g.burst_fall_dash_buf and g.burst_fall_dash_buf ~= 0 then
        local charged = g.burst_fall_dash_buf == 2
        g.burst_fall_dash_buf = 0
        if take(charged and 73 or 70,
            charged and 'air-burst-precharged-dash' or 'air-burst-predash') then
          g.jet_dash_charged = charged
          g.jet_dash_stick_idle = 0.0
          return
        end
      end
      if cmd == 'spin' then
        if take(10, 'air-burst-land-spin') then return end
      elseif cmd == 'backavoid' then
        if take(13, 'air-burst-land-back-avoid') then return end
      elseif cmd == 'jetjump' then
        if jetjump_enabled() and take_jetjump('air-burst-land-jet-jump') then return end
      elseif cmd == 'dashslash' then
        if take(27, 'air-burst-land-dash-slash') then return end
      elseif cmd == 'x' then
        if take(1, 'air-burst-land-x2') then return end
      end
    end
    return
  end

  -- 1027 Jet Dash Brake recovery.  These open at frame 24.
  if move == 72 then
    if frame >= 24.0 then
      if cmd == 'spin' then
        if take(10, 'brake-spin') then return end
      end
      if take_double_dash() then return end
      if cmd == 'backavoid' then
        if take(13, 'brake-back-avoid') then return end
      elseif cmd == 'jetjump' then
        if take_jetjump('brake-jet-jump') then return end
      elseif cmd == 'dashslash' then
        if take(27, 'brake-dash-slash') then return end
      elseif cmd == 'a' then
        if take(4, 'brake-a1') then return end
      elseif cmd == 'x' then
        if take(0, 'brake-x1') then return end
      end
    end
    return
  end

  -- 1023 landings.  Jet Jump landing opens at f20 (X -> X1); Air Dash
  -- landing opens at f10 (X -> X2).  Roll is handled by the global table.
  if move == 16 or move == 38 then
    local min_frame = (move == 38) and 10.0 or 20.0
    if frame >= min_frame then
      if cmd == 'spin' then
        if take(10, 'air-dash-land-spin') then return end
      end
      if take_double_dash() then return end
      if cmd == 'backavoid' then
        if take(13, 'air-dash-land-back-avoid') then return end
      elseif cmd == 'jetjump' then
        if take_jetjump('air-dash-land-jet-jump') then return end
      elseif cmd == 'dashslash' then
        if take(27, 'air-dash-land-dash-slash') then return end
      elseif cmd == 'a' then
        if take(4, 'air-dash-land-a1') then return end
      elseif cmd == 'x' then
        if move == 38 then
          if take(1, 'air-dash-land-x2') then return end
        else
          if take(0, 'jet-land-x1') then return end
        end
      end
    end
    return
  end

  if move == 27 then
    if cmd == 'spin' and frame >= 38.0 then
      if take(10, 'spin') then return end
    end
    if cmd == 'jetjump' and frame >= 38.0 and jetjump_enabled() then
      if take_jetjump('jet-jump') then return end
    end
    if frame >= 38.0 then
      if frame >= 48.0 and cmd == 'dashslash'
          and (g.ground_dash_chain or 0) < 2 then
        local repeat_target = (g.move == 27) and 119 or 27
        if take(repeat_target, 'ground-dash-repeat') then return end
      end
      if take_double_dash() then return end
      if cmd == 'backavoid' then
        if take(13, 'back-avoid') then return end
      end
      if cmd == 'x' then
        if take(1, 'x2') then return end
      end
      if cmd == 'a' or a_hold_ready then
        if take_a2(0, 'a2') then return end
      end
    end
    return
  end

  -- The two large finishers recover into the same non-dash follow-ups:
  -- X -> X2, hold A -> A1, tap A -> A2, plus X+A and the common R chords.
  -- Windows match the existing roll-cancel recovery gates (152 / 200).
  if move == 62 or move == 68 then
    -- Roll opens at 152 for Full Burst through the global roll entry; every
    -- other Full Burst exit opens at 172.  Spinning Burst opens all exits at 200.
    local recovery = (move == 62) and 172.0 or 200.0
    if frame >= recovery then
      if cmd == 'spin' then
        if take(10, 'finisher-spin') then return end
      end
      if take_double_dash() then return end
      if cmd == 'backavoid' then
        if take(13, 'finisher-back-avoid') then return end
      elseif cmd == 'jetjump' then
        if jetjump_enabled() and take_jetjump('finisher-jet-jump') then return end
      elseif cmd == 'dashslash' then
        if take(27, 'finisher-dash-slash') then return end
      elseif move == 68 and cmd == 'a' then
        if take_a2(0, 'finisher-a2') then return end
      elseif move == 68 and cmd == 'x' then
        if take(1, 'finisher-x2') then return end
      end
    end
    return
  end

  if DASH_SLASH_FAMILY[move] then
    if frame >= 54.0 then
      if g.auto_charge_armed then
        g.auto_charge_armed = false
        g.auto_charge_pending = true
  g.dash_attack_bonus_pct = 12
        if take(60, 'auto-charge') then return end
        g.auto_charge_pending = false
        g.dash_attack_bonus_pct = nil
      end
      if frame >= 58.0 and frame <= 72.0 and cmd == 'xa'
          and (g.xa_hold or 0.0) > 0.0 then
        if take(60, 'dash-slash-charge') then return end
      end
      if cmd == 'backavoid' then
        if take(13, 'back-avoid') then return end
      end
      if cmd == 'jetjump' and jetjump_enabled() then
        if take_jetjump('jet-jump') then return end
      end
      if cmd == 'dashslash' then
        if take(27, 'dash-slash') then return end
      end
      if cmd == 'spin' then
        if take(10, 'dash-slash-spin') then return end
      end
      if cmd == 'a' and not a_still then
        if take(4, 'a1') then return end
      end
      if cmd == 'x' and not x_still then
        if frame <= 98.0 then
          local target = 20
          if frame >= 76.0 then target = 107 end
          if take(target, 'dash-x2') then return end
        else
          if take(0, 'x1') then return end
        end
      end
      if take_double_dash() then return end
    end
    return
  end

  if move == 70 or move == 73 or move == 109 then
    if move == 70 then
      if frame >= 20.0 then
        if cmd == 'spin' or cmd == 'xa' then
          if take_dash_attack(74, 'dash-start-spin') then return end
        elseif cmd == 'backavoid' then
          if take(13, 'dash-start-back-avoid') then return end
        elseif cmd == 'jetjump' then
          if take_jetjump('dash-start-jet-jump') then return end
        elseif cmd == 'a' then
          if take_dash_attack(74, 'dash-start-spin') then return end
        elseif cmd == 'x' then
        if take_dash_attack(75, 'dash-start-slash') then return end
        end
      end
    else
      -- Charged Dash Start (1028) has immediate cancels from frame 0.  Plain
      -- A and plain X are deliberately absent; only the R release/repress
      -- auto-charge path below can create a dash slash.
      if cmd == 'spin' or cmd == 'xa' then
        if take_dash_attack(74, 'dash-start-spin') then return end
      elseif cmd == 'backavoid' then
        if take(13, 'dash-start-back-avoid') then return end
      elseif cmd == 'jetjump' then
        if take_jetjump('dash-start-jet-jump') then return end
      elseif cmd == 'dashslash' then
        if take_dash_attack(27, 'dash-start-ground-slash') then return end
      end
      if not pad.r_down and not pad.r_p then
        g.r_released_since_entry = true
      end
      if frame >= 36.0 and g.r_released_since_entry and pad.r_p
          and not pad.a_down and not pad.b_down and not pad.x_down then
        g.auto_charge_armed = true
        if take_dash_attack(75,
            'charged-dash-r-auto-charge') then
          return
        end
        g.auto_charge_armed = false
      end
    end
    local threshold = (move == 73 or move == 109) and 70.0 or 50.0
    if frame >= threshold then
      g.jet_dash_charged = (move == 73 or move == 109)
      g.jet_dash_stick_idle = 0.0
      if stick_active then
        local target = (move == 73 or move == 109) and 81 or 71
        if take(target, 'jet-dash-loop') then return end
      else
        if take(72, 'jet-dash-brake') then return end
      end
    end
    return
  end

  if move == 71 or move == 81 then
    g.jet_dash_loop_time = g.jet_dash_loop_time + frames
    if move == 71 then
      g.rate_override = dash_rate_for(g, frame) * speed_rate(g)
    end
    if move == 81 then
      if not tick_charged_dash(g, frames) then
        g.dash_charge_active = false
        if take(72, 'jet-dash-brake') then return end
      end
    end
    if not g.dash_charge_active then
      local a_tap = (cmd == 'a')
      local a_held_start = g.jet_dash_loop_time < 6.0 and pad.a_down
        and not pad.x_down and not pad.r_down
      local spin_chord = (cmd == 'spin' or cmd == 'xa')
      if (a_tap or a_held_start) and not spin_chord
          and g.overheat <= 0.0 and g.fuel > 0.001 then
        g.dash_charge_active = true
        g.dash_charge_timer = 0.0
        g.dash_charge_fuel_spent = 0.0
        g.dash_charge_stage = 0
        g.dash_charge_opened = false
        g.buf_cmd = 'none'
        g.buf_ttl = 0.0
        rm.log('info', 'accel-axe-gauge: DASH_CHARGE start')
      end
    end
    if g.dash_charge_active then
      local jetjump_chord = (pad.b_p and (pad.r_down or pad.r_p))
        or (pad.r_p and (pad.b_down or pad.b_p))
      g.dash_charge_timer = math.min(300.0, g.dash_charge_timer + frames)
      if pad.x_p then
        local stage = math.min(3, g.dash_charge_stage)
        g.dash_charge_active = false
        g.dash_release_mult = DASH_CHARGE_SPIN_MULT[stage + 1] or 100
        g.dash_release_blue = stage >= 1
        g.release_stage_pending = stage
        if take_dash_attack(74, 'dash-charge-spin') then return end
        g.dash_release_mult = nil
        g.dash_release_blue = false
        g.release_stage_pending = nil
        return
      elseif jetjump_chord or cmd == 'jetjump' then
        local stage = math.min(3, g.dash_charge_stage)
        local bonus = g.jet_dash_charged and 12 or 0
        if take_jetjump('dash-charge-jet-jump') then
          g.air_charge_stage = stage
          g.air_charge_bonus_pct = bonus
          return
        end
        g.dash_charge_active = false
        return
      elseif not pad.a_down then
        local stage = math.min(3, g.dash_charge_stage)
        g.dash_charge_active = false
        if g.dash_charge_timer < 6.0 and not g.dash_charge_opened then
          -- A short A tap in the 1026 loop is the MIT upstream Spinning
          -- Combo entry; a held A enters this port's Dash Charge extension.
          if take_dash_attack(74, 'dash-a-tap-spin') then return end
          g.dash_attack_bonus_pct = nil
          return
        end
        g.dash_release_mult = DASH_CHARGE_A2_MULT[stage + 1] or 100
        g.dash_release_blue = stage >= 1
        if take_dash_attack(a2_variant_for_stage(stage), 'dash-charge-a2') then return end
        g.dash_release_mult = nil
        g.dash_release_blue = false
        return
      elseif g.dash_charge_timer >= 6.0 then
        if not g.dash_charge_opened then
          g.dash_charge_opened = true
          rm.log('info', 'accel-axe-gauge: DASH_CHARGE opened')
          if fx and fx.sync_dash_charge then
            fx.sync_dash_charge(g.actor, true, g.dash_charge_stage)
          end
        end
        local drained = tick_dash_charge(g, frames)
        g.dash_charge_fuel_spent = g.dash_charge_fuel_spent + drained
        local next_stage = 0
        if g.dash_charge_fuel_spent >= 12.0 then next_stage = 3
        elseif g.dash_charge_fuel_spent >= 8.0 then next_stage = 2
        elseif g.dash_charge_fuel_spent >= 4.0 then next_stage = 1 end
        if next_stage > g.dash_charge_stage then
          g.dash_charge_stage = next_stage
          rm.log('info', string.format(
            'accel-axe-gauge: DASH_CHARGE stage=%d spent=%.2f fuel=%.1f',
            next_stage, g.dash_charge_fuel_spent, g.fuel))
          if fx and fx.sync_dash_charge then
            fx.sync_dash_charge(g.actor, true, g.dash_charge_stage)
          end
        end
      end
    end
    if not g.dash_charge_active then
      if cmd == 'spin' then
        if take_dash_attack(74, 'dash-spin') then return end
      elseif cmd == 'dashslash' then
        if take_dash_attack(27, 'dash-ground-slash') then return end
      elseif cmd == 'backavoid' then
        if take(13, 'dash-back-avoid') then return end
      elseif cmd == 'jetjump' then
        if take_jetjump('dash-jet-jump') then return end
      elseif cmd == 'x' then
        if take_dash_attack(75, 'dash-slash') then return end
      elseif cmd == 'a' or cmd == 'roll' then
        -- A was not affordable for Dash Charge; consume it so it cannot
        -- turn into a late A1 after the dash ends.  B/roll is not wired yet.
        g.buf_cmd = 'none'
        g.buf_ttl = 0.0
      end
    end
    -- R pivot: a clean R press and release within 28 frames enters 76 for
    -- 4 mobility.  The charged-dash extension uses its own shorter hold and
    -- carries its stage/timer/flame through 76/77/78.
    local r_clean = pad.r_p and not pad.x_down
      and (g.dash_charge_active or not pad.a_down)
      and not pad.b_down and not pad.y_down and not pad.zl_down
      if g.r_pivot_armed then
        local face = pad.x_down or pad.b_down
          or pad.y_down or pad.zl_down
          or (pad.a_down and not g.dash_charge_active)
        if face then
          g.r_pivot_armed = false
          g.r_pivot_hold = 0.0
        elseif pad.r_down then
          g.r_pivot_hold = g.r_pivot_hold + frames
          if g.jet_dash_charged and g.r_pivot_hold >= 6.0 then
            g.r_pivot_armed = false
            g.r_pivot_hold = 0.0
            g.auto_charge_armed = true
            if take_dash_attack(75, 'dash-r-slash') then return end
            g.auto_charge_armed = false
          end
        else
          g.r_pivot_armed = false
          g.r_pivot_hold = 0.0
          if g.jet_dash_charged then
            g.auto_charge_armed = true
            if take_dash_attack(75, 'dash-r-slash') then return end
            g.auto_charge_armed = false
          elseif g.r_pivot_hold <= 28.0 then
            g.preserve_dash_charge = g.dash_charge_active
            g.buf_cmd = 'none'
            g.buf_ttl = 0.0
            if take(76, 'dash-pivot') then return end
            g.preserve_dash_charge = false
          end
        end
      elseif r_clean then
        g.r_pivot_armed = true
        g.r_pivot_hold = 0.0
      end
    if stick_active then
      g.jet_dash_stick_idle = 0.0
    else
      g.jet_dash_stick_idle = g.jet_dash_stick_idle + frames
    end
    if g.jet_dash_stick_idle >= 6.0 then
      g.dash_charge_active = false
      g.dash_release_mult = nil
      if take(72, 'jet-dash-brake') then return end
    end
    if frame >= 21.0 then
      local target = (move == 81) and 81 or 71
      if take(target, 'jet-dash-loop') then return end
    end
    return
  end

  if move == 77 then
    if frame >= 22.0 then
      g.jet_dash_charged = true
      g.preserve_dash_charge = g.dash_charge_active
      if take(78, 'charged-pivot-end') then return end
      g.preserve_dash_charge = false
    end
    return
  end

  if move == 76 or move == 78 then
    if move == 76 and not g.jet_dash_charged then
      local allow_r = not pad.b_down and not pad.x_down
        and (g.dash_charge_active or not pad.a_down)
      if frame >= 38.0 and pad.r_down and allow_r then
        g.pivot_r_hold = math.min(60.0, (g.pivot_r_hold or 0.0) + frames)
      else
        g.pivot_r_hold = 0.0
      end
      if g.jet_dash_charged and frame >= 44.0 and pad.r_down and allow_r
          and g.pivot_r_hold >= 18.0 then
        g.pivot_r_hold = 0.0
        g.preserve_dash_charge = g.dash_charge_active
        g.jet_dash_charged = true
        g.buf_cmd = 'none'
        g.buf_ttl = 0.0
        if take(77, 'charged-pivot-repeat') then return end
        g.preserve_dash_charge = false
        g.jet_dash_charged = false
      elseif frame >= 44.0 and pad.r_p and allow_r then
        g.pivot_r_hold = 0.0
        g.preserve_dash_charge = g.dash_charge_active
        g.buf_cmd = 'none'
        g.buf_ttl = 0.0
        local repeat_target = (g.move == 76) and 120 or 76
        if take(repeat_target, 'pivot-repeat') then return end
        g.preserve_dash_charge = false
      end
    end
    if g.dash_charge_active then
      if pad.x_p and not pad.zl_down then
        g.pivot_dc_queued = 2
      elseif not pad.a_down and (g.pivot_dc_queued or 0) == 0 then
        g.pivot_dc_queued = 1
      end
      if pad.a_down and g.overheat <= 0.0 and g.fuel > 0.001 then
        if not g.dash_charge_opened then
          g.dash_charge_opened = true
          rm.log('info', 'accel-axe-gauge: DASH_CHARGE opened (pivot)')
          if fx and fx.sync_dash_charge then
            fx.sync_dash_charge(g.actor, true, g.dash_charge_stage)
          end
        end
        local drained = tick_dash_charge(g, frames)
        g.dash_charge_fuel_spent = g.dash_charge_fuel_spent + drained
        local next_stage = 0
        if g.dash_charge_fuel_spent >= 12.0 then next_stage = 3
        elseif g.dash_charge_fuel_spent >= 8.0 then next_stage = 2
        elseif g.dash_charge_fuel_spent >= 4.0 then next_stage = 1 end
        if next_stage > g.dash_charge_stage then
          g.dash_charge_stage = next_stage
          rm.log('info', string.format(
            'accel-axe-gauge: DASH_CHARGE stage=%d spent=%.2f fuel=%.1f (pivot)',
            next_stage, g.dash_charge_fuel_spent, g.fuel))
          if fx and fx.sync_dash_charge then
            fx.sync_dash_charge(g.actor, true, g.dash_charge_stage)
          end
        end
      end
      if frame >= 44.0
          and ((g.pivot_dc_queued or 0) ~= 0 or not pad.a_down) then
        local stage = math.min(3, g.dash_charge_stage)
        local want_spin = g.pivot_dc_queued == 2
        g.dash_charge_active = false
        g.dash_charge_opened = false
        g.pivot_dc_queued = 0
        if want_spin then
          g.dash_release_mult = DASH_CHARGE_SPIN_MULT[stage + 1] or 100
          g.dash_release_blue = stage >= 1
          g.release_stage_pending = stage
          if take_dash_attack(74, 'pivot-dash-spin') then return end
          g.dash_release_mult = nil
          g.dash_release_blue = false
          g.release_stage_pending = nil
        else
          g.dash_release_mult = DASH_CHARGE_A2_MULT[stage + 1] or 100
          g.dash_release_blue = stage >= 1
          if g.jet_dash_charged then g.dash_attack_bonus_pct = 12 end
          if take(a2_variant_for_stage(stage), 'pivot-dash-a2') then return end
          g.dash_release_mult = nil
          g.dash_attack_bonus_pct = nil
          g.dash_release_blue = false
        end
      end
    end
    if frame >= 24.0 then
      if (cmd == 'spin' or cmd == 'a') and not g.dash_charge_active then
        if take_dash_attack(74, 'pivot-spin') then return end
      elseif cmd == 'backavoid' then
        if take(13, 'pivot-back-avoid') then return end
      elseif cmd == 'jetjump' then
        if take_jetjump('pivot-jet-jump') then return end
      elseif cmd == 'x' and not g.dash_charge_active then
        if take_dash_attack(75, 'pivot-slash') then return end
      end
    end
    if frame >= 62.0 then
      if stick_active then
        local target = g.jet_dash_charged and 81 or 71
        if take(target, 'pivot-to-loop') then return end
      else
        if take(72, 'pivot-brake') then return end
      end
    end
    return
  end

  if move == 112 or move == 114 then
    -- Special Charge (L2+R2 held) keeps its 1419 loop alive by restarting
    -- the content phase before its stock `next`.  A held Y during startup
    -- latches reverse mode; after the startup phase, X/A/B interrupt and
    -- R1 at full charge converts to Spinning Burst.  Releasing both charge
    -- buttons after six logical frames releases Full Burst for 30 Fuel.
    local holding_special = pad.zl_down and pad.zr_down
    if not holding_special and g.charge_loop_timer >= 6.0 then
      if take(62, 'special-charge-release') then return end
    end
    if pad.b_p and not pad.r_down then
      g.special_charge_rearm_lock = true
      if try_roll_cancel(actor, move) then return end
    end
    if pad.x_p and not pad.r_down then
      if take(67, 'special-charge-x3') then return end
    end
    if pad.a_p and not pad.r_down then
      if take(111, 'special-charge-a1') then return end
    end
    if g.charge_full_ready and pad.r_p then
      if take(68, 'special-charge-spinning-burst') then return end
    end
    if holding_special then
      local restart_at = (move == 112) and 54.0 or 27.0
      if frame >= restart_at then
        -- Alternate the two short 1419 clips so the stock controller sees a
        -- real action change.  Re-entering the same custom slot directly
        -- leaves the private weapon state instead of restarting it.
        local next_loop = (move == 112) and 114 or 112
        if take(next_loop, 'special-charge-loop') then return end
      end
    end
    return
  end

  if move == 61 or move == 113 or move == 125 or move == 126 then
    if pad.r_p and not pad.zl_down then
      if take(10, 'charge-cancel-spin') then return end
    end
    if spinning_burst_eligible(g) then
      if pad.zr_down then
        g.charge_zr_hold = math.min(60.0, (g.charge_zr_hold or 0.0) + frames)
        if g.charge_zr_hold >= 30.0 then g.charge_zr_convert = true end
      else
        g.charge_zr_hold = 0.0
      end
    end
    if g.charge_active and g.charge_auto_release then
      -- Charged-Dash auto charge: release at full charge, or on an X/A press
      -- after 14 logical frames.  R/R2 at full still primes Spinning Burst.
      -- The carried +12% was captured at move 60's entry and is applied by
      -- action_start to the final release.
      local eligible = g.charge_full_ready and spinning_burst_eligible(g)
      if eligible and g.charge_zr_convert then
        prime_spinning_burst(g, 'auto-charge')
      end
      local should_unleash = g.charge_full_ready
        or (g.charge_loop_timer >= 14.0 and (pad.x_p or pad.a_p))
      if should_unleash then
        if g.charge_full_ready and g.charge_primed_spin and eligible then
          if take(68, 'spinning-burst') then return end
        end
        if take(62, 'full-burst') then return end
      end
    else
      -- Normal charge: tapping R or ZR at full only primes Spinning Burst.
      -- The release happens when the charge buttons X/A are both let go.
      if g.charge_full_ready and spinning_burst_eligible(g)
          and g.charge_zr_convert then
        prime_spinning_burst(g, 'normal')
      end
      if g.charge_active and g.charge_loop_timer >= 14.0
          and not pad.x_down and not pad.a_down then
        if g.charge_full_ready and g.charge_primed_spin
            and spinning_burst_eligible(g) then
          if take(68, 'spinning-burst') then return end
        end
        if take(62, 'full-burst') then return end
      end
    end
    if (move == 113 or move == 126) and frame >= 26.0
        and (pad.x_down or pad.a_down or g.charge_auto_release) then
      local loop_target = (move == 126) and 125 or 61
      if take(loop_target, 'charge-loop') then return end
    end
    return
  end
end

local art_request, art_poll

local function update_actor(actor, dt, is_helper)
  local group, action_no, frame, drawn, move = read_actor(actor)

  if state.actor ~= actor then
    if fx then fx.stop_all() end
    state = new_state(actor)
    state.active = true
    rm.log('info', string.format(
      'accel-axe-gauge: init actor=%08x fuel=100 accel=0 skill=%d%s',
      actor, state.charge_skill, is_helper and ' helper' or ''))
  end
  state.active = true
  state.air_prev_vy = state.air_vy or 0.0
  state.air_vy = read_f32(actor + 4116)
  if not is_helper then art_request() end
  if fx then fx.prepare() end
  state.group = group
  state.action_no = action_no
  local previous_frame = state.frame
  state.frame = frame
  state.drawn = drawn
  if not is_helper then sync_shared_state(state) end

  -- The native 1:6 transition owns the roll action, but its direct entry
  -- always requests the forward clip.  Re-issue the chosen authored clip at
  -- the first update after the transition (frame 0) so the native action
  -- advances with that clip's directional root motion.  The stamina and
  -- invulnerability clocks are already owned by GU and are not restarted.
  if state.roll_clip_pending then
    if group == 1 and action_no == 6 then
      if frame >= (state.roll_clip_frame or 0.0) then
        if accel_axe_roll_clip_play then
          local bank, actual = accel_axe_roll_clip_play(
            actor, state.roll_clip_pending)
          if bank then
            rm.log('info', string.format(
              'accel-axe-gauge: roll clip applied actor=%08x slot=%d bank=%s actual=%s frame=%.0f',
              actor, state.roll_clip_pending, tostring(bank),
              tostring(actual), frame))
          else
            rm.log('error', string.format(
              'accel-axe-gauge: roll clip failed actor=%08x slot=%d frame=%.0f',
              actor, state.roll_clip_pending, frame))
          end
        else
          rm.log('error', 'accel-axe-gauge: roll clip helper unavailable')
        end
        state.roll_clip_pending = nil
      end
    else
      state.roll_clip_pending = nil
    end
  end

  local key = group * 65536 + action_no
  if key ~= state.key then
    local prev_move = state.move
    state.key = key
    if move ~= nil then
      action_start(state, move, prev_move)
    else
      local prev_move = state.move
      local left_air_dash = prev_move == 26 or prev_move == 110
      state.move = nil
      state.hit_fuel = 0.0
      state.hit_accel = 0.0
      state.air_dash_fall_followthrough = left_air_dash
        and group == 4 and action_no == 14
      if not state.air_dash_fall_followthrough then
        state.air_charge_stage = 0
        state.air_charge_bonus_pct = 0
      end
      if fx then fx.on_idle() end
    end
  elseif move ~= nil then
    if (move == 26 or move == 110) and frame + 0.5 < previous_frame then
      -- A branch from 110 to itself keeps the same action id.  Treat the
      -- visible frame reset as a new action so it spends fuel, takes a fresh
      -- stick direction and resets cue/animation bookkeeping.
      action_start(state, move, move)
    else
      state.move = move
    end
  end

  -- The official 1.0-preview host passes the 60 Hz game step here (about
  -- 1.0), while newer documentation describes seconds.  Accept both: a value
  -- above 0.25 is already in frame units; a small value is seconds.
  local raw_dt = tonumber(dt) or 0.0
  local frames
  if raw_dt > 0.25 then
    frames = clamp(raw_dt, 0.0, 4.0)
  else
    frames = clamp(raw_dt * 60.0, 0.0, 4.0)
  end
  if not logged.dt_sample then
    logged.dt_sample = true
    rm.log('info', string.format(
      'accel-axe-gauge: update dt=%.6f frame_step=%.3f', raw_dt, frames))
  end

  -- Input layer: roots (also while moving), chords, tap/hold and the
  -- per-action derivation rules.  Starts moves through the official
  -- action-change function; the stock controller keeps owning clip/hits/next.
  -- Once the aerial string has landed into a normal drawn locomotion state,
  -- the next R is a fresh input (JetJump or a new air dash), not a rejected
  -- continuation of the old one.
  if (state.air_dash_count or 0) > 0
      and is_free_drawn(group, action_no) then
    state.air_dash_count = 0
    state.air_dash_limit_lockout = false
    state.air_r_buffer = false
  end
  controller_frame(state, actor, group, action_no, frame, drawn, move, frames)
  if state.ledge_air_attack and not (drawn and group == 4
      and (action_no == 14 or action_no == 23)
      and read_u8(actor + 9477) == 2) then
    state.ledge_air_attack = nil
  end
  -- Dash wake layers follow the same age tiers as the MIT upstream
  -- DashSpeed state, including when the loop restarts without an action
  -- change.  steer_jet_dash() above has already advanced dash_age.
  if fx and fx.sync_dash_wake
      and (state.move == 71 or state.move == 81) then
    fx.sync_dash_wake(state.actor, state.dash_age)
  end
  update_sounds(state, move, frame)
  local native_clip = nil
  if group == 1 then
    if action_no == 1 then
      native_clip = 1002
    elseif action_no == 2 then
      native_clip = 1003
    elseif action_no == 3 then
      native_clip = 1009
    elseif action_no == 6 then
      native_clip = 1012
    end
  end
  update_native_sounds(state, native_clip, frame)
  local charging = move ~= nil and is_charge_move(move)
  -- Charge timer / stage machine.  Standard charge advances at 0.8x,
  -- accelerated charge (1418) at 1.2x, and the mod-specific special charge
  -- at 0.75x, scaled by the Full Accel speed rate where applicable.
  if state.charge_active and move ~= nil then
    if move == 125 or move == 126 then
      state.charge_loop_timer = state.charge_loop_timer
        + frames * 1.2 * speed_rate(state) * charge_focus_rate(state)
      update_charge_stage(state)
    elseif is_normal_charge_loop(move) then
      state.charge_loop_timer = state.charge_loop_timer
        + frames * normal_charge_speed(state) * speed_rate(state)
          * charge_focus_rate(state)
      update_charge_stage(state)
    elseif is_special_charge_loop(move) then
      state.charge_loop_timer = state.charge_loop_timer
        + frames * SPECIAL_CHARGE_SPEED * speed_rate(state)
      update_charge_stage(state)
    elseif move == 66 and frame >= 52.0 then
      state.charge_hatch_opened = true
    end
  end
  if state.charge_active and move ~= nil and not state.charge_vfx_open then
    local open = false
    if move == 60 or move == 66 or move == 108 then
      open = frame >= 52.0
    elseif move == 64 or move == 65 then
      open = frame >= 30.0
    elseif is_normal_charge_loop(move) or is_special_charge_loop(move) then
      open = true
    end
    if open then
      state.charge_vfx_open = true
      if state.charge_special then state.charge_hatch_opened = true end
      if fx and fx.sync_charge_open then
        fx.sync_charge_open(state.actor, state.full_accel)
      end
    end
  end
  if fx and fx.stop_carried_flame then
    if (move == 62 and frame >= 142.0)
        or (move == 68 and frame >= 158.0) then
      fx.stop_carried_flame()
    end
  end
  if state.charge_active and state.charge_special and state.charge_hatch_opened then
    tick_special_charge(state, frames)
  end
  local fuel_pause = charging or (move ~= nil and FUEL_PAUSE_ACTIONS[move] == true)
  local accel_pause = charging
    or (move ~= nil and ACCEL_PAUSE_ACTIONS[move] == true)
    or (move ~= nil and JETJUMP_ACCEL_PAUSE[move] == true)
  tick_gauge(state, frames, fuel_pause, accel_pause)

  local rate = state.full_accel and speed_rate(state) or 1.0
  if move and CONTENT_RATE[move] then
    rate = rate * CONTENT_RATE[move]
  end
  if state.rate_override then
    rate = state.rate_override
  elseif charging then
    if state.charge_special then
      -- Special Charge startup is not scaled by the Full Accel speed tier.
      if move == 66 then
        rate = SPECIAL_CHARGE_SPEED
      else
        rate = SPECIAL_CHARGE_SPEED * speed_rate(state)
      end
    else
      local charge_speed = (move == 65 or move == 125 or move == 126) and 1.2
        or normal_charge_speed(state)
      rate = charge_speed * speed_rate(state)
      if is_normal_charge_loop(move) then
        rate = rate * charge_focus_rate(state)
      end
    end
  elseif move == 62 then
    if frame >= 96.0 and frame < 118.0 then rate = rate * 0.85 end
  end
  set_motion_rate(actor, rate)
end

local function update(dt)
  frame_counter = frame_counter + 1
  art_poll()
  if fx then fx.poll() end
  if sfx then sfx.poll() end
  local actor = find_local_actor()
  state = hx.primary_state
  if actor == 0 or not is_accel_actor(actor) then
    state.active = false
    state.actor = 0
    state.air_dash_limit_lockout = false
    state.air_r_buffer = false
    state.ledge_air_attack = nil
    local shared = rawget(_G, 'ACCEL_AXE_SHARED')
    if type(shared) == 'table' then
      shared.actor = 0
      shared.full_accel = false
      shared.overheat = false
    end
    if fx then fx.stop_all() end
  else
    update_actor(actor, dt, false)
    hx.primary_state = state
  end

  -- Helper extension.  No helper state is created unless the optional roster
  -- key names a live helper slot in the current quest and that actor really
  -- carries the Accel Axe.  Sound/FX modules are local-player singletons, so
  -- they are disabled for the helper pass to keep the primary presentation
  -- untouched.
  state = hx.primary_state
  hx.read_helper_roster(actor)
  local keep = {}
  for _, entry in ipairs(hx.helper_roster) do
    local helper_actor = entry.actor
    if helper_actor ~= actor then
      local is_accel_ok, is_accel = pcall(is_accel_actor, helper_actor)
      if is_accel_ok and is_accel then
        keep[helper_actor] = true
        local helper_state = hx.helper_states[helper_actor]
        if not helper_state then
          helper_state = new_state(helper_actor)
          hx.helper_states[helper_actor] = helper_state
          rm.log('info', string.format(
            'accel-axe-gauge: helper init actor=%08x slot=%d skill=%d',
            helper_actor, entry.slot, helper_state.charge_skill))
        end
        local saved_fx, saved_sfx = fx, sfx
        fx, sfx = nil, nil
        state = helper_state
        local ok, err = pcall(update_actor, helper_actor, dt, true)
        if not ok then
          log_once('helper-update-fail:' .. tostring(helper_actor) .. ':' .. tostring(err),
            'accel-axe-gauge: helper update failed actor=' .. tostring(helper_actor)
              .. ': ' .. tostring(err))
          state.active = false
          hx.helper_states[helper_actor] = nil
        else
          hx.helper_states[helper_actor] = state
        end
        fx, sfx = saved_fx, saved_sfx
      end
    end
  end
  for helper_actor, helper_state in pairs(hx.helper_states) do
    if not keep[helper_actor] then
      helper_state.active = false
      hx.helper_states[helper_actor] = nil
    end
  end
  hx.publish_energy()
  state = hx.primary_state
end

-- Foreground energy gauge.
--
-- The gauge is drawn through the launcher's custom foreground HUD (the
-- register_controller_v1 / hud_image route used by Runtime Mods UI).  It is
-- intentionally not attached to GU's native 2D HUD groups: a native-layer
-- piece that lands in the lower part of the screen is treated by the host as
-- part of the item bar and can then move with that HUD.  The stock status HUD
-- is only read to follow the sharpness-gauge origin; this module does not
-- create, clone, or move any native HUD group or sprite.
local ART = {
  loaded = false,
  failed = false,
  hook_ready = false,
  texture = nil,
  texture_failed = false,
  layout = 0,
  root = 0,
  frames = nil,
  draw_x = nil,
  draw_y = nil,
  seen_frame = nil,
  cols = 8,
  cw = 160,
  ch = 64,
  w = 1280,
  h = 1024,
  cells = {
    { x = 136.0, y = -4.0, sx = 0.88, sy = 0.88 },
    { x = 112.0, y = 4.0, sx = 0.88, sy = 0.88 },
    { x = 269.0, y = 6.0, sx = 0.88, sy = 0.88 },
    { x = 287.0, y = 6.0, sx = 0.88, sy = 0.88 },
    { x = 152.0, y = 41.0, sx = 0.88, sy = 0.88 },
  },
}

-- art_request/art_poll stay as no-ops so the controller update loop does not
-- need a second code path.  The foreground atlas is a mod UI texture and is
-- loaded synchronously by the launcher; there is no asynchronous game-resource
-- load left in this module.
function art_request() end
function art_poll() end

local function foreground_load_atlas()
  if ART.loaded or ART.texture_failed then return end
  if not rm.ui_texture then
    ART.failed = true
    ART.texture_failed = true
    log_once('hud-ui-texture-api',
      'accel-axe-gauge: foreground HUD texture API unavailable')
    return
  end
  local ok, handle = pcall(rm.ui_texture, 'assets/gauge_atlas.png')
  if not ok or type(handle) ~= 'number' or handle <= 0 then
    ART.failed = true
    ART.texture_failed = true
    rm.log('error',
      'accel-axe-gauge: foreground HUD atlas unavailable: ' .. tostring(handle))
    return
  end
  ART.texture = handle
  ART.loaded = true
  rm.log('info', string.format(
    'accel-axe-gauge: foreground HUD atlas ready (handle=%d)', handle))
end

foreground_load_atlas()

local function art_group(layout, index)
  if layout == 0 or index == nil then return 0 end
  local node = rm.guest_call(base + 0x544fe8, layout, index)
  if type(node) ~= 'number' then return 0 end
  return node
end

local function art_update(layout, origin_x, origin_y)
  if not ART.loaded then return end
  local pulse = (math.floor(state.anim_ticks) // 14) % 2 == 0
  local ready = not state.full_accel and state.accel + 0.001 >= ACCEL_MAX
  -- Bundled HUD: one 1280x1024 atlas, 8x16 cells of 160x64.
  -- Fuel/Accel use 25/20 steps and Full Accel frames.
  local fuel_step = math.floor(clamp(
    state.fuel / FUEL_MAX * 25.0 + 0.49, 0.0, 25.0))
  local fuel_frame = fuel_step
  if state.full_accel then
    fuel_frame = 27 + fuel_step
  elseif fuel_step == 25 and (ready or pulse) then
    fuel_frame = 26
  end
  local hex_frame = 53
  if state.full_accel then
    hex_frame = pulse and 56 or 55
  elseif ready then
    hex_frame = pulse and 54 or 53
  end
  local cyan_frame = state.fuel >= 30.0 and 58 or 57
  local orange_frame = 60
  if state.full_accel or ready then
    orange_frame = pulse and 62 or 61
  end
  local accel_step = math.floor(clamp(
    state.accel / ACCEL_MAX * 20.0 + 0.49, 0.0, 20.0))
  local accel_frame = state.full_accel and (85 + accel_step) or (64 + accel_step)
  local frames = ART.frames
  if not frames then
    frames = {}
    ART.frames = frames
  end
  frames[1], frames[2], frames[3] = fuel_frame, hex_frame, cyan_frame
  frames[4], frames[5] = orange_frame, accel_frame
  ART.draw_x, ART.draw_y = origin_x, origin_y
  ART.layout = layout
end

local function hide_gauge()
  if HUD_LAYOUT then HUD_LAYOUT.hide() end
  ART.seen_frame = nil
  ART.frames = nil
end

local function on_vital_update(call)
  if not ART.loaded then
    hide_gauge()
    return
  end
  local widget = rm.call_arg(call, 0)
  if type(widget) ~= 'number' or widget == 0 then
    hide_gauge()
    return
  end
  local layout = read_u32(widget + 36)
  if layout == 0 then
    hide_gauge()
    return
  end
  local root = art_group(layout, 10)
  if root == 0 then
    hide_gauge()
    return
  end
  ART.layout = layout
  ART.root = root
  if not (state.active and state.actor ~= 0) or (read_u32(root + 84) & 3) ~= 3 then
    hide_gauge()
    return
  end
  local sharp = art_group(layout, 5)
  if sharp == 0 then
    hide_gauge()
    return
  end
  local origin_x = read_f32(sharp + 144)
  local origin_y = read_f32(sharp + 148)
  if origin_x ~= origin_x or origin_y ~= origin_y then
    hide_gauge()
    return
  end
  local hud_dx, hud_dy = 0.0, 0.0
  if HUD_LAYOUT then
    HUD_LAYOUT.set_gauge(origin_x, origin_y)
    hud_dx, hud_dy = HUD_LAYOUT.offset()
  end
  art_update(layout, origin_x + hud_dx, origin_y + hud_dy)
  ART.seen_frame = frame_counter
end

local function draw_gauge(width, height)
  if not ART.loaded or not ART.frames or not ART.draw_x or not ART.draw_y then return end
  if not HUD_LAYOUT or not HUD_LAYOUT.visible() then return end
  if not rm.hud_image then
    log_once('hud-image-api', 'accel-axe-gauge: foreground HUD image API unavailable')
    return
  end
  local fresh = ART.seen_frame ~= nil and frame_counter - ART.seen_frame <= 2
  if not fresh then return end
  local scale_x = 1.0 / ART.w
  local scale_y = 1.0 / ART.h
  for index = 1, #ART.cells do
    local frame = ART.frames[index]
    local cell = ART.cells[index]
    if frame then
      local col = frame % ART.cols
      local row = math.floor(frame / ART.cols)
      local x0 = ART.draw_x + cell.x
      local y0 = ART.draw_y + cell.y
      local x1 = x0 + ART.cw * cell.sx
      local y1 = y0 + ART.ch * cell.sy
      local fx0, fy0 = HUD_LAYOUT.to_window(x0, y0)
      local fx1, fy1 = HUD_LAYOUT.to_window(x1, y1)
      local ok, result = pcall(rm.hud_image, ART.texture,
        fx0 * width, fy0 * height, fx1 * width, fy1 * height,
        col * ART.cw * scale_x, row * ART.ch * scale_y,
        (col + 1) * ART.cw * scale_x, (row + 1) * ART.ch * scale_y,
        0xFFFFFFFF)
      if not ok then
        log_once('hud-image-fail',
          'accel-axe-gauge: foreground HUD image failed: ' .. tostring(result))
        return
      end
    end
  end
end

local function draw_hud(width, height, menu_open)
  if width and height and width > 0 and height > 0 and HUD_LAYOUT
      and HUD_LAYOUT.set_viewport_aspect then
    HUD_LAYOUT.set_viewport_aspect(width / height)
  end
  if menu_open then return end
  draw_gauge(width, height)
end

local registered, register_err = rm.register_controller_v1(update, draw_hud, nil)
if not registered then
  rm.log('error', 'accel-axe-gauge: register_controller_v1 failed: ' ..
    tostring(register_err))
else
  rm.log('info', 'accel-axe-gauge: controller_v1 registered (foreground HUD)')
end

local hit_handle, hit_err = rm.hook('game.hit.damage', rm.BEFORE, 0, on_damage)
if not hit_handle then
  rm.log('error', 'accel-axe-gauge: game.hit.damage hook failed: ' ..
    tostring(hit_err))
end
local contact_handle, contact_err = rm.hook('game.hit', rm.BEFORE, 0, on_contact)
if not contact_handle then
  rm.log('error', 'accel-axe-gauge: game.hit hook failed: ' ..
    tostring(contact_err))
end
do
  local mount_handle, mount_err = rm.hook('game.hit', rm.AFTER, 0, function(call)
-- The closest official post-hit stage: the whole
    -- GU hit function has completed, so its own resolution cannot overwrite
    -- the mount value.  arg1 is the contact (owner at +12), arg2 the target.
    local contact = rm.call_arg(call, 1)
    if type(contact) ~= 'number' or contact == 0 then return end
    local st = hx.state_for_actor(read_u32(contact + 12))
    if not st or not st.active then return end
    local target = rm.call_arg(call, 2)
    if type(target) ~= 'number' or target == 0 then return end
    return hx.with_active_state(st, function()
      if state.move ~= 30 and state.move ~= 31 then return end
      if read_u32(contact + 12) ~= state.actor then return end
      if not rm.guest_call then return end
      local tag = state.dash_fall_mount_val or 48
      for i, offset in ipairs({ 0x81558, 0x813e0, 0x80ef8 }) do
        local ok, value = pcall(rm.guest_call, base + offset, target)
        if not ok or type(value) ~= 'number' or value ~= 0 then
          rm.log('info', string.format(
            'accel-axe-gauge: MOUNT skip move=%d tag=%d reason=predicate%d target=%08x',
            state.move, tag, i, target))
          return
        end
      end
      -- The custom weapon type has no actor effect bank, so no native yellow
      -- flash is requested.  Only the simulation owner queues mount buildup.
      if read_u8(target + 29728) == 0 then
        rm.log('info', string.format(
          'accel-axe-gauge: MOUNT visual-only move=%d tag=%d target=%08x',
          state.move, tag, target))
        return
      end
      local status = read_u32(target + 5160)
      if status == 0 then
        rm.log('info', string.format(
          'accel-axe-gauge: MOUNT no-status move=%d tag=%d target=%08x',
          state.move, tag, target))
        return
      end
      local rider = read_u8(state.actor + 0x1051)
      local before = read_i16(status + 0x4da)
      local after = math.min(32767, before + tag)
      rm.guest_write_bytes(status + 0x4da, string.pack('<i2', after))
      if read_u8(status + 0x4e5) == 0xff then
        rm.guest_write_bytes(status + 0x4e5, string.char(rider))
      end
      rm.guest_write_bytes(target + 0x1432, string.char(rider))
      rm.log('info', string.format(
        'accel-axe-gauge: MOUNT move=%d tag=%d buildup=%d->%d rider=%d target=%08x',
        state.move, tag, before, after, rider, target))
    end)
  end)
  if not mount_handle then
    rm.log('error', 'accel-axe-gauge: game.hit AFTER hook failed: ' ..
      tostring(mount_err))
  end
end

-- The stock content controller enters a custom move through the guest
-- function base+0x2ab670(actor, group, slot, flags).  Veto it here so a
-- rejected input never starts the action and is never charged.
local function on_action_change(call)
  local actor = rm.call_arg(call, 0)
  local st = hx.state_for_actor(actor)
  if not st or not st.active then return rm.call_next(call) end
  return hx.with_active_state(st, function()
    local group = rm.call_arg(call, 1)
    local slot = rm.call_arg(call, 2)
    -- GU consumes B before this host-frame controller sees the native bank.
    -- Without a pre-GU input filter, holding R while pressing B therefore
    -- starts the stock roll first and only then queues our Jet Jump.  Vet that
    -- exact transition at the public action entry: when the live raw chord is
    -- R+B, suppress the roll and let controller_frame start the jump this
    -- same host frame.  Plain B still reaches GU's roll untouched.
    if state.active and state.drawn and actor == state.actor
        and group == 1 and slot == 6 then
      local pad = read_pad(actor)
      if (pad.r_down or pad.r_p) and (pad.b_down or pad.b_p) then
        rm.call_skip(call, 0)
        rm.log('info',
          'accel-axe-gauge: intercepted native roll for R+B -> Jet Jump')
        return
      end
    end
    if group == 0x10 and slot >= 0x8000 and slot <= 0x80ff
        and state.active and actor == state.actor then
      local move = slot - 0x8000
      local reason = gate_denial(move, state.move)
      if reason then
        rm.call_skip(call, 0)
        local gate_key = tostring(move) .. ':' .. reason
        if state.gate_log_key ~= gate_key
            or frame_counter - state.gate_log_frame >= 30 then
          state.gate_log_key = gate_key
          state.gate_log_frame = frame_counter
          rm.log('info', string.format(
            'accel-axe-gauge: GATE DENIED action=%d fuel=%.1f accel=%.1f full=%s overheat=%.0f reason=%s',
            move, state.fuel, state.accel, tostring(state.full_accel),
            state.overheat, reason))
        end
        return
      end
    end
    rm.call_next(call)
  end)
end

local change_handle, change_err = rm.hook(base + 0x2ab670, rm.AROUND, 0, on_action_change)
if not change_handle then
  rm.log('error', 'accel-axe-gauge: action change hook failed: ' ..
    tostring(change_err))
else
  rm.log('info', string.format(
    'accel-axe-gauge: action gate hook installed at %08x (AROUND)',
    base + 0x2ab670))
end

-- Official 1.0-preview stock-controller workaround (no host patch): GU's
-- private ground entry clears the 0x40 airborne bit one frame after an air
-- content move starts.  The stock can_act() check runs in the 0x282da8
-- dispatch and aborts the move before a host-frame update can restore it.
-- Re-assert the bit at that public entry, before the stock dispatch.
local airborne_dispatch_handle, airborne_dispatch_err = rm.hook(
  base + 0x282da8, rm.AROUND, 1000, function(call)
    local actor = rm.call_arg(call, 0)
    local st = hx.state_for_actor(actor)
    if not st or not st.active then return rm.call_next(call) end
    return hx.with_active_state(st, function()
    local restore_pressed = nil
    if state.active and actor == state.actor then
      local g, a = read_u16(actor + ACTOR_ACTION), read_u16(actor + ACTOR_ACTION_NO)
      if g == 0x10 and a >= 0x8000 and AIR_MOVES[a - 0x8000] then
        local flags = read_u8(actor + ACTOR_DRAWN)
        if (flags & 0x40) == 0 then
          rm.guest_write_bytes(actor + ACTOR_DRAWN, string.char((flags | 0x40) % 256))
        end
      end
      -- The stock controller's native-fall entry also requires the airborne
      -- bit.  GU clears 0x40 when it returns from the finished content clip;
      -- restore it only during the Air Dash Slash follow-through so the
      -- content root buttons 26/115 can take over through the stock path.
      if state.air_dash_fall_followthrough and g == 4 and a == 14 then
        local flags = read_u8(actor + ACTOR_DRAWN)
        if (flags & 0x40) == 0 then
          rm.guest_write_bytes(actor + ACTOR_DRAWN, string.char((flags | 0x40) % 256))
        end
      end
      -- Replay a buffered plain R only in the generated move 26/110 branch
      -- window.  GU samples actor+5112 (its filtered button copy) in the
      -- stock custom controller; the physical input bank is left untouched.
      -- The temporary pressed edge is restored after this dispatch.
      if state.air_r_buffer and g == 0x10 and a >= 0x8000
          and (a - 0x8000 == 26 or a - 0x8000 == 110) then
        local move = a - 0x8000
        local frame = read_f32(actor + ACTOR_FRAME) or 0.0
        if frame >= AIR_R_REPLAY_FROM and frame < AIR_R_BRANCH_END then
          local pressed = read_u16(actor + 5112) or 0
          if (pressed & 0x40) == 0 then
            rm.guest_write_bytes(actor + 5112,
              string.pack('<H', pressed | 0x40))
            restore_pressed = pressed
            log_once('airrbuffer:' .. tostring(actor) .. ':' .. tostring(move),
              string.format(
                'accel-axe-gauge: AIR R REPLAYED actor=%08x move=%d frame=%.1f',
                actor, move, frame))
          end
      end
    end
    -- Air Dash A is also queued: A/R+A pre-input persists until
    -- frame 38, then enters 1409 hover.  Replay that edge into GU's filtered
    -- button copy so the stock content branch 26/110 --A--> 115 fires.
    if restore_pressed == nil and state.air_a_buffer
        and g == 0x10 and a >= 0x8000
        and (a - 0x8000 == 26 or a - 0x8000 == 110) then
      local move = a - 0x8000
      local frame = read_f32(actor + ACTOR_FRAME) or 0.0
      if frame >= 38.0 and frame < 76.0 then
        local pressed = read_u16(actor + 5112) or 0
        if (pressed & GU_BTN_A) == 0 then
          rm.guest_write_bytes(actor + 5112,
            string.pack('<H', pressed | GU_BTN_A))
          restore_pressed = pressed
          log_once('airairburst:' .. tostring(actor) .. ':' .. tostring(move),
            string.format(
              'accel-axe-gauge: AIR A REPLAYED actor=%08x move=%d frame=%.1f',
              actor, move, frame))
        end
      end
    end
    if restore_pressed == nil and g == 0x10
          and a == 0x8000 + BURST_HOVER_MOVE then
        local frame = read_f32(actor + ACTOR_FRAME) or 0.0
        if frame >= BURST_HOVER_BRANCH_FROM
            and frame < BURST_HOVER_BRANCH_END then
          local pressed = read_u16(actor + 5112) or 0
          if (pressed & 0x40) == 0 then
            rm.guest_write_bytes(actor + 5112,
              string.pack('<H', pressed | 0x40))
            restore_pressed = pressed
            log_once('hoverhandoff:' .. tostring(actor), string.format(
              'accel-axe-gauge: AIR BURST hover 1409 -> dive 1410 actor=%08x frame=%.1f',
              actor, frame))
          end
        end
      end
    -- Ledge/step drop: expose exactly the root button for the buffered XR air
    -- attack to GU's stock content controller.  X is a content root (move 30)
    -- as well as the existing jet-jump branch target.  R+X presents R and
    -- masks X/Y so root 26 wins over root 30 for this dispatch.
    if restore_pressed == nil and state.ledge_air_attack
        and (g == 4 and (a == 14 or a == 23))
        and read_u8(actor + 9477) == 2 then
      -- The stock content controller requires GU's airborne bit for its
      -- native-fall root search.  A forced/edge-dropped fall can reach here
      -- without that bit (the same reason the ADS follow-through restores it).
      local flags = read_u8(actor + ACTOR_DRAWN)
      if (flags & 0x40) == 0 then
        rm.guest_write_bytes(actor + ACTOR_DRAWN,
          string.char((flags | 0x40) % 256))
      end
      local target = state.ledge_air_attack
      local pressed = read_u16(actor + 5112) or 0
      local next_pressed = pressed
      local mask = 0
      if target == 'dash' then
        next_pressed = (pressed & (0xffff - (GU_BTN_X + GU_BTN_Y
          + GU_BTN_A + GU_BTN_B))) | GU_BTN_R
        mask = GU_BTN_R
      elseif target == 'slash' then
        next_pressed = (pressed & (0xffff - (GU_BTN_R + GU_BTN_A
          + GU_BTN_B + GU_BTN_Y))) | GU_BTN_X
        mask = GU_BTN_X
      elseif target == 'hover' then
        next_pressed = (pressed & (0xffff - (GU_BTN_R + GU_BTN_X
          + GU_BTN_Y + GU_BTN_B))) | GU_BTN_A
        mask = GU_BTN_A
      end
      if mask ~= 0 then
        if next_pressed ~= pressed then
          rm.guest_write_bytes(actor + 5112,
            string.pack('<H', next_pressed))
          restore_pressed = pressed
        end
        log_once('ledgeair:' .. tostring(actor) .. ':' .. tostring(target)
            .. ':' .. tostring(frame_counter),
          string.format(
            'accel-axe-gauge: LEDGE AIR REPLAYED target=%s button=0x%x action=%04x:%04x actor=%08x',
            target, mask, g, a, actor))
      end
    end
    end
    -- A press captured on the last active ADS frame (or during the native
    -- fall) is presented to the content root finder.  R has priority.
    if restore_pressed == nil and state.air_dash_fall_followthrough
        and g == 4 and a == 14 then
      local button = nil
      if state.air_r_buffer then
        button = 0x40
      elseif state.air_a_buffer then
        button = GU_BTN_A
      end
      if button then
        local pressed = read_u16(actor + 5112) or 0
        if (pressed & button) == 0 then
          rm.guest_write_bytes(actor + 5112,
            string.pack('<H', pressed | button))
          restore_pressed = pressed
          log_once('airfall:' .. tostring(actor) .. ':' .. tostring(button),
            string.format(
              'accel-axe-gauge: AIR FALL ENTRY REPLAYED actor=%08x button=0x%x',
              actor, button))
        end
      end
    end
    local result = rm.call_next(call)
    if restore_pressed ~= nil then
      rm.guest_write_bytes(actor + 5112,
        string.pack('<H', restore_pressed))
    end
    return result
    end)
  end)
if not airborne_dispatch_handle then
  rm.log('info', 'accel-axe-gauge: airborne dispatch guard unavailable: '
    .. tostring(airborne_dispatch_err))
else
  rm.log('info', string.format(
    'accel-axe-gauge: airborne dispatch guard installed at %08x (AROUND)',
    base + 0x282da8))
end

-- Air Slash vertical-speed inheritance.  The GU action integration routine
-- initializes its own vertical speed to the content value (0 here) before
-- the first real integration.  At that entry we replace only that first
-- zero with the previous frame's hunter velocity; GU's own acceleration
-- (the action's 0.73 gravity) and collision/landing logic then run normally.
local function on_actor_integrate(call)
  local actor = rm.call_arg(call, 0)
  if type(actor) ~= 'number' or actor == 0 then return end
  local st = hx.state_for_actor(actor)
  if not st or not st.active then return end
  return hx.with_active_state(st, function()
    if actor ~= state.actor or state.move ~= 30 then return end
    if state.air_inherit_vy == nil or not state.air_inherit_pending then return end
    local vy = read_f32(actor + 4116)
    if math.abs(vy) < 0.05 then
      rm.guest_write_bytes(actor + 4116,
        string.pack('<f', state.air_inherit_vy))
      state.air_inherit_pending = false
      if math.abs(state.air_inherit_vy) >= 0.05 then
        rm.log('info', string.format(
          'accel-axe-gauge: AIR_INHERIT injected vy=%.2f actor=%08x',
          state.air_inherit_vy, actor))
      end
    end
  end)
end
local air_integrate_handle, air_integrate_err = rm.hook(
  base + 0x539f4c, rm.BEFORE, 0, on_actor_integrate)
if not air_integrate_handle then
  rm.log('info', 'accel-axe-gauge: air velocity inherit hook unavailable: '
    .. tostring(air_integrate_err))
else
  rm.log('info', string.format(
    'accel-axe-gauge: air velocity inherit hook installed at %08x (BEFORE)',
    base + 0x539f4c))
end

-- Air Dash Slash movement parity without a custom controller.  The
-- official content schema carries one static air vector, while the 1451
-- hovers through frame 67 and then falls:
--   * frame < 46: 9.00 forward units per motion frame
--   * frame >= 46: 4.78 forward units per motion frame
--   * frame < 68: vertical velocity 0 and no gravity
--   * frame >= 68: gravity -0.58, vertical speed clamped at -10.5
-- The stock content controller still owns action timing, sweeps, hits and
-- landing.  This hook only rewrites the velocity/acceleration values that the
-- official controller is about to feed to GU's own actor integrator, then
-- adds the same forward displacement through the actor's position.  GU's
-- terrain/wall/floor checks still run in the stock controller afterwards.
do
  local handle, err = rm.hook(base + 0x539f4c, rm.AROUND, 0, function(call)
    local actor = rm.call_arg(call, 0)
    if type(actor) ~= 'number' or actor == 0 then return rm.call_next(call) end
    local st = hx.state_for_actor(actor)
    if not st or not st.active then return rm.call_next(call) end
    return hx.with_active_state(st, function()
    if actor ~= state.actor
        or (state.move ~= 26 and state.move ~= 110) then
      return rm.call_next(call)
    end
    local group, action_no = read_u16(actor + ACTOR_ACTION),
      read_u16(actor + ACTOR_ACTION_NO)
    if group ~= 0x10 or (action_no ~= 0x8000 + 26
        and action_no ~= 0x8000 + 110) then
      return rm.call_next(call)
    end
    -- The stock content controller announces its airborne integration by
    -- writing [0, -air.gravity, 0] with air.gravity = 0.2 for moves 26/110.
    -- Other GU integrator callers must not receive this movement override.
    local caller_gravity = read_f32(actor + 4132) or 0.0
    if math.abs(caller_gravity + 0.2) > 0.001 then
      return rm.call_next(call)
    end
    local frame = read_f32(actor + 1280) or 0.0
    local descending = frame >= 68.0
    local vy = descending and (state.air_dash_vel_y or 0.0) or 0.0
    rm.guest_write_bytes(actor + 4112, string.pack('<fff', 0.0, vy, 0.0))
    rm.guest_write_bytes(actor + 4128,
      string.pack('<fff', 0.0, descending and -0.58 or 0.0, 0.0))
    local result = rm.call_next(call)
    local new_vy = read_f32(actor + 4116) or 0.0
    if new_vy < -10.5 then new_vy = -10.5 end
    rm.guest_write_bytes(actor + 4116, string.pack('<f', new_vy))
    state.air_dash_vel_y = new_vy
    local raw_dt = clamp(read_f32(actor + 28) or 0.0, 0.0, 4.0)
    local rate = clamp(read_f32(actor + ACTOR_MOTION_RATE) or 1.0, 0.0, 4.0)
    local frames = raw_dt * rate
    local forward = (frame < 46.0) and 9.0 or 4.78
    if frames > 0.0 then
      local yaw = read_u16(actor + 4076) or 0
      local radians = yaw * (2.0 * math.pi / 65536.0)
      local x = read_f32(actor + 64) or 0.0
      local y = read_f32(actor + 68) or 0.0
      local z = read_f32(actor + 72) or 0.0
      local distance = forward * frames
      rm.guest_write_bytes(actor + 64, string.pack('<fff',
        x + math.sin(radians) * distance, y,
        z + math.cos(radians) * distance))
    end
    local segment = descending and 2 or ((frame >= 46.0) and 1 or 0)
    if state.air_dash_motion_segment ~= segment then
      state.air_dash_motion_segment = segment
      local y = read_f32(actor + 68) or 0.0
      rm.log('info', string.format(
        'accel-axe-gauge: AIR DASH MOTION segment=%d frame=%.1f y=%.2f vy=%.2f forward=%.2f yaw=%d',
        segment, frame, y, new_vy, forward, read_u16(actor + 4076) or 0))
    end
    return result
    end)
  end)
  if not handle then
    rm.log('info', 'accel-axe-gauge: Air Dash movement hook unavailable: '
      .. tostring(err))
  else
    rm.log('info', string.format(
      'accel-axe-gauge: Air Dash movement hook installed at %08x (AROUND)',
      base + 0x539f4c))
  end
end

-- Follow the stock cUIOVitalGauge update to read the sharpness HUD origin and
-- visibility.  The gauge artwork itself is drawn by the foreground HUD callback.
local hud_handle, hud_err = rm.hook(base + 0x64571c, rm.AFTER, 0, on_vital_update)
if not hud_handle then
  rm.log('info', 'accel-axe-gauge: status HUD origin hook unavailable; no gauge HUD shown: '
    .. tostring(hud_err))
else
  ART.hook_ready = true
  rm.log('info', string.format(
    'accel-axe-gauge: status HUD origin hook installed at %08x (AFTER)',
    base + 0x64571c))
end
