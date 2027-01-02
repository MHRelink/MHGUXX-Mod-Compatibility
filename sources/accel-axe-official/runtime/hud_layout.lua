-- Draggable offset for the native Accel Axe HUD plate.
--
-- The energy gauge is drawn by GU's quest HUD in its 1280x720 canvas.  This
-- module adds invisible touch capture zones over the gauge, follows a finger
-- or the desktop left mouse button while it drags, and persists the resulting
-- offset in this mod's private data directory.  The gauge sprites themselves
-- still belong to GU and are moved only through their existing position API.
--
-- Coordinates saved here are offsets in HUD-canvas pixels (1280x720 units),
-- not window pixels.  The touch API reports window fractions; the host's
-- default 16:9 HUD anchor (and guard's 1280x720 canvas) are converted with
-- the current window aspect, learned from the touch stream.
local M = {}

local CANVAS_W, CANVAS_H = 1280.0, 720.0
local BASE_ASPECT = 16.0 / 9.0
local MIN_ASPECT, MAX_ASPECT = 0.5, 10.0

-- Gauge cell bounding box relative to the stock sharpness-gauge origin.
-- Cells: fuel (136,-4), hex (112,4), cyan/orange (269/287,6),
-- Accel (152,41), all 160x64 at scale 0.88.
local GAUGE_X0, GAUGE_X1 = 112.0, 427.84
local GAUGE_Y0, GAUGE_Y1 = -4.0, 97.32

-- Four overlapping invisible capture circles cover the gauge box with a
-- little padding.  Circle radius is in canvas units for the same reason.
local ZONE_CENTERS_X = { 150.0, 233.0, 316.0, 399.0 }
local ZONE_CENTER_Y = 46.66
local ZONE_RADIUS = 55.0

local DATA_PATH = 'hud_layout.json'
local DATA_FORMAT = 'accel-axe-official-hud-layout'
local DATA_SCHEMA = 1
local DATA_MAX = 4096

local layout = { dx = 0.0, dy = 0.0, aspect = BASE_ASPECT }
local origin_x, origin_y = nil, nil
local gauge_visible = false
local buttons = {}
local active = nil
local dirty = false
local touched_api = false
local update_failed = false
local tick_failed = false

local function log(level, message)
  if rm.log then rm.log(level, 'accel-axe-hud: ' .. message) end
end

local function clamp(value, low, high)
  if value < low then return low end
  if value > high then return high end
  return value
end

local function finite(value)
  return type(value) == 'number' and value == value
    and value ~= math.huge and value ~= -math.huge
end

local function json_number(raw, key)
  local value = raw:match('"' .. key .. '"%s*:%s*([%-%+%d%.eE]+)')
  return tonumber(value)
end

local function load_layout()
  if not rm.data_read then return end
  if rm.data_exists then
    local ok, exists = pcall(rm.data_exists, DATA_PATH)
    if not ok or not exists then return end
  end
  local ok, raw = pcall(rm.data_read, DATA_PATH, DATA_MAX)
  if not ok or type(raw) ~= 'string' then return end
  local format = raw:match('"format"%s*:%s*"([^"]*)"')
  local schema = json_number(raw, 'schema')
  if format ~= DATA_FORMAT or schema ~= DATA_SCHEMA then
    log('info', 'layout data has an unknown format; using default position')
    return
  end
  local dx = json_number(raw, 'dx')
  local dy = json_number(raw, 'dy')
  local aspect = json_number(raw, 'aspect')
  if finite(dx) and finite(dy) then
    layout.dx = clamp(dx, -CANVAS_W, CANVAS_W)
    layout.dy = clamp(dy, -CANVAS_H, CANVAS_H)
  end
  if finite(aspect) and aspect >= MIN_ASPECT and aspect <= MAX_ASPECT then
    layout.aspect = aspect
  end
  log('info', string.format(
    'layout loaded dx=%.2f dy=%.2f aspect=%.4f',
    layout.dx, layout.dy, layout.aspect))
end

local function save_layout()
  if not rm.data_write then
    if not touched_api then
      touched_api = true
      log('info', 'private data API unavailable; gauge position is not saved')
    end
    return false
  end
  local payload = string.format(
    '{"format":"%s","schema":%d,"dx":%.4f,"dy":%.4f,"aspect":%.6f}\n',
    DATA_FORMAT, DATA_SCHEMA, layout.dx, layout.dy, layout.aspect)
  local ok, err = pcall(rm.data_write, DATA_PATH, payload)
  if not ok then
    log('error', 'layout save failed: ' .. tostring(err))
    return false
  end
  dirty = false
  log('info', string.format(
    'layout saved dx=%.2f dy=%.2f aspect=%.4f',
    layout.dx, layout.dy, layout.aspect))
  return true
end

local function aspect_from_motion(dx, start_x, x)
  if not finite(dx) or not finite(start_x) or not finite(x) then return nil end
  local delta = x - start_x
  if math.abs(delta) < 0.001 then return nil end
  local aspect = dx / delta
  if finite(aspect) and aspect >= MIN_ASPECT and aspect <= MAX_ASPECT then
    return aspect
  end
  return nil
end

local function learn_aspect(aspect)
  if aspect == nil then return false end
  if math.abs(aspect - layout.aspect) < 0.0005 then return false end
  layout.aspect = aspect
  if active then dirty = true end
  return true
end

local function clamp_layout()
  if origin_x == nil or origin_y == nil then
    layout.dx = clamp(layout.dx, -CANVAS_W, CANVAS_W)
    layout.dy = clamp(layout.dy, -CANVAS_H, CANVAS_H)
    return
  end
  local min_dx = -(origin_x + GAUGE_X0)
  local max_dx = CANVAS_W - (origin_x + GAUGE_X1)
  local min_dy = -(origin_y + GAUGE_Y0)
  local max_dy = CANVAS_H - (origin_y + GAUGE_Y1)
  if min_dx > max_dx then min_dx, max_dx = (min_dx + max_dx) * 0.5, (min_dx + max_dx) * 0.5 end
  if min_dy > max_dy then min_dy, max_dy = (min_dy + max_dy) * 0.5, (min_dy + max_dy) * 0.5 end
  layout.dx = clamp(layout.dx, min_dx, max_dx)
  layout.dy = clamp(layout.dy, min_dy, max_dy)
end

local function canvas_units_per_height_unit()
  -- The host keeps the 16:9 HUD shape: on a picture narrower than 16:9 the
  -- canvas is scaled down uniformly; on a wider one its height still uses 720
  -- canvas units.  Both cases reduce to max(720, 1280/aspect).
  return math.max(720.0, 1280.0 / layout.aspect)
end

local function canvas_to_window(x, y)
  -- Default 16:9 HUD band: the hunt status HUD is left/top-anchored inside
  -- the band; on a taller window the band is centered vertically, and on a
  -- wider window it is centered horizontally.  These follow the host's
  -- exec.c placement for a status piece.
  if layout.aspect > BASE_ASPECT then
    local squeeze = BASE_ASPECT / layout.aspect
    local anchor_left = 640.0 * (1.0 - squeeze)
    return (anchor_left + x * squeeze) / CANVAS_W, y / CANVAS_H
  end
  -- A narrower (taller) window fits the 16:9 HUD band to its width and centers
  -- it vertically.  Leaving out the centering margin put the foreground gauge
  -- and its drag zones above the native status HUD by (1 - sy) / 2 of the window.
  local band = layout.aspect / BASE_ASPECT
  return x / CANVAS_W, (1.0 - band) * 0.5 + y / CANVAS_H * band
end

local function remove_buttons()
  if rm.touch_button_remove then
    for _, entry in ipairs(buttons) do
      pcall(rm.touch_button_remove, entry.handle)
    end
  end
  buttons = {}
end

local function add_buttons()
  if not (rm.touch_button_add and rm.touch_button_set and rm.touch_button_state) then
    log('info', 'touch capture API unavailable; gauge stays at its saved position')
    return
  end
  for index = 1, #ZONE_CENTERS_X do
    local ok, handle = pcall(rm.touch_button_add, {
      id = 'accel-gauge-drag-' .. tostring(index),
      label = 'gauge drag',
      buttons = '',
      x = 0.5,
      y = 0.5,
      size = 0.15,
      opacity = 0.0,
      visible = false,
      hit = false,
    })
    if ok and type(handle) == 'number' and handle > 0 then
      buttons[#buttons + 1] = {
        handle = handle,
        center_x = ZONE_CENTERS_X[index],
        applied_x = nil,
        applied_y = nil,
        applied_size = nil,
        applied_hit = false,
        applied_visible = false,
      }
    else
      log('error', 'touch drag zone unavailable: ' .. tostring(handle))
    end
  end
  if #buttons == 0 then
    remove_buttons()
  else
    log('info', string.format('touch drag zones created (%d)', #buttons))
  end
end

local function apply_button(entry, x, y, size, hit)
  if math.abs((entry.applied_x or -1) - x) > 0.0003
      or math.abs((entry.applied_y or -1) - y) > 0.0003
      or math.abs((entry.applied_size or -1) - size) > 0.0003
      or entry.applied_hit ~= hit then
    local ok, err = pcall(rm.touch_button_set, entry.handle, {
      x = x, y = y, size = size, hit = hit, visible = false,
    })
    if not ok then
      if not update_failed then
        update_failed = true
        log('error', 'touch drag zone update failed: ' .. tostring(err))
      end
      return
    end
    entry.applied_x, entry.applied_y = x, y
    entry.applied_size, entry.applied_hit = size, hit
  end
end

local function position_buttons()
  if #buttons == 0 then return end
  local hit = gauge_visible and origin_x ~= nil and origin_y ~= nil
  local scale = canvas_units_per_height_unit()
  local size = ZONE_RADIUS * 2.0 / scale
  for _, entry in ipairs(buttons) do
    local center_x = (origin_x or 0.0) + layout.dx + entry.center_x
    local center_y = (origin_y or 0.0) + layout.dy + ZONE_CENTER_Y
    local wx, wy = canvas_to_window(center_x, center_y)
    apply_button(entry, wx, wy, size, hit)
  end
end

local function learn_aspect_from_stream()
  if not rm.touch_points then return end
  local ok, points = pcall(rm.touch_points)
  if not ok or type(points) ~= 'table' then return end
  for _, point in ipairs(points) do
    learn_aspect(aspect_from_motion(point.dx, point.start_x, point.x))
  end
end

local function state_of(entry)
  local ok, state = pcall(rm.touch_button_state, entry.handle)
  if ok and type(state) == 'table' then return state end
  return nil
end

local function finish_drag(reason)
  if not active then return end
  local entry = buttons[active.index]
  log('info', string.format(
    'drag end (%s) dx=%.2f dy=%.2f aspect=%.4f',
    reason, layout.dx, layout.dy, layout.aspect))
  active = nil
  if dirty then save_layout() end
end

local function drag_tick()
  learn_aspect_from_stream()
  if not gauge_visible or origin_x == nil or origin_y == nil then
    finish_drag('hidden')
    position_buttons()
    return
  end

  local states = {}
  for index, entry in ipairs(buttons) do
    states[index] = state_of(entry)
  end

  if active then
    local state = states[active.index]
    if not state or not state.down then
      finish_drag(state and state.canceled and 'canceled' or 'released')
    else
      learn_aspect(aspect_from_motion(state.dx, state.start_x, state.x))
      local delta_dx = state.dx - active.last_dx
      local delta_dy = state.dy - active.last_dy
      local scale = canvas_units_per_height_unit()
      local new_dx = layout.dx + delta_dx * scale
      local new_dy = layout.dy + delta_dy * scale
      if finite(new_dx) and finite(new_dy)
          and (math.abs(new_dx - layout.dx) > 0.0001
            or math.abs(new_dy - layout.dy) > 0.0001) then
        layout.dx, layout.dy = new_dx, new_dy
        clamp_layout()
        dirty = true
      end
      active.last_dx, active.last_dy = state.dx, state.dy
    end
  else
    for index, state in ipairs(states) do
      if state and state.down then
        active = { index = index, last_dx = state.dx, last_dy = state.dy }
        log('info', string.format(
          'drag start zone=%d aspect=%.4f', index, layout.aspect))
        break
      end
    end
  end

  position_buttons()
end

function M.offset()
  return layout.dx, layout.dy
end

function M.visible()
  return gauge_visible and origin_x ~= nil and origin_y ~= nil
end

-- The foreground HUD callback runs every host frame with the real window
-- size.  Keep the canvas mapping and the invisible drag zones on the same
-- aspect instead of waiting for the first touch stream sample.
function M.set_viewport_aspect(aspect)
  if finite(aspect) and aspect >= MIN_ASPECT and aspect <= MAX_ASPECT then
    layout.aspect = aspect
  end
end

function M.to_window(x, y)
  return canvas_to_window(x, y)
end

function M.set_gauge(x, y)
  if finite(x) and finite(y) then
    origin_x, origin_y = x, y
    gauge_visible = true
    clamp_layout()
  end
end

function M.hide()
  gauge_visible = false
end

local function tick()
  local ok, err = pcall(drag_tick)
  if not ok and not tick_failed then
    tick_failed = true
    log('error', 'touch layout tick failed: ' .. tostring(err))
  end
end

load_layout()
add_buttons()
if rm.event then
  local event_ok, event_err = rm.event('host.frame', tick)
  if not event_ok then
    log('error', 'host.frame event for HUD dragging unavailable: ' .. tostring(event_err))
  end
else
  log('error', 'host.frame event API unavailable; gauge dragging is disabled')
end
if #buttons == 0 then
  log('info', 'gauge drag disabled; saved canvas offset remains active')
else
  log('info', 'gauge drag ready (invisible touch zones; persisted offset)')
end

return M
