-- Accel Axe trade verification adapter for the host cheat
-- "全生产制造列表无需素材 / Make All Produce List".
--
-- The cheat patches four production checks; in particular the stock GU
-- material-total query at main+0x54fec0 now always returns 777, while the
-- real debit at main+0x54ff80 is untouched. Relink independently validates
-- an equipped/forged item by reading the material total before and after its
-- real GU debit. With the cheat active both reads return 777, so that check
-- cannot observe the deduction and would roll the successful craft back.
--
-- This adapter keeps the real content.json recipes and lets GU perform its
-- normal real deduction. Only during one of the two smithy transaction
-- entry points does it maintain a per-item virtual count based on the
-- cheat-visible total: each real debit lowers the virtual count by the
-- requested quantity. Relink's post-debit check then observes the same
-- 777 -> 777 - quantity transition as for a stock weapon. Nothing is
-- persisted and the virtual table is discarded as soon as the commit
-- returns; outside the commit every material query goes straight to GU.
--
-- Only official Runtime Mods APIs are used: rm.hook, rm.call_arg,
-- rm.call_next, rm.call_result, rm.call_set_result, rm.guest_call,
-- rm.game_base, rm.guest_read_u32, rm.event and rm.log. No host code or
-- extension ABI.
local base = (rm.game_base and rm.game_base()) or 0x200000

local CHEAT_SITE = 0x54fec0
local STOCK_CHEAT_WORD = 0xE0800005 -- stock ADD r0,r0,r5 at this site
local MATERIAL_COUNT = 0x54fe8c -- sub_6054FE8C(item): pouch + box total
local MATERIAL_SPEND = 0x54ff80 -- sub_6054FF80(item, quantity): real debit
local TRADE_COMMITS = {
  { offset = 0x6fb224, label = 'smithy-forge' },
  { offset = 0x702d9c, label = 'smithy-upgrade' },
}

local session = nil
local querying_count = false
local hooks_installed = false
local install_failed = false
local cheat_state = false

-- The host F1 cheat page can turn the named cheat on or off at runtime and
-- rewrites the instruction at main+0x54fec0 in both directions.  The adapter
-- is always loaded, watches that word, and installs its trade hooks when the
-- cheat is first needed.  Hooks installed later remain pass-through whenever
-- the word is back at its stock value.
local function read_cheat_word()
  if not rm.guest_read_u32 then return nil end
  local ok, value = pcall(rm.guest_read_u32, base + CHEAT_SITE)
  if ok and type(value) == 'number' then return value end
  return nil
end

local function cheat_is_active()
  local word = read_cheat_word()
  if word ~= nil then cheat_state = word ~= STOCK_CHEAT_WORD end
  return cheat_state
end

local initial_word = read_cheat_word()
if initial_word ~= nil then cheat_state = initial_word ~= STOCK_CHEAT_WORD end

local function query_material_count(item)
  if not rm.guest_call then return nil end
  querying_count = true
  local ok, value = pcall(rm.guest_call, base + MATERIAL_COUNT, item)
  querying_count = false
  if ok and type(value) == 'number' then return value end
  return nil
end

local function on_material_count(call)
  if not cheat_is_active() or querying_count or session == nil then
    return rm.call_next(call)
  end
  local item = rm.call_arg(call, 0)
  if type(item) ~= 'number' then return rm.call_next(call) end

  local remaining = session.shadow[item]
  if remaining ~= nil then
    -- Preserve the pre-cheat 777 -> 777-quantity transition for the
    -- host's own after-debit verification. Run the rest of the hook chain
    -- first so a mod's AFTER material-count adjustment (for example
    -- gu-levels) still receives its callback, then replace only the value
    -- observed by this transaction.
    rm.call_next(call)
    rm.call_set_result(call, remaining)
    return
  end

  -- Let the normal (cheat-patched) query answer. Remember its value so a
  -- subsequent debit for this item can use the same starting total.
  rm.call_next(call)
  local result = rm.call_result(call)
  if type(result) == 'number' and session.seen[item] == nil then
    session.seen[item] = result
  end
end

