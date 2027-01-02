-- 发动技能显示 · RM (read-only Runtime Mods HUD)
-- Port of the Forge NRO "发动技能显示 v1.0" to the current Runtime Mods API.
-- No Forge, no old SDK frontend, no hooks and no guest writes are used.
-- 署名：东，二次修改 艾欧迪奥
--
-- 仓库维护版：在 v2.3.0 原包上恢复 v2.1.0 的秘传珠显示规则（见 BUILD.md）。
-- v2.3.0 原包修改补丁（基于原作者“东”的 v2.0.0，仅改 HUD 布局，不动技能读取/判定）：
--   1) HUD 位置可调：F1 两个滑条 pos_x/pos_y（1440x766 参考画布），越界自动贴边；
--   2) 字号可调：F1 滑条 font_scale（60~300%），行高/底框/留白/阴影同比缩放；
--   3) 调整模式开关 adjust_mode（setting_bool）：开=单指拖动+双指捏合缩放且实时预览，
--      松手自动存盘；关=位置立即固定（每帧从宿主配置读，不依赖重载模组）；
--   4) 城镇等非任务场景用 4 行示例数据预览，便于先摆位再进任务。
--   坐标换算：dx/dy 为“窗口高度单位”，x 方向 1440/aspect、y 方向 766（aspect = w/h）。

local skill_source, skill_err = rm.asset_read("lib/skills.lua")
if not skill_source then
    error("发动技能显示 RM: cannot read lib/skills.lua: " .. tostring(skill_err))
end
local skill_chunk, chunk_err = load(skill_source, "@lib/skills.lua")
if not skill_chunk then
    error("发动技能显示 RM: cannot parse lib/skills.lua: " .. tostring(chunk_err))
end
local skills = skill_chunk()
local SHOW_KEY = "show_hud"
local cached_rows = nil
local last_status = nil
local hud_draw_confirmed = false

local function set_status(text)
    if text == last_status then return end
    last_status = text
    rm.log("info", "发动技能显示 RM v2.3.0: " .. text)
end

rm.setting_bool {
    id = SHOW_KEY,
    page = "mods",
    key = SHOW_KEY,
    label = "显示发动技能 HUD",
    help = "任务内屏幕左侧显示已装备技能的发动状态。只读，不修改珠子、技能或存档。",
    default = true,
}

local POS_X_KEY   = "pos_x"
local POS_Y_KEY   = "pos_y"
local SCALE_KEY   = "font_scale"

-- 位置以 1440x766 的参考画布计，实际渲染时按屏幕内容尺寸等比换算；字号单独缩放。

local ADJ_KEY = "adjust_mode"
local cfg = { x = 16, y = 316, scale = 100 }
local saved_loaded = false
local last_slider = nil
local edit = { on = false, mode = nil, bx = 0, by = 0, bdx = 0, bdy = 0, s0 = 100, d0 = 1.0 }

local function clamp(v, lo, hi)
    if v < lo then return lo end
    if v > hi then return hi end
    return v
end

local function slider_values()
    local sx0 = rm.config_get_float(POS_X_KEY)
    local sy0 = rm.config_get_float(POS_Y_KEY)
    local sc0 = rm.config_get_float(SCALE_KEY)
    if type(sx0) ~= "number" then sx0 = 16 end
    if type(sy0) ~= "number" then sy0 = 316 end
    if type(sc0) ~= "number" or sc0 <= 0 then sc0 = 100 end
    return clamp(sx0, 0, 1440), clamp(sy0, 0, 766), clamp(sc0, 60, 300)
end

local function persist()
    local sx0, sy0, sc0 = slider_values()
    local ok = pcall(rm.data_write, "hud_pos.bin",
        string.pack("<ffffff", cfg.x, cfg.y, cfg.scale, sx0, sy0, sc0))
    if ok then
        rm.log("info", string.format("发动技能显示 RM v2.3.0: 保存位置 x=%.0f y=%.0f 字号=%.0f%%", cfg.x, cfg.y, cfg.scale))
    end
end

