-- Mod-owned extended item/equipment save for the official Runtime Mods port.
--
-- The retail save stays owned by GU. The official host's
-- save_0/relink-content-<slot>.json remains the authoritative metadata for
-- native equipment instances and is never written here. This module keeps a
-- separate, mod-owned extension under
--   save_0/accel-axe-official-ext.json
-- that records the custom items/equipment of this mod for every character
-- slot that has a host extension. It is created automatically, updated with
-- official rm.save_write (atomic temp-file + rename), and survives restarts.
--
-- The host extension is read defensively: failures leave the previous
-- mod-owned snapshot untouched. Only files named by this module are written.

local M = {}

local EXT_PATH = 'save_0/accel-axe-official-ext.json'
local HOST_FORMAT = 'save_0/relink-content-%d.json'
local EXT_FORMAT = 'accel-axe-official-ext'
local EXT_SCHEMA = 1
local MAX_HOST_BYTES = 4 * 1024 * 1024

-- Equipment defined by this package. Keep in sync with content.json.
local OUR_EQUIPMENT = {
  [4609] = true, -- 试作型爆速斧
  [4610] = true, -- 豪火爆速斧
  [4611] = true, -- 迅雷爆速斧
  [4613] = true, -- 骨质爆速斧
  [4865] = true, -- 霸玉･冰牙爆速斧
  [4866] = true, -- 霸玉･极炎爆速斧
  [4867] = true, -- 霸玉･天翔爆速斧
  [5002] = true, -- Elite Accel [mhxr79]
  [5003] = true, -- Spec-Ops Engine: Black Law [mhxr79]
  [5004] = true, -- Demonic Might: Bloodgreed [mhxr79]
  [5005] = true, -- XF-15 Taurus II [mhxr79]
  [5006] = true, -- Shining Eclipse Aldunamis II [mhxr79]
  [5007] = true, -- Iceblast Zero Heat [mhxr79]
  [5008] = true, -- Proto-Drive: Evolveil [mhxr79]
  [5009] = true, -- Hello Kitty ★ Axe [mhxr79]
  [5010] = true, -- Steam-Powered Bronze Mach [mhxr79]
  [5011] = true, -- Dark Night Flash Axe [mhxr79]
  [5012] = true, -- Marshmallow Dash [mhxr79]
  [5013] = true, -- Grown Drive: Evolveil [mhxr79]
  [5014] = true, -- Mature Drive: Evolveil [mhxr79]
  [5015] = true, -- Perfected Drive: Evolburst [mhxr79]
  [5016] = true, -- Great Volcano Grangon [mhxr79]
  [5017] = true, -- Demonlord Thunder Axe [mhxr79]
  [5018] = true, -- Scorching Fists Salamander I [mhxr79]
  [5019] = true, -- Lostopia Accel I [mhxr79]
  [5020] = true, -- Auroi Dash [mhxr79]
  [5021] = true, -- Demonic Disguise [mhxr79]
  [5022] = true, -- Holy Ark of Atonement [mhxr79]
  [5023] = true, -- Anti-Zombie Oil Tank [mhxr79]
  [5024] = true, -- Scorching Fists Salamander II [mhxr79]
  [5025] = true, -- Scorching Fists Salamander III [mhxr79]
  [5026] = true, -- Scorching Fists Salamander: Phoenix [mhxr79]
  [5027] = true, -- Accursed Rampage [mhxr79]
  [5028] = true, -- Spec-Ops Engine: Black Law II [mhxr79]
  [5029] = true, -- Anti-Zombie Oil Tank: Combustion [mhxr79]
  [5030] = true, -- Anti-Zombie Oil Tank: Deflagration [mhxr79]
  [5031] = true, -- Thunderbubble Axe Kamukazeno α I [mhxr79]
  [5032] = true, -- Marshmallow Dash II [mhxr79]
  [5033] = true, -- XF-15EX: Unit-01 Type I [mhxr79]
  [5034] = true, -- Demonlord Thunder Axe II [mhxr79]
  [5035] = true, -- XF-15 Taurus III [mhxr79]
  [5036] = true, -- Holy Ark of Atonement II [mhxr79]
  [5037] = true, -- XF-15EX: Unit-01 Type II [mhxr79]
  [5038] = true, -- XF-15EX: Unit-01 Type III [mhxr79]
  [5039] = true, -- Dustwave Drive: Basalt [mhxr79]
  [5040] = true, -- Zork the Rush I [mhxr79]
  [5041] = true, -- Shining Eclipse Aldunamis III [mhxr79]
  [5042] = true, -- Shining Eclipse Aldunamis IV [mhxr79]
  [5043] = true, -- Lostopia Accel II [mhxr79]
  [5044] = true, -- Lostopia Accel III [mhxr79]
  [5045] = true, -- Hell-Wheel Nyudo [mhxr79]
  [5046] = true, -- Blazing Drive Scythe [mhxr79]
  [5047] = true, -- Hell-Wheel Nyudo II [mhxr79]
  [5048] = true, -- Zork the Rush II [mhxr79]
  [5049] = true, -- Blazing Drive Scythe II [mhxr79]
  [5050] = true, -- Bone Accel α I [mhxr79]
  [5051] = true, -- Bone Accel α II [mhxr79]
  [5052] = true, -- Bone Accel α III [mhxr79]
  [5053] = true, -- Thunderbubble Axe Kamukazeno α II [mhxr79]
  [5054] = true, -- Thunderbubble Axe Kamukazeno α III [mhxr79]
  [5055] = true, -- Demonic Disguise α I [mhxr79]
  [5056] = true, -- Demonic Disguise α II [mhxr79]
  [5057] = true, -- Demonic Disguise α III [mhxr79]
  [5058] = true, -- Demonic Disguise α [Trial] [mhxr79]
  [5059] = true, -- Demonic Disguise α+ [mhxr79]
  [5060] = true, -- Demonic Might: Bloodgreed II [mhxr79]
  [5061] = true, -- Demonic Might: Bloodgreed III [mhxr79]
  [5062] = true, -- Demonic Might: Bloodgreed IV [mhxr79]
  [5063] = true, -- Zork the Rush: Zero I [mhxr79]
  [5064] = true, -- Zork the Rush: Zero II [mhxr79]
  [5065] = true, -- Zork the Rush: Zero III [mhxr79]
  [5066] = true, -- Bone Accel β I [mhxr79]
  [5067] = true, -- Bone Accel β II [mhxr79]
  [5068] = true, -- Bone Accel β III [mhxr79]
  [5069] = true, -- Thunderbubble Axe Kamukazeno β I [mhxr79]
  [5070] = true, -- Thunderbubble Axe Kamukazeno β II [mhxr79]
  [5071] = true, -- Thunderbubble Axe Kamukazeno β III [mhxr79]
  [5072] = true, -- Demonic Disguise β I [mhxr79]
  [5073] = true, -- Demonic Disguise β II [mhxr79]
  [5074] = true, -- Demonic Disguise β III [mhxr79]
  [5075] = true, -- Demonic Disguise β [Trial] [mhxr79]
  [5076] = true, -- Demonic Disguise β+ [mhxr79]
  [5077] = true, -- Zork the Rush: Absolute I [mhxr79]
  [5078] = true, -- Zork the Rush: Absolute II [mhxr79]
  [5079] = true, -- Zork the Rush: Absolute III [mhxr79]
}
-- This package currently defines no custom item IDs. If custom items are
-- added later, list them here; the same scanner will total their counts from
-- the host's custom_items / custom_pouch records.
local OUR_ITEMS = {}

