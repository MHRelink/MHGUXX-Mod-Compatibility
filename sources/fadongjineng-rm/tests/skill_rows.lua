-- Run from sources/fadongjineng-rm/ with Lua 5.4. Synthetic quest and HUD only.
local function read(path)
    local f = assert(io.open(path, "rb"))
    local data = f:read("a")
    f:close()
    return data
end
local labels = dofile("lib/skills.lua")
local base, quest, gc, sp = 0x10000000, 0x11000000, 0x12000000, 0x13000000
local pl, vt, lw, st = 0x14000000, 0x01200000, 0x15000000, 0x16000000
local words = {
    [base + 0x188AD90] = quest, [quest + 0x1C] = 1,
    [base + 0x188CA48] = gc, [gc + 0x30] = 0,
    [base + 0x1885B58] = sp, [sp + 0x1C] = pl,
    [pl] = vt, [vt + 94 * 4] = 0x004A2444,
    [pl + 0x13C4] = lw, [lw + 396] = st,
}
local function noop() end
local id, update, draw, row, color
rm = {
    asset_read = read, log = noop, setting_bool = noop, setting_float = noop,
    config_get_bool = function(key) return key == "show_hud" end,
    config_get_float = noop, game_base = function() return base end,
    guest_read_u32 = function(addr) return words[addr] end,
    guest_read_bytes = function(addr, n)
        if addr == st + 4 then return string.pack("<I2", id) .. string.rep("\0", n - 2) end
    end,
    hud_rect = noop, hud_measure = function() return 100 end,
    hud_text = function(_, _, _, c, text) row, color = text, c end,
    register_controller_v1 = function(u, d) update, draw = u, d; return true end,
}
dofile("main.lua")
local function check(n, expected, tint)
    id, row, color = n, nil, nil
    update(1 / 60)
    draw(1440, 766, false)
    assert(row == expected and color == tint, n .. ": " .. tostring(row))
end
-- Active list presence suffices only for the secret-bead range (registry #2).
for n = 593, 643 do check(n, "● " .. labels[n], 0x78EBAAFF) end
for _, n in ipairs({352, 592}) do check(n, "◇ " .. labels[n] .. " 装备中", 0xAAC8FFF0) end
check(644, "◇ 技能644 装备中", 0xAAC8FFF0)
check(1, "○ " .. labels[1] .. " 未发动", 0x969BA0D2)
words[st + 0x3DC] = 2
check(1, "● " .. labels[1], 0x78EBAAFF)
print("OK: 51 secret-bead effects and 5 control cases")