local function load_saved(sx0, sy0, sc0)
    if saved_loaded then return false end
    saved_loaded = true
    if type(rm.data_read) ~= "function" then return false end
    local ok, d = pcall(rm.data_read, "hud_pos.bin")
    if not ok or type(d) ~= "string" or #d < 12 then return false end
    local x, y, sc, mx, my, ms
    if #d >= 24 then
        x, y, sc, mx, my, ms = string.unpack("<ffffff", d)
    else
        x, y, sc = string.unpack("<fff", d)
    end
    if type(x) ~= "number" or x ~= x or type(y) ~= "number" or y ~= y
        or type(sc) ~= "number" or sc ~= sc or sc <= 0 then return false end
    -- 若滑条在触摸保存之后被改过，以滑条为准；否则用触摸存下的值
    local sliders_changed = (#d >= 24) and
        (math.abs((mx or 0) - sx0) > 0.5 or math.abs((my or 0) - sy0) > 0.5 or math.abs((ms or 0) - sc0) > 0.5)
    if sliders_changed then
        rm.log("info", "发动技能显示 RM v2.3.0: 滑条已改动，采用滑条位置")
        return false
    end
    cfg.x = clamp(x, 0, 1440)
    cfg.y = clamp(y, 0, 766)
    cfg.scale = clamp(sc, 60, 300)
    rm.log("info", string.format("发动技能显示 RM v2.3.0: 读取已存位置 x=%.0f y=%.0f 字号=%.0f%%", cfg.x, cfg.y, cfg.scale))
    return true
end

rm.setting_bool {
    id = ADJ_KEY, page = "mods", key = ADJ_KEY,
    label = "调整模式：开=可拖动/缩放，关=固定位置",
    help = "打开后回到游戏可单指拖动、双指缩放，松手自动保存；调完切回“关”，位置立即固定。",
    default = false,
}

local HINT_COLOR = 0xFFE182FF
local HINT_BG    = 0x0A0E16C8
local BORDER     = 0xFFFFFF80
local PLACEHOLDER = {
    { text = "发动技能",        color = 0xFFE182FF },
    { text = "● 攻击力UP【小】", color = 0x78EBAAFF },
    { text = "○ 弱点特效 未发动", color = 0x969BA0D2 },
    { text = "● 挑战者+2",       color = 0x78EBAAFF },
}

rm.setting_float {
    id = POS_X_KEY, page = "mods", key = POS_X_KEY,
    label = "HUD 左边距", min = 0, max = 1440, step = 4, default = 16,
    help = "以 1440x766 参考画布计。0 = 最左，720 ≈ 屏幕中间，1440 = 最右（超界会自动贴边）。",
}
rm.setting_float {
    id = POS_Y_KEY, page = "mods", key = POS_Y_KEY,
    label = "HUD 上边距", min = 0, max = 766, step = 2, default = 316,
    help = "以 1440x766 参考画布计。0 = 最上，383 ≈ 屏幕中间，766 = 最下。",
}
rm.setting_float {
    id = SCALE_KEY, page = "mods", key = SCALE_KEY,
    label = "字号缩放 (%)", min = 60, max = 300, step = 5, default = 100,
    help = "100 = 原始大小。调大后行高、底框、留白一起放大，100 以下可缩小。",
}

local TITLE_COLOR = 0xFFE182FF
local ON_COLOR    = 0x78EBAAFF
local OFF_COLOR   = 0x969BA0D2
local EQ_COLOR    = 0xAAC8FFF0
local SHADOW      = 0x000000BE
local BG_COLOR    = 0x0A0E1696

local BASE_W = 1440.0
local BASE_H = 766.0
local BASE_X = 16.0
local BASE_Y = 316.0
local FONT_PX = 15.0
local MAX_ROWS = 80

local function u32(addr)
    if type(addr) ~= "number" or addr < 0x01000000 or addr > 0xFFFFFFFC then return 0 end
    return rm.guest_read_u32(addr) or 0
end

local function u8(addr)
    if type(addr) ~= "number" or addr < 0x01000000 or addr > 0xFFFFFFFF then return nil end
    local b = rm.guest_read_bytes(addr, 1)
    if not b or #b < 1 then return nil end
    return string.byte(b, 1)
end

local function u16(addr)
    if type(addr) ~= "number" or addr < 0x01000000 or addr > 0xFFFFFFFE then return nil end
    local b = rm.guest_read_bytes(addr, 2)
    if not b or #b < 2 then return nil end
    local lo, hi = string.byte(b, 1, 2)
    return lo + hi * 256
end

local function i16(addr)
    local v = u16(addr)
    if not v then return nil end
    if v >= 32768 then v = v - 65536 end
    return v
end

local function i32(addr)
    if type(addr) ~= "number" or addr < 0x01000000 or addr > 0xFFFFFFFC then return nil end
    local v = rm.guest_read_u32(addr)
    if not v then return nil end
    if v >= 2147483648 then v = v - 4294967296 end
    return v
end

local function ram(addr)
    return type(addr) == "number" and addr >= 0x01000000 and addr < 0x40000000
end

local function ptr_sane(addr)
    return type(addr) == "number" and addr >= 0x08000000 and addr < 0xF0000000 and addr % 4 == 0
end

local function actor_hp(obj)
    if not ram(obj) then return 0 end
    local mx = i16(obj + 0x13D8)
    if not mx or mx < 30 or mx > 400 then return 0 end
    local hp = i16(obj + 0x13D6)
    if not hp or hp <= 0 or hp > 400 then return 0 end
    return hp
end

local function is_hunter(p)
    if not ptr_sane(p) then return false end
    local vt = u32(p)
    if vt < 0x00200000 or vt >= 0x02347000 or vt % 4 ~= 0 then return false end
    return u32(vt + 4 * 94) == 0x004A2444
end

local function find_local_player(base)
    local gc = u32(base + 0x188CA48)
    local sp = u32(base + 0x1885B58)
    if not ptr_sane(gc) or not ptr_sane(sp) then return 0 end
    local slot = u32(gc + 0x30)
    if slot <= 3 then
        local pl = u32(sp + 0x1c + 4 * slot)
        if ptr_sane(pl) then
            if is_hunter(pl) then return pl end
            local a = u32(pl + 0x15b0)
            if is_hunter(a) then return a end
            local b = u32(pl + 0x3010)
            if is_hunter(b) then return b end
        end
    end
    for i = 0, 3 do
        local p = u32(sp + 0x1c + 4 * i)
        if ptr_sane(p) and actor_hp(p) > 0 then return p end
    end
    return 0
end

local function state_sane(st)
    if not st or st < 0x0C000000 or st >= 0x40000000 then return false end
    local first = u16(st + 4)
    return first ~= nil and first ~= 0 and first ~= 0xFFFF
end

local function current_state(pl)
    if pl == 0 then return 0 end
    local lw = u32(pl + 0x13C4)
    if not ram(lw) then return 0 end
    local st = u32(lw + 396)
    if state_sane(st) then return st end
    return 0
end

local function bit_on(st, id)
    if id >= 352 then return false end
    local word = u32(st + 0x3DC + math.floor(id / 32) * 4)
    return math.floor(word / (2 ^ (id % 32))) % 2 == 1
end

local function solo_in_area(base, pl)
    if not pl then return true end
    local sp = u32(base + 0x1885B58)
    local gc = u32(base + 0x188CA48)
    if not ptr_sane(sp) or not ptr_sane(gc) then return true end
    local me = u32(gc + 0x30)
    if me > 3 then return true end
    local area = u8(pl + 0x1054) or 0
    local here = 0
    for i = 0, 3 do
        local p = u32(sp + 0x1c + 4 * i)
        if ptr_sane(p) and u8(p + 0x1054) == area then here = here + 1 end
    end
    return here <= 1
end

local function weapon_out(pl)
    if not pl then return false end
    local flags = u8(pl + 0x2749)
    return flags ~= nil and flags % 2 == 1
end

local function build_rows(base, pl, st)
    -- 77 native entries, each 12 bytes, first u16 = active skill/effect id.
    local bytes = rm.guest_read_bytes(st + 4, 77 * 12)
    if not bytes or #bytes < 77 * 12 then return nil end

    local rows = { { text = "发动技能", color = TITLE_COLOR } }
    local hp = actor_hp(pl)
    local solo = nil
    local drawn = nil
    for i = 0, 76 do
        local off = i * 12 + 1
        local lo, hi = string.byte(bytes, off, off + 1)
        local id = lo + hi * 256
        if id == 0 then break end
        local label = skills[id]
        local text
        local color
        if not label then
            text = string.format("◇ 技能%d 装备中", id)
            color = EQ_COLOR
        elseif id == 325 then
            if solo == nil then solo = solo_in_area(base, pl) end
            if solo then
                text = "● " .. label .. " 攻击+100"
                color = ON_COLOR
            else
                text = "○ " .. label .. " 未发动"
                color = OFF_COLOR
            end
        elseif id == 340 then
            if hp > 0 and hp <= 40 then
                text = "● " .. label
                color = ON_COLOR
            else
                text = "○ " .. label .. " 未发动"
                color = OFF_COLOR
            end
        elseif id == 342 then
            if drawn == nil then drawn = weapon_out(pl) end
            if drawn then
                text = "● " .. label
                color = ON_COLOR
            else
                text = "○ " .. label .. " 未发动"
                color = OFF_COLOR
            end
        elseif id >= 593 and id <= 643 then
            -- The active row is the display signal for secret-bead effects (#2).
            -- These IDs are outside the native bitmap. Never write effect bits.
            text = "● " .. label
            color = ON_COLOR
        elseif id < 352 then
            if bit_on(st, id) then
                text = "● " .. label
                color = ON_COLOR
            else
                text = "○ " .. label .. " 未发动"
                color = OFF_COLOR
            end
        else
            text = "◇ " .. label .. " 装备中"
            color = EQ_COLOR
        end
        if #rows >= MAX_ROWS then break end
        rows[#rows + 1] = { text = text, color = color }
    end
    if #rows <= 1 then return nil end
    return rows
end

local function update(_dt)
    local show = rm.config_get_bool(SHOW_KEY)
    if show == nil then show = true end
    if not show then
        cached_rows = nil
        hud_draw_confirmed = false
        set_status("HUD hidden by F1 setting")
        return
    end

    local base = rm.game_base()
    if not base or base == 0 then
        cached_rows = nil
        hud_draw_confirmed = false
        set_status("game base not ready")
        return
    end

    -- sQuest + 0x1C is positive during a quest.
    local quest = u32(base + 0x188AD90)
    local timer = nil
    if ram(quest) then timer = i32(quest + 0x1C) end
    if not timer or timer <= 0 then
        cached_rows = nil
        hud_draw_confirmed = false
        set_status("waiting for quest")
        return
    end

    local pl = find_local_player(base)
    if pl == 0 then
        cached_rows = nil
        hud_draw_confirmed = false
        set_status("in quest, waiting for local player")
        return
    end
    local st = current_state(pl)
    if st == 0 then
        cached_rows = nil
        hud_draw_confirmed = false
        set_status("in quest, waiting for skill state")
        return
    end

    cached_rows = build_rows(base, pl, st)
    if cached_rows then
        set_status(string.format("in quest, HUD rows=%d", #cached_rows))
    else
        hud_draw_confirmed = false
        set_status("in quest, no active skill rows")
    end
end


local function sync_from_sliders()
    local sx0, sy0, sc0 = slider_values()
    if last_slider == nil then
        last_slider = { x = sx0, y = sy0, scale = sc0 }
        local used_saved = load_saved(sx0, sy0, sc0)
        if not used_saved then
            cfg.x, cfg.y, cfg.scale = sx0, sy0, sc0
        end
        return
    end
    if sx0 ~= last_slider.x then cfg.x = sx0 end
    if sy0 ~= last_slider.y then cfg.y = sy0 end
    if sc0 ~= last_slider.scale then cfg.scale = sc0 end
    last_slider = { x = sx0, y = sy0, scale = sc0 }
end

local function touch_list()
    if type(rm.touch_points) ~= "function" then return nil end
    local ok2, pts = pcall(rm.touch_points)
    if ok2 and type(pts) == "table" and #pts >= 1 and type(pts[1]) == "table" then return pts end
    return nil
end

local function pair_dist(a, b, aspect)
    local ax = (tonumber(a.x) or 0) * aspect
    local bx = (tonumber(b.x) or 0) * aspect
    local ay = tonumber(a.y) or 0
    local by = tonumber(b.y) or 0
    local dx, dy = ax - bx, ay - by
    return math.sqrt(dx * dx + dy * dy)
end

local function handle_touch(w, h)
    if not edit.on then return end
    local aspect = w / h
    if aspect <= 0 then return end
    local pts = touch_list()

    if pts and #pts >= 2 then
        local d = pair_dist(pts[1], pts[2], aspect)
        if edit.mode ~= 2 then
            edit.mode = 2
            edit.s0 = cfg.scale
            edit.d0 = (d > 0.02) and d or 0.02
            rm.log("info", string.format("发动技能显示 RM v2.3.0: 双指缩放开始 字号=%.0f%%", cfg.scale))
        elseif edit.d0 > 0.001 then
            cfg.scale = clamp(edit.s0 * (d / edit.d0), 60, 300)
        end
    elseif pts then
        local p = pts[1]
        if edit.mode ~= 1 then
            edit.mode = 1
            edit.bx, edit.by = cfg.x, cfg.y
            edit.bdx = tonumber(p.dx) or 0
            edit.bdy = tonumber(p.dy) or 0
        else
            local dx = (tonumber(p.dx) or 0) - edit.bdx
            local dy = (tonumber(p.dy) or 0) - edit.bdy
            cfg.x = clamp(edit.bx + dx * 1440.0 / aspect, 0, 1440)
            cfg.y = clamp(edit.by + dy * 766.0, 0, 766)
        end
    elseif edit.mode then
        edit.mode = nil
        persist()
    end
end

local function outline(l, t, r, b, th, color)
    rm.hud_rect(l, t, r, t + th, color, 0)
    rm.hud_rect(l, b - th, r, b, color, 0)
    rm.hud_rect(l, t, l + th, b, color, 0)
    rm.hud_rect(r - th, t, r, b, color, 0)
end

local function draw_hud(w, h, menu_open)
    if menu_open then return end
    if not w or not h or w <= 0 or h <= 0 then return end

    sync_from_sliders()

    local adj = rm.config_get_bool(ADJ_KEY)
    if adj == nil then adj = false end
    if edit.on ~= adj then
        edit.on = adj
        edit.mode = nil
        if not adj then persist() end
        rm.log("info", "发动技能显示 RM v2.3.0: 调整模式 " .. (adj and "开（可拖动/缩放）" or "关（位置固定）"))
    end

    local rows = cached_rows
    if adj and (not rows or #rows <= 1) then rows = PLACEHOLDER end
    if not rows or #rows <= 1 then return end

    if adj then handle_touch(w, h) end

    local aspect = w / h
    local sx = w / BASE_W
    local sy = h / BASE_H
    local k = cfg.scale / 100.0
    local font = FONT_PX * k

    local maxw = 0
    local line_h = font * 1.36
    for i = 1, #rows do
        local tw = rm.hud_measure(font, rows[i].text)
        if tw and tw > maxw then maxw = tw end
    end
    if maxw <= 0 then maxw = 120.0 * k end

    local pad = 6.0 * sx * k
    local block_w = maxw + pad * 2
    local block_h = line_h * #rows + 8.0 * sy * k

    local x0 = cfg.x * sx
    local y0 = cfg.y * sy

    -- 越界自动贴边，保证整块面板始终留在屏幕内
    if x0 + block_w > w then x0 = w - block_w end
    if x0 < 0 then x0 = 0 end
    if y0 + block_h > h then y0 = h - block_h end
    if y0 < 0 then y0 = 0 end

    local top = y0 - 4.0 * sy * k
    if top < 0 then top = 0 end
    local bottom = y0 + line_h * #rows + 4.0 * sy * k

    local radius = math.min(6.0 * sx, line_h * 0.35)
    rm.hud_rect(x0 - pad, top, x0 + maxw + pad, bottom, BG_COLOR, radius)

    local shadow = 1.2 * k
    local yy = y0
    for i = 1, #rows do
        rm.hud_text(x0 + shadow, yy + shadow, font, SHADOW, rows[i].text)
        rm.hud_text(x0, yy, font, rows[i].color, rows[i].text)
        yy = yy + line_h
    end

    if edit.on then
        local th = math.max(1.0, 1.5 * sx)
        outline(x0 - pad, top, x0 + maxw + pad, bottom, th, BORDER)
        local hf = FONT_PX * 1.05
        local hx, hy = 10.0, 8.0
        local hw = rm.hud_measure(hf, "调整模式：单指拖动位置 · 双指捏合缩放 · 松手自动保存") or 420.0
        rm.hud_rect(hx - 6, hy - 4, hx + hw + 6, hy + hf * 2 + 14, HINT_BG, 4)
        local txt = string.format("调整模式：单指拖动 · 双指捏合缩放 · 松手保存   x=%.0f y=%.0f 字号=%.0f%%",
            cfg.x, cfg.y, cfg.scale)
        rm.hud_text(hx, hy, hf, HINT_COLOR, txt)
        rm.hud_text(hx, hy + hf * 1.25, hf * 0.85, 0x969BA0D2,
            "调完回 F1 → 模组 → 发动技能显示，把“调整模式”切回“关”，位置立即固定")
    end

    if not hud_draw_confirmed then
        hud_draw_confirmed = true
        rm.log("info", string.format(
            "发动技能显示 RM v2.3.0: HUD drawn at %.0fx%.0f rows=%d pos=%.0f,%.0f scale=%.0f%% adj=%s",
            w, h, #rows, cfg.x, cfg.y, cfg.scale, tostring(adj)))
    end
end

local ok, err = rm.register_controller_v1(update, draw_hud, nil)
if not ok then
    rm.log("error", "发动技能显示 RM: register_controller_v1 failed: " .. tostring(err))
    error("register_controller_v1 failed: " .. tostring(err))
end
rm.log("info", "发动技能显示 RM v2.3.0: read-only controller HUD, adjust-mode switch + touch move/pinch (no Forge / old SDK)")