local mod_version = 'unknown'
do
  local ok, text = pcall(rm.asset_read, 'mod.ini')
  if ok and type(text) == 'string' then
    mod_version = text:match('version%s*=%s*([^%s]+)') or mod_version
  end
end

-- Small, self-contained JSON decoder. The host extension contains numbers,
-- strings, booleans, arrays and objects only; strings may use standard JSON
-- escapes. This avoids depending on a non-standard JSON module.
local function decode_json(text)
  local pos = 1
  local len = #text
  local function fail(what)
    error(string.format('json %s at byte %d', what, pos), 0)
  end
  local function skip_ws()
    while pos <= len do
      local c = string.sub(text, pos, pos)
      if c == ' ' or c == '\t' or c == '\r' or c == '\n' then
        pos = pos + 1
      else
        break
      end
    end
  end
  local parse_value
  local function parse_string()
    if string.sub(text, pos, pos) ~= '"' then fail('string expected') end
    pos = pos + 1
    local out = {}
    while pos <= len do
      local c = string.sub(text, pos, pos)
      if c == '"' then
        pos = pos + 1
        return table.concat(out)
      elseif c == '\\' then
        pos = pos + 1
        local e = string.sub(text, pos, pos)
        if e == '"' or e == '\\' or e == '/' then
          out[#out + 1] = e
          pos = pos + 1
        elseif e == 'b' then out[#out + 1] = '\b'; pos = pos + 1
        elseif e == 'f' then out[#out + 1] = '\f'; pos = pos + 1
        elseif e == 'n' then out[#out + 1] = '\n'; pos = pos + 1
        elseif e == 'r' then out[#out + 1] = '\r'; pos = pos + 1
        elseif e == 't' then out[#out + 1] = '\t'; pos = pos + 1
        elseif e == 'u' then
          local hex = string.sub(text, pos + 1, pos + 4)
          if not hex:match('^%x%x%x%x$') then fail('unicode escape') end
          local cp = tonumber(hex, 16)
          pos = pos + 5
          -- Surrogates are encoded as UTF-8 here; the host data does not use
          -- them for the equipment fields this module reads.
          if cp >= 0xD800 and cp <= 0xDBFF then
            local low = string.sub(text, pos, pos + 5)
            local lo = low:match('^\\u(%x%x%x%x)$')
            if lo then
              local lcp = tonumber(lo, 16)
              cp = 0x10000 + (cp - 0xD800) * 0x400 + (lcp - 0xDC00)
              pos = pos + 6
            end
          end
          if cp < 0x80 then
            out[#out + 1] = string.char(cp)
          elseif cp < 0x800 then
            out[#out + 1] = string.char(0xC0 + (cp >> 6), 0x80 + (cp & 0x3F))
          elseif cp < 0x10000 then
            out[#out + 1] = string.char(0xE0 + (cp >> 12), 0x80 + ((cp >> 6) & 0x3F),
              0x80 + (cp & 0x3F))
          else
            out[#out + 1] = string.char(0xF0 + (cp >> 18), 0x80 + ((cp >> 12) & 0x3F),
              0x80 + ((cp >> 6) & 0x3F), 0x80 + (cp & 0x3F))
          end
        else
          fail('escape')
        end
      else
        local start = pos
        while pos <= len do
          local c2 = string.sub(text, pos, pos)
          if c2 == '"' or c2 == '\\' then break end
          pos = pos + 1
        end
        out[#out + 1] = string.sub(text, start, pos - 1)
      end
    end
    fail('unterminated string')
  end
  local function parse_number()
    local start = pos
    if string.sub(text, pos, pos) == '-' then pos = pos + 1 end
    while pos <= len and string.sub(text, pos, pos):match('%d') do pos = pos + 1 end
    if string.sub(text, pos, pos) == '.' then
      pos = pos + 1
      while pos <= len and string.sub(text, pos, pos):match('%d') do pos = pos + 1 end
    end
    local e = string.sub(text, pos, pos)
    if e == 'e' or e == 'E' then
      pos = pos + 1
      local sign = string.sub(text, pos, pos)
      if sign == '+' or sign == '-' then pos = pos + 1 end
      while pos <= len and string.sub(text, pos, pos):match('%d') do pos = pos + 1 end
    end
    local n = tonumber(string.sub(text, start, pos - 1))
    if not n then fail('number') end
    return n
  end
  parse_value = function()
    skip_ws()
    local c = string.sub(text, pos, pos)
    if c == '{' then
      pos = pos + 1
      local obj = {}
      skip_ws()
      if string.sub(text, pos, pos) == '}' then pos = pos + 1; return obj end
      while true do
        skip_ws()
        local key = parse_string()
        skip_ws()
        if string.sub(text, pos, pos) ~= ':' then fail('colon expected') end
        pos = pos + 1
        obj[key] = parse_value()
        skip_ws()
        local sep = string.sub(text, pos, pos)
        if sep == ',' then
          pos = pos + 1
        elseif sep == '}' then
          pos = pos + 1
          return obj
        else
          fail('object separator expected')
        end
      end
    elseif c == '[' then
      pos = pos + 1
      local arr = {}
      skip_ws()
      if string.sub(text, pos, pos) == ']' then pos = pos + 1; return arr end
      while true do
        arr[#arr + 1] = parse_value()
        skip_ws()
        local sep = string.sub(text, pos, pos)
        if sep == ',' then
          pos = pos + 1
        elseif sep == ']' then
          pos = pos + 1
          return arr
        else
          fail('array separator expected')
        end
      end
    elseif c == '"' then
      return parse_string()
    elseif string.sub(text, pos, pos + 3) == 'true' then
      pos = pos + 4; return true
    elseif string.sub(text, pos, pos + 4) == 'false' then
      pos = pos + 5; return false
    elseif string.sub(text, pos, pos + 3) == 'null' then
      pos = pos + 4; return nil
    elseif c == '-' or c:match('%d') then
      return parse_number()
    else
      fail('value expected')
    end
  end
  local value = parse_value()
  skip_ws()
  if pos <= len then fail('trailing data') end
  return value
end

local function json_string(s)
  s = tostring(s)
  s = s:gsub('[%z\1-\31\\"]', function(c)
    if c == '\\' then return '\\\\' end
    if c == '"' then return '\\"' end
    return string.format('\\u%04x', string.byte(c))
  end)
  return '"' .. s .. '"'
end

local function json_number(n)
  n = tonumber(n) or 0
  if n == math.floor(n) then return string.format('%.0f', n) end
  return tostring(n)
end

local function join_dec(items)
  if #items == 0 then return '[]' end
  return '[' .. table.concat(items, ',') .. ']'
end

local function build_slot(slot, host_file, doc)
  local data = (type(doc) == 'table' and type(doc.data) == 'table') and doc.data or {}
  local box = (type(data.equipment_box) == 'table') and data.equipment_box or {}
  local instances = (type(box.instances) == 'table') and box.instances or {}
  local equipment = {}
  local items = {}
  local equipped_id = nil
  local equipped_instance = tonumber(box.equipped) or 0
  local item_counts = {}
  for _, entry in ipairs(type(data.custom_items) == 'table' and data.custom_items or {}) do
    local id, count = tonumber(entry.item_id), tonumber(entry.count)
    if id and count and OUR_ITEMS[id] then
      item_counts[id] = (item_counts[id] or 0) + count
    end
  end
  for _, entry in ipairs(type(data.custom_pouch) == 'table' and data.custom_pouch or {}) do
    local id, count = tonumber(entry.item_id), tonumber(entry.count)
    if id and count and OUR_ITEMS[id] then
      item_counts[id] = (item_counts[id] or 0) + count
    end
  end
  for key, entry in pairs(instances) do
    if type(entry) == 'table' then
      local id = tonumber(entry.equipment)
      if id and OUR_EQUIPMENT[id] then
        local decorations = {}
        if type(entry.decorations) == 'table' then
          for i = 1, #entry.decorations do
            decorations[#decorations + 1] = json_number(entry.decorations[i])
          end
        end
        local obj = {
          '{"instance":' .. json_number(tonumber(key) or 0),
          '"id":' .. json_number(id),
          '"level":' .. json_number((tonumber(entry.upgrade) or 0) + 1),
          '"decorations":' .. join_dec(decorations) .. '}',
        }
        equipment[#equipment + 1] = table.concat(obj, ',')
        if tonumber(key) == equipped_instance then equipped_id = id end
      end
    end
  end
  table.sort(equipment, function(a, b)
    local ia = tonumber(a:match('"instance":(%d+)')) or 0
    local ib = tonumber(b:match('"instance":(%d+)')) or 0
    return ia < ib
  end)
  local item_list = {}
  for id, count in pairs(item_counts) do
    item_list[#item_list + 1] = { id = id, count = count }
  end
  table.sort(item_list, function(a, b) return a.id < b.id end)
  local item_json = {}
  for _, it in ipairs(item_list) do
    item_json[#item_json + 1] =
      '{"id":' .. json_number(it.id) .. ',"count":' .. json_number(it.count) .. '}'
  end
  return {
    slot = slot,
    host_file = host_file,
    host_version = tonumber(doc and doc.version) or 0,
    items = item_json,
    equipment = equipment,
    equipped_instance = (equipped_id and equipped_instance) or 0,
    equipped_id = equipped_id or 0,
  }
end

local function encode_save(revision, slots)
  local out = {}
  out[#out + 1] = '{'
  out[#out + 1] = '  "format": ' .. json_string(EXT_FORMAT) .. ','
  out[#out + 1] = '  "schema": ' .. json_number(EXT_SCHEMA) .. ','
  out[#out + 1] = '  "mod": "accel-axe-official",'
  out[#out + 1] = '  "mod_version": ' .. json_string(mod_version) .. ','
  out[#out + 1] = '  "revision": ' .. json_number(revision) .. ','
  out[#out + 1] = '  "slots": {'
  local slot_numbers = {}
  for s in pairs(slots) do slot_numbers[#slot_numbers + 1] = s end
  table.sort(slot_numbers)
  for si, s in ipairs(slot_numbers) do
    local v = slots[s]
    out[#out + 1] = '    ' .. json_string(tostring(s)) .. ': {'
    out[#out + 1] = '      "host_file": ' .. json_string(v.host_file) .. ','
    out[#out + 1] = '      "host_version": ' .. json_number(v.host_version) .. ','
    out[#out + 1] = '      "custom_items": ' .. join_dec(v.items) .. ','
    out[#out + 1] = '      "custom_equipment": ' .. join_dec(v.equipment) .. ','
    out[#out + 1] = '      "equipped_instance": ' .. json_number(v.equipped_instance) .. ','
    out[#out + 1] = '      "equipped_id": ' .. json_number(v.equipped_id)
    out[#out + 1] = '    }' .. (si < #slot_numbers and ',' or '')
  end
  out[#out + 1] = '  }'
  out[#out + 1] = '}'
  return table.concat(out, '\n') .. '\n'
end

local function canonical_slots(slots)
  local keys = {}
  for s in pairs(slots) do keys[#keys + 1] = s end
  table.sort(keys)
  local out = {}
  for _, s in ipairs(keys) do
    local v = slots[s]
    out[#out + 1] = tostring(s) .. '=' .. v.host_file .. ':' .. tostring(v.host_version)
      .. '|' .. table.concat(v.items, ',') .. '|' .. table.concat(v.equipment, ',')
      .. '|' .. tostring(v.equipped_instance) .. '|' .. tostring(v.equipped_id)
  end
  return table.concat(out, ';')
end

local loaded = false
local frame = 0
local last_poll = -1000000
local poll_interval = 180 -- about 3 s at 60 Hz
local revision = 0
local previous_slots = nil
local last_written_canonical = nil
local wrote_once = false
local first_scan = true

local function scan_all()
  local slots = {}
  if type(previous_slots) == 'table' then
    for s, v in pairs(previous_slots) do slots[s] = v end
  end
  local any_host = false
  for s = 0, 2 do
    local rel = string.format(HOST_FORMAT, s)
    if rm.save_exists(rel) then
      any_host = true
      local ok, raw = pcall(rm.save_read, rel, MAX_HOST_BYTES)
      if not ok then
        rm.log('error', string.format('accel-axe-ext: cannot read %s (%s); keeping the previous mod snapshot',
          rel, tostring(raw)))
      else
        local ok2, doc = pcall(decode_json, raw)
        if not ok2 or type(doc) ~= 'table' then
          rm.log('error', string.format('accel-axe-ext: invalid %s (%s); keeping the previous mod snapshot',
            rel, tostring(doc)))
        else
          slots[s] = build_slot(s, rel, doc)
        end
      end
    end
  end
  return slots, any_host
end

local function persist()
  local slots, any_host = scan_all()
  local canonical = canonical_slots(slots)
  if loaded and canonical == last_written_canonical then
    return
  end
  local new_revision = revision + 1
  local payload = encode_save(new_revision, slots)
  local ok, err = pcall(rm.save_write, EXT_PATH, payload)
  if not ok then
    rm.log('error', string.format('accel-axe-ext: write %s failed: %s', EXT_PATH, tostring(err)))
    return
  end
  revision = new_revision
  previous_slots = slots
  last_written_canonical = canonical
  local eq_count, item_count, slot_count = 0, 0, 0
  for _, v in pairs(slots) do
    slot_count = slot_count + 1
    eq_count = eq_count + #v.equipment
    item_count = item_count + #v.items
  end
  rm.log('info', string.format(
    'accel-axe-ext: wrote %s revision=%d slots=%d custom_equipment=%d custom_items=%d',
    EXT_PATH, revision, slot_count, eq_count, item_count))
  if not any_host then
    rm.log('info', 'accel-axe-ext: no host relink-content sidecar yet; empty extension is ready')
  end
end

local function load_previous()
  if not rm.save_exists(EXT_PATH) then return end
  local ok, raw = pcall(rm.save_read, EXT_PATH, MAX_HOST_BYTES)
  if not ok then
    rm.log('error', 'accel-axe-ext: cannot read existing extension: ' .. tostring(raw))
    return
  end
  local ok2, doc = pcall(decode_json, raw)
  if not ok2 or type(doc) ~= 'table' or doc.format ~= EXT_FORMAT or tonumber(doc.schema) ~= EXT_SCHEMA then
    rm.log('error', 'accel-axe-ext: existing extension is invalid; rebuilding')
    return
  end
  if type(doc.slots) ~= 'table' then
    rm.log('error', 'accel-axe-ext: existing extension has no slots; rebuilding')
    return
  end
  revision = tonumber(doc.revision) or 0
  previous_slots = {}
  local equipment, items = 0, 0
  local slot_count = 0
  for key, v in pairs(doc.slots) do
    local slot = tonumber(key)
    if slot and slot >= 0 and slot <= 2 and type(v) == 'table' then
      local equipment_list = {}
      for _, e in ipairs(type(v.custom_equipment) == 'table' and v.custom_equipment or {}) do
        local instance = tonumber(e.instance) or 0
        local id = tonumber(e.id) or 0
        local level = tonumber(e.level) or 1
        local decorations = {}
        for _, d in ipairs(type(e.decorations) == 'table' and e.decorations or {}) do
          decorations[#decorations + 1] = json_number(tonumber(d) or 0)
        end
        if OUR_EQUIPMENT[id] then
          equipment_list[#equipment_list + 1] = '{"instance":' .. json_number(instance)
            .. ',"id":' .. json_number(id) .. ',"level":' .. json_number(level)
            .. ',"decorations":' .. join_dec(decorations) .. '}'
        end
      end
      table.sort(equipment_list, function(a, b)
        return (tonumber(a:match('"instance":(%d+)')) or 0)
          < (tonumber(b:match('"instance":(%d+)')) or 0)
      end)
      local item_list = {}
      for _, it in ipairs(type(v.custom_items) == 'table' and v.custom_items or {}) do
        local id = tonumber(it.id) or 0
        local count = tonumber(it.count) or 0
        if OUR_ITEMS[id] then
          item_list[#item_list + 1] =
            '{"id":' .. json_number(id) .. ',"count":' .. json_number(count) .. '}'
        end
      end
      table.sort(item_list, function(a, b)
        return (tonumber(a:match('"id":(%d+)')) or 0) < (tonumber(b:match('"id":(%d+)')) or 0)
      end)
      local slot_data = {
        slot = slot,
        host_file = tostring(v.host_file or string.format(HOST_FORMAT, slot)),
        host_version = tonumber(v.host_version) or 0,
        items = item_list,
        equipment = equipment_list,
        equipped_instance = tonumber(v.equipped_instance) or 0,
        equipped_id = tonumber(v.equipped_id) or 0,
      }
      previous_slots[slot] = slot_data
      slot_count = slot_count + 1
      equipment = equipment + #equipment_list
      items = items + #item_list
    end
  end
  last_written_canonical = canonical_slots(previous_slots)
  rm.log('info', string.format(
    'accel-axe-ext: loaded %s revision=%d slots=%d custom_equipment=%d custom_items=%d',
    EXT_PATH, revision, slot_count, equipment, items))
end

local function frame_event()
  frame = frame + 1
  if first_scan or frame - last_poll >= poll_interval then
    first_scan = false
    last_poll = frame
    if not loaded then
      loaded = true
      load_previous()
    end
    persist()
  end
end

-- Register after the helper definitions, once.
local ok, handle_or_err = rm.event('host.frame', frame_event)
if not ok then
  rm.log('error', 'accel-axe-ext: could not register host.frame: ' .. tostring(handle_or_err))
else
  rm.log('info', 'accel-axe-ext: host.frame registered')
end

return M
