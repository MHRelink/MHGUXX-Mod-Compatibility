-- 0.13.7 in-game Hunter's Notes weapon operation guide for Accel Axe.
--
-- The stock content batch schema has no manual field, so this module adds
-- one read-only page book to the same two-level GU menu used by the native
-- weapons.  It follows the reference implementation's page grammar:
--   * pages are separated by one blank line;
--   * the first line is the page heading;
--   * a table page has input<TAB>action lines and at most nine rows;
--   * {X}, {A}, {R}, {ANALOG}, ... become the stock button icons.
-- Only official Runtime Mods hooks, call control and guest-memory helpers
-- are used.  No host file or executable is modified.
local base = (rm.game_base and rm.game_base()) or 0x200000

local FIRST_EXTENSION = 15
local BOOK_ICON = 253
local STYLE_NAME = '爆速斧'
local ROWS = { 9, 10, 11, 12, 13, 16, 15, 14 }
local UI_HEADER = 0x27
local UI_BODY = 0x11

local MACROS = {
  { '{X}', 'PAD_X' },
  { '{A}', 'PAD_A' },
  { '{B}', 'PAD_B' },
  { '{R}', 'PAD_R' },
  { '{Y}', 'PAD_Y' },
  { '{ZL}', 'PAD_ZL' },
  { '{ZR}', 'PAD_ZR' },
  { '{ANALOG}', 'ANALOG' },
  { '{ANALOG_U}', 'ANALOG_U' },
  { '{ANALOG_D}', 'ANALOG_D' },
  { '{ANALOG_L}', 'ANALOG_L' },
  { '{ANALOG_R}', 'ANALOG_R' },
}

local pages = nil
local page_row_ids = nil
local native_extension_books = nil
local our_group = nil
local empty_string = nil
local logged_group = nil
local logged_open = false
local logged_call_error = false
local logged_page_fallback = false

local function log(level, message)
  rm.log(level, 'accel-axe-manual: ' .. message)
end

local function read_bytes(addr, count)
  if type(addr) ~= 'number' or addr == 0 or count <= 0 then return nil end
  local ok, data = pcall(rm.guest_read_bytes, addr, count)
  if ok and type(data) == 'string' and #data == count then return data end
  return nil
end

local function read_u8(addr)
  local data = read_bytes(addr, 1)
  return data and data:byte(1) or nil
end

local function read_u32(addr)
  local data = read_bytes(addr, 4)
  return data and string.unpack('<I4', data) or nil
end

local function write_u8(addr, value)
  if type(addr) ~= 'number' or addr == 0 or type(value) ~= 'number' then return false end
  local ok = pcall(rm.guest_write_bytes, addr, string.char(value & 0xff))
  return ok
end

local function write_u32(addr, value)
  if type(addr) ~= 'number' or addr == 0 or type(value) ~= 'number' then return false end
  local ok = pcall(rm.guest_write_bytes, addr, string.pack('<I4', value))
  return ok
end

local function guest(fn, ...)
  if type(fn) ~= 'number' or fn == 0 then return nil end
  local ok, result = pcall(rm.guest_call, fn, ...)
  if not ok then
    if not logged_call_error then
      logged_call_error = true
      log('error', 'guest UI call failed: ' .. tostring(result))
    end
    return nil
  end
  return result
end

local function gu(offset, ...)
  return guest(base + offset, ...)
end