local function on_material_spend(call)
  if not cheat_is_active() or session == nil then return rm.call_next(call) end
  local item = rm.call_arg(call, 0)
  local quantity = rm.call_arg(call, 1)
  if type(item) ~= 'number' or type(quantity) ~= 'number'
      or item == 0 or quantity <= 0 then
    return rm.call_next(call)
  end

  local before = session.shadow[item]
  if before == nil then
    before = session.seen[item]
    if before == nil then
      -- complete_at's normal check() reads the total first, so this is only
      -- a fallback for a transaction that skipped that read. Call the real
      -- getter while bypassing our own shadow handling once.
      before = query_material_count(item) or 0
      session.seen[item] = before
    end
  end
  local remaining = before - quantity
  if remaining < 0 then remaining = 0 end
  session.shadow[item] = remaining
  session.debits[item] = (session.debits[item] or 0) + quantity
  rm.log('info', string.format(
    'accel-axe-trade: MATERIAL item=%d virtual=%d->%d debit=%d',
    item, before, remaining, quantity))

  -- GU still performs the real pouch/box debit exactly as it does for a
  -- stock recipe. The cheat can make the selection possible without enough
  -- real material; GU's own partial-debit behavior is left untouched.
  rm.call_next(call)
end

local function on_trade_commit(call, label)
  if not cheat_is_active() or session ~= nil then
    -- A nested trade call belongs to the already active transaction.
    return rm.call_next(call)
  end
  session = { seen = {}, shadow = {}, debits = {} }
  local ok, err = pcall(rm.call_next, call)
  local finished = session
  session = nil

  local items = {}
  for item in pairs(finished.debits) do items[#items + 1] = item end
  table.sort(items)
  if #items > 0 then
    local parts = {}
    for _, item in ipairs(items) do
      parts[#parts + 1] = string.format(
        'item=%d debit=%d remaining=%d', item, finished.debits[item],
        finished.shadow[item] or -1)
    end
    rm.log('info', string.format(
      'accel-axe-trade: COMMIT %s complete: %s', label,
      table.concat(parts, ', ')))
  end
  if not ok then
    rm.log('error', string.format(
      'accel-axe-trade: COMMIT %s failed: %s', label, tostring(err)))
    error(err)
  end
end

local function install_adapter()
  if hooks_installed or install_failed then return hooks_installed end
  local installed = true
  local function install(offset, callback, label)
    local handle, err = rm.hook(base + offset, rm.AROUND, 0, callback)
    if not handle then
      installed = false
      rm.log('error', string.format(
        'accel-axe-trade: %s hook at %08x failed: %s', label,
        base + offset, tostring(err)))
    else
      rm.log('info', string.format(
        'accel-axe-trade: %s hook installed at %08x (AROUND)', label,
        base + offset))
    end
  end

  install(MATERIAL_COUNT, on_material_count, 'material-count')
  install(MATERIAL_SPEND, on_material_spend, 'material-debit')
  for _, entry in ipairs(TRADE_COMMITS) do
    install(entry.offset, function(call)
      on_trade_commit(call, entry.label)
    end, entry.label)
  end

  if not installed then
    install_failed = true
    rm.log('error',
      'accel-axe-trade: material-free trade compatibility is incomplete')
    return false
  end
  hooks_installed = true
  rm.log('info',
    'accel-axe-trade: material-free trade compatibility active (content.json recipes retained)')
  return true
end

if cheat_is_active() then
  install_adapter()
else
  rm.log('info',
    'accel-axe-trade: cheat is off at startup; waiting for a runtime F1 toggle')
  local watch_ok, watch_err = pcall(function()
    local handle, event_err = rm.event('host.frame', function()
      if hooks_installed or install_failed then return end
      if not cheat_is_active() then return end
      rm.log('info', string.format(
        'accel-axe-trade: runtime cheat enabled at main+%x; installing scoped trade adapter',
        CHEAT_SITE))
      local ok, err = pcall(install_adapter)
      if not ok then
        install_failed = true
        rm.log('error',
          'accel-axe-trade: runtime adapter installation failed: ' .. tostring(err))
      end
    end)
    if not handle then
      install_failed = true
      rm.log('error',
        'accel-axe-trade: runtime cheat watch registration failed: '
        .. tostring(event_err))
    end
  end)
  if not watch_ok then
    install_failed = true
    rm.log('error',
      'accel-axe-trade: runtime cheat watch failed: ' .. tostring(watch_err))
  end
end