local function alloc_string(text)
  if type(text) ~= 'string' then return nil, 'not a string' end
  local ptr = rm.guest_alloc(#text + 1)
  if type(ptr) ~= 'number' or ptr == 0 then return nil, 'guest_alloc failed' end
  local ok, err = pcall(rm.guest_write_bytes, ptr, text .. '\0')
  if not ok then return nil, tostring(err) end
  return ptr
end

local function expand_macros(text)
  for _, macro in ipairs(MACROS) do
    local key, icon = macro[1], macro[2]
    text = text:gsub(key, '<SIZE 28><COL E6E6E6FF><ICON ' .. icon .. '></COL></SIZE>')
  end
  return text
end

local function split_pages(text)
  local out = {}
  local pos = 1
  while pos <= #text do
    local first, last = text:find('\n\n', pos, true)
    if not first then
      local tail = text:sub(pos)
      if tail ~= '' then out[#out + 1] = tail end
      break
    end
    local block = text:sub(pos, first - 1)
    if block == '' then return nil, 'empty page' end
    out[#out + 1] = block
    pos = last + 1
  end
  return out
end

local function parse_page(block, number)
  local expanded = expand_macros(block)
  local lines = {}
  for line in (expanded .. '\n'):gmatch('([^\n]*)\n') do
    lines[#lines + 1] = line
  end
  local heading = lines[1]
  if not heading or heading == '' then
    return nil, 'page ' .. number .. ': missing heading'
  end
  if heading:find('\t', 1, true) then
    return nil, 'page ' .. number .. ': heading contains a tab'
  end
  local table_page = false
  for i = 2, #lines do
    if lines[i]:find('\t', 1, true) then table_page = true end
  end
  local rows = {}
  local body = ''
  if table_page then
    for i = 2, #lines do
      local input, action = lines[i]:match('^([^\t]+)\t([^\t]+)$')
      if not input or input == '' or action == '' then
        return nil, 'page ' .. number .. ': malformed table row ' .. (i - 1)
      end
      if #rows >= 9 then
        return nil, 'page ' .. number .. ': more than nine rows'
      end
      rows[#rows + 1] = { input = input, action = action }
    end
    if #rows == 0 then
      return nil, 'page ' .. number .. ': empty table'
    end
  else
    local body_lines = {}
    for i = 2, #lines do body_lines[#body_lines + 1] = lines[i] end
    body = table.concat(body_lines, '\n')
  end
  return {
    heading = heading,
    table = table_page,
    rows = rows,
    body = body:gsub('\t', '　'):gsub('\n', '\r\n'),
  }
end

local function parse_manual(text)
  if type(text) ~= 'string' or text == '' then return nil, 'manual.txt is empty' end
  text = text:gsub('^\239\187\191', ''):gsub('\r\n', '\n'):gsub('\r', '\n')
  text = text:match('^%s*(.-)%s*$')
  if not text or text == '' then return nil, 'manual.txt is blank' end
  local blocks, split_error = split_pages(text)
  if not blocks then return nil, split_error end
  if #blocks > 255 then return nil, 'more than 255 pages' end
  local out = {}
  for i, block in ipairs(blocks) do
    local page, page_error = parse_page(block, i)
    if not page then return nil, page_error end
    out[i] = page
  end
  return out
end

local function build_strings(parsed)
  empty_string, _ = alloc_string('')
  if not empty_string then return nil, 'cannot allocate empty string' end
  for i, page in ipairs(parsed) do
    local ptr, err = alloc_string(page.heading)
    if not ptr then return nil, 'page ' .. i .. ' heading: ' .. tostring(err) end
    page.heading_ptr = ptr
    ptr, err = alloc_string(page.body)
    if not ptr then return nil, 'page ' .. i .. ' body: ' .. tostring(err) end
    page.body_ptr = ptr
    if page.table then
      page.input_ptrs, page.action_ptrs = {}, {}
      for j, row in ipairs(page.rows) do
        local input, input_error = alloc_string(row.input)
        if not input then
          return nil, 'page ' .. i .. ' row ' .. j .. ' input: ' .. tostring(input_error)
        end
        local action, action_error = alloc_string(row.action)
        if not action then
          return nil, 'page ' .. i .. ' row ' .. j .. ' action: ' .. tostring(action_error)
        end
        page.input_ptrs[j] = input
        page.action_ptrs[j] = action
      end
    end
  end
  local name, name_error = alloc_string(STYLE_NAME)
  if not name then return nil, 'style name: ' .. tostring(name_error) end
  return name
end

local function group_index(panel)
  local object = read_u32(panel + 92)
  if not object or object == 0 then return nil end
  return read_u8(object + 1)
end

local function cursor_page(panel)
  local cursor = read_u32(panel + 76)
  if not cursor or cursor == 0 then return nil end
  local vtable = read_u32(cursor)
  if not vtable or vtable == 0 then return nil end
  local method = read_u32(vtable + 36)
  if not method or method == 0 then return nil end
  local page = guest(method, cursor)
  if type(page) ~= 'number' then return nil end
  return page
end

local style_name_ptr = nil

local function draw_list_row(panel, row, style_row)
  local layout = read_u32(panel + 36)
  if not layout or layout == 0 then return end
  gu(0x54533c, layout, row, 1)
  gu(0x56e530, panel, row, 1, 1)
  local color = gu(0x550354, 1, 0, 0, 0)
  gu(0x56e6fc, panel, row, 1, type(color) == 'number' and color or 0)
  if style_row then
    gu(0x56e538, panel, row, 1000051)
    gu(0x56e808, panel, row, 1, style_name_ptr)
  else
    gu(0x56e538, panel, row, 1000052)
    gu(0x56e6a8, panel, row, 2, 0, BOOK_ICON)
    gu(0x56e808, panel, row, 1, style_name_ptr)
  end
end

local function is_our_detail(panel)
  if not our_group then return false end
  if read_u8(panel + 83) ~= 255 then return false end
  if read_u8(panel + 81) ~= our_group then return false end
  -- Every extension group has no stock style rows, so our only style is row 0.
  return read_u8(panel + 82) == 0
end

local function on_notes_count(call)
  local result = rm.call_next(call)
  local panel = rm.call_arg(call, 0)
  if type(panel) ~= 'number' or panel == 0 then return result end
  local phase = read_u8(panel + 88)
  if phase == 1 then
    local base_count = read_u8(panel + 80)
    if not base_count then return result end
    if base_count == 255 then
      if logged_group ~= 'full' then
        logged_group = 'full'
        log('error', 'Hunter\'s Notes is full; cannot append the Accel Axe guide')
      end
      return result
    end
    if base_count >= FIRST_EXTENSION then
      native_extension_books = base_count - FIRST_EXTENSION
    else
      -- This host has no native manual extension hook.  Keep the standard
      -- 15 weapon groups and place the guide after them.
      native_extension_books = 0
    end
    our_group = FIRST_EXTENSION + native_extension_books
    if our_group <= 254 then
      write_u8(panel + 80, base_count + 1)
      if logged_group ~= our_group then
        logged_group = our_group
        log('info', string.format(
          'guide appended after native books: group=%d native_extensions=%d pages=%d',
          our_group, native_extension_books, #pages))
      end
    else
      if logged_group ~= 'full' then
        logged_group = 'full'
        log('error', 'Hunter\'s Notes index is full; cannot append the Accel Axe guide')
      end
    end
  elseif phase == 2 then
    local index = group_index(panel)
    if our_group and index == our_group then
      write_u8(panel + 80, 1)
    end
  end
  return result
end

local function on_notes_list(call)
  local result = rm.call_next(call)
  local panel = rm.call_arg(call, 0)
  if type(panel) ~= 'number' or panel == 0 or not our_group then return result end
  local total = read_u8(panel + 80)
  local phase = read_u8(panel + 88)
  if not total or not phase then return result end
  local page = cursor_page(panel)
  if not page then return result end
  local first = 8 * page
  if phase == 1 then
    local offset = our_group - first
    local row = ROWS[offset + 1]
    if offset >= 0 and offset < 8 and total > our_group and row then
      draw_list_row(panel, row, false)
    end
  elseif phase == 2 then
    local index = group_index(panel)
    local offset = 0 - first
    local row = ROWS[offset + 1]
    if index == our_group and offset >= 0 and offset < 8 and total > 0 and row then
      draw_list_row(panel, row, true)
    end
  end
  return result
end

local function on_notes_pages(call)
  local panel = rm.call_arg(call, 0)
  local cursor = rm.call_arg(call, 1)
  if type(panel) ~= 'number' or panel == 0 or type(cursor) ~= 'number'
      or cursor == 0 or not is_our_detail(panel) then
    return rm.call_next(call)
  end
  write_u32(panel + 76, cursor)
  write_u8(panel + 80, #pages)
  gu(0x54edec, cursor, 1, 0, 0)
  gu(0x54ee34, cursor, #pages, 10)
  local arrows = read_u32(panel + 84)
  local result = 0
  if arrows and arrows ~= 0 then
    write_u32(arrows + 124, cursor)
    local value = gu(0x600de4, arrows, 1)
    if type(value) == 'number' then result = value end
  end
  rm.call_skip(call, result)
end

local function on_notes_draw(call)
  local panel = rm.call_arg(call, 0)
  if type(panel) ~= 'number' or panel == 0 or not is_our_detail(panel) then
    return rm.call_next(call)
  end
  local layout = read_u32(panel + 36)
  local cursor = read_u32(panel + 76)
  if not layout or layout == 0 or not cursor or cursor == 0 then
    if not logged_page_fallback then
      logged_page_fallback = true
      log('error', 'guide detail panel has no layout/cursor; falling back to native draw')
    end
    return rm.call_next(call)
  end
  local page_no = cursor_page(panel)
  if not page_no then page_no = 0 end
  page_no = math.floor(page_no) + 1
  if page_no < 1 then page_no = 1 end
  if page_no > #pages then page_no = #pages end
  local page = pages[page_no]
  local table_page = page.table
  local title_ptr = table_page and page.heading_ptr or style_name_ptr

  gu(0x65eb68, 0)
  gu(0x54533c, layout, UI_HEADER, 1)
  gu(0x56e538, panel, UI_HEADER, 1000006)
  gu(0x56e808, panel, UI_HEADER, 2, style_name_ptr)
  gu(0x56e6a8, panel, UI_HEADER, 3, 0, BOOK_ICON)
  gu(0x56e808, panel, 3, 2, title_ptr)
  gu(0x54533c, layout, 0, table_page and 1 or 0)
  gu(0x54533c, layout, 0x10, table_page and 0 or 1)
  gu(0x54533c, layout, 0x13, 0)
  if not table_page then
    local result = gu(0x56e808, panel, UI_BODY, 1, page.body_ptr)
    rm.call_skip(call, type(result) == 'number' and result or 0)
    return
  end
  for i = 1, 9 do
    local row = page_row_ids and page_row_ids[i] or 0
    local input = page.input_ptrs[i] or empty_string
    local action = page.action_ptrs[i] or empty_string
    gu(0x56e808, panel, row, 2, input)
    gu(0x56e808, panel, row, 3, action)
  end
  if not logged_open then
    logged_open = true
    log('info', string.format('guide opened: pages=%d', #pages))
  end
  rm.call_skip(call, 0)
end

local function install()
  local source = rm.asset_read and rm.asset_read('manual.txt')
  local parsed, parse_error = parse_manual(source)
  if not parsed then
    log('error', 'manual.txt invalid: ' .. tostring(parse_error))
    return false
  end
  local name, build_error = build_strings(parsed)
  if not name then
    log('error', 'cannot prepare guide strings: ' .. tostring(build_error))
    return false
  end
  pages = parsed
  style_name_ptr = name
  local row_data = read_bytes(base + 0x163b0d4, 9)
  if not row_data then
    log('error', 'cannot read the native table row list')
    return false
  end
  page_row_ids = {}
  for i = 1, 9 do page_row_ids[i] = row_data:byte(i) end

  local hooks = {
    { 0x5b1294, on_notes_count, 'count' },
    { 0x5b0f70, on_notes_list, 'list' },
    { 0x646a3c, on_notes_pages, 'pages' },
    { 0x646ad0, on_notes_draw, 'draw' },
  }
  for _, hook in ipairs(hooks) do
    local handle, hook_error = rm.hook(base + hook[1], rm.AROUND, 0, hook[2])
    if not handle then
      log('error', 'guide ' .. hook[3] .. ' hook failed: ' .. tostring(hook_error))
      return false
    end
  end
  log('info', string.format('Hunter\'s Notes guide installed (%d pages)', #pages))
  return true
end

install()
