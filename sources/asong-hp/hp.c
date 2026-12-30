// Based on Asongguo/mhgu-hp-overlay, see LICENSE.
#include "mod_native.h"
#include "mod_native_lookup.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#define symbol(n) rm_native_lookup(a, n)
typedef uint32_t U;
static const struct {
    U id;
    const char *cn, *en;
} names[] = {
#include "names.inc"
};
typedef struct {
    uint8_t stagger, broken;
    uint16_t hp;
    int16_t durability;
} Part;
typedef struct {
    U id, hp, max;
    int near_area;
    Part parts[8];
} Monster;
static int custom_font;
static int enabled, native_style, mirror, reverse_drain, use_english, current_map_only, show_debug,
    show_parts, font_outline, percent;
static float pos_x, pos_y, bar_width, bar_height, row_spacing, font_size, text_offset_y;
static U colors[7];
enum { TEXT, OUTLINE, GREEN, RED, BG, BORDER, TOTEM };
static int settings(const RmHostApi *a, int init) {
#define B(k, l, d)                                                                                           \
    if (init) {                                                                                              \
        if (a->setting_bool(a, #k, "mods", #k, l, "", d) < 0)                                                \
            return -1;                                                                                       \
    } else                                                                                                   \
        a->config_get_bool(a, #k, &k)
#define F(k, l, d, m, n)                                                                                     \
    if (init) {                                                                                              \
        if (a->setting_float(a, #k, "mods", #k, l, "", d, m, n, 1) < 0)                                      \
            return -1;                                                                                       \
    } else {                                                                                                 \
        double v = d;                                                                                        \
        a->config_get_float(a, #k, &v);                                                                      \
        k = fmin(n, fmax(m, v));                                                                             \
    }
    B(enabled, "显示血条 / Show HP", 1);
    B(native_style, "图腾风格 / Totem", 1);
    B(mirror, "左右镜像 / Mirror", 1);
    B(reverse_drain, "反向扣血 / Reverse drain", 0);
    B(use_english, "英文名称 / English names", 0);
    B(current_map_only, "仅同区 / Same area only", 0);
    B(show_parts, "部位耐久 / Parts", 0);
    B(percent, "百分比 / Percentage", 0);
    B(font_outline, "文字描边 / Outline", 1);
    B(custom_font, "外置字体 / Custom font (restart)", 0);
    B(show_debug, "诊断和空场预览 / Debug & preview", 0);
    F(pos_x, "水平位置 / X", 0, 0, 1920);
    F(pos_y, "垂直位置 / Y", 736, 0, 1080);
    F(bar_width, "宽度 / Width", 320, 120, 1400);
    F(bar_height, "高度 / Height", 45, 16, 100);
    F(row_spacing, "行距 / Row spacing", 52, 16, 240);
    F(font_size, "字号 / Font size", 24, 10, 72);
    F(text_offset_y, "文字偏移 / Text Y", 0, -60, 60);
    static const char *keys[] = {"font_color", "outline_color", "green", "red", "bg", "border", "totem"};
    static const char *labels[] = {"文字 Text",       "描边 Outline", "剩余 HP",   "损失 Lost",
                                   "背景 Background", "边框 Border",  "图腾 Totem"};
    static const unsigned char defaults[][4] = {{255, 255, 255, 255}, {0, 0, 0, 220},  {45, 205, 75, 120},
                                                {210, 45, 45, 120},   {20, 20, 20, 0}, {230, 230, 230, 0},
                                                {70, 130, 230, 200}};
    for (int i = 0; i < 7; i++) {
        U rgba = 0;
        for (int j = 0; j < 4; j++) {
            char key[32], label[64];
            snprintf(key, sizeof key, "%s_%c", keys[i], "rgba"[j]);
            snprintf(label, sizeof label, "%s %c", labels[i], "RGBA"[j]);
            double v = defaults[i][j];
            if (init) {
                if (a->setting_float(a, key, "mods", key, label, "", v, 0, 255, 1) < 0)
                    return -1;
            } else {
                a->config_get_float(a, key, &v);
                rgba = rgba << 8 | (U)fmin(255, fmax(0, v));
            }
        }
        if (!init)
            colors[i] = rgba;
    }
    return 0;
}
static int collect(const RmHostApi *a, Monster *list) {
    U mgr = 0, slots[10], base = a->game_base(a);
    if (!base || a->guest_read_u32(a, base + 0x1851fe0, &mgr) || mgr < 65536 || mgr > 0xffffff00 ||
        a->guest_read_bytes(a, mgr + 28, slots, sizeof slots))
        return 0;
    int n = 0;
    for (int i = 0; i < 10; i++) {
        U p = slots[i];
        if (p < 65536 || p > 0xffff0000)
            continue;
        uint8_t zone, type;
        U kind;
        U hp[2];
        if (a->guest_read_bytes(a, p + 13, &zone, 1) || (zone != 0x4c && (zone != 0x44 || current_map_only)))
            continue;
        if (a->guest_read_bytes(a, p + 0x17b0, hp, 8) || hp[1] <= 500 || hp[1] > 999999 || hp[0] > hp[1])
            continue;
        if (a->guest_read_bytes(a, p + 0x15ea, &type, 1) || !type ||
            a->guest_read_bytes(a, p + 0xb5f0, &kind, 4) || !kind || kind > 0xffff)
            continue;
        Monster m = {kind * 256u + type, hp[0], hp[1], zone == 0x4c, {{0}}};
        uint8_t parts[96];
        if (show_parts && !a->guest_read_bytes(a, p + 0x17f6, parts, 96))
            for (int j = 0; j < 8; j++)
                memcpy(m.parts + j, parts + j * 12 + 6, 6);
        int k = n++;
        while (k && list[k - 1].max < m.max) {
            list[k] = list[k - 1];
            k--;
        }
        list[k] = m;
    }
    return n;
}
static void label(const RmHudFrame *f, float x, float y, float size, float width, U col, const char *str) {
    float w = 0, h = 0;
    f->measure(size, str, &w, &h);
    if (w > width)
        size *= width / w;
    if (font_outline) {
        float d = fmaxf(1, size / 20);
        for (int i = -1; i <= 1; i++)
            for (int j = -1; j <= 1; j++)
                if ((i || j) && (size >= 16 || !i || !j))
                    f->text(x + d * i, y + d * j, size, colors[OUTLINE], str);
    }
    f->text(x, y, size, col, str);
}
static void draw(const RmHostApi *a, void *user, const RmHudFrame *f) {
    static int refresh = 0, logged = 0;
    if (!f || f->version != 1 || f->size < sizeof *f || f->width < 1 || f->height < 1)
        return;
    if (!refresh || f->menu_open)
        settings(a, 0);
    refresh = (refresh + 1) % 30;
    if (!enabled)
        return;
    Monster list[10];
    int n = collect(a, list);
    float s = fminf(f->width / 1920, f->height / 1080);
    char buf[192];
    if (show_debug) {
        snprintf(buf, sizeof buf, "HP Overlay | %.0fx%.0f | %d | X %.0f Y %.0f | %.0fx%.0f", f->width,
                 f->height, n, pos_x, pos_y, bar_width, bar_height);
        f->text(10, 90 * s, 24 * s, 0xffdf60ff, buf);
        if (!n)
            list[n++] = (Monster){0, 500, 1000, 1, {{0, 0, 200, 350}, {1, 1, 120, 0}}};
    }
    if (!n)
        return;
    float w = bar_width * s, h = bar_height * s, cell = h / 16, t = native_style ? 8 * cell : 0;
    float fs = fminf(font_size * s, h * .88f), ps = fmaxf(fs * .72f, 12);
    float x = fminf(pos_x * s, f->width - w), gap = fmaxf(h, row_spacing * s);
    float total = n * gap;
    if (show_parts)
        for (int k = 0; k < n; k++)
            for (int j = 0; j < 8; j++) {
                Part p = list[k].parts[j];
                if (p.hp || p.durability > 0 || p.stagger || p.broken)
                    total += ps + 2 * s;
            }
    float y = fmaxf(0, fminf(pos_y * s, f->height - total));
    static const unsigned pattern[] = {0xff6, 0xff0, 0xc30, 0xdb6, 0xcb6, 0xfb0, 0x030, 0x1b6,
                                       0x1b6, 0x030, 0xfb0, 0xcb6, 0xdb6, 0xc30, 0xff0, 0xff6};
    for (int k = 0; k < n; k++) {
        Monster m = list[k];
        float l = x + (mirror ? 0 : t), r = x + w - (mirror ? t : 0), round = native_style ? 0 : 3 * s;
        float hpw = (r - l) * m.hp / m.max;
        f->rect(x, y, x + w, y + h, colors[BG], round);
        f->rect(l, y, r, y + h, colors[RED], round);
        if (hpw > 0) {
            float left = mirror != reverse_drain ? r - hpw : l;
            f->rect(left, y, left + hpw, y + h, colors[GREEN], round);
        }
        if (native_style) {
            for (int i = 0; i < 16; i++) {
                float top = y + i * cell;
                if (!i || i == 15)
                    f->rect(l, top, r, top + cell, colors[TOTEM], 0);
                for (int j = 0; j < 12; j++)
                    if (pattern[i] & (2048 >> j)) {
                        float px = mirror ? x + w - (j + 1) * cell : x + j * cell;
                        f->rect(px, top, px + cell, top + cell, colors[TOTEM], 0);
                    }
            }
        } else {
            U b = colors[BORDER];
            f->rect(l, y, r, y + s, b, 0);
            f->rect(l, y + h - s, r, y + h, b, 0);
            f->rect(l, y, l + s, y + h, b, 0);
            f->rect(r - s, y, r, y + h, b, 0);
        }
        const char *name = use_english ? "Unknown" : "未知怪物";
        if (!m.id)
            name = use_english ? "Preview" : "预览";
        for (int i = 0; i < sizeof names / sizeof *names; i++)
            if (names[i].id == m.id || names[i].id == (m.id & ~255u)) {
                name = use_english ? names[i].en : names[i].cn;
                if (names[i].id == m.id)
                    break;
            }
        snprintf(buf, sizeof buf, "%s: %u/%u", name, m.hp, m.max);
        if (percent)
            snprintf(buf + strlen(buf), sizeof buf - strlen(buf), " (%.1f%%)", 100.0 * m.hp / m.max);
        U col = colors[TEXT];
        if (!m.near_area) {
            U dim = 0;
            for (int j = 0; j < 4; j++) {
                int c = (col >> (8 * j)) & 255;
                int d = j ? 60 : 50;
                dim |= (U)(c > d ? c - d : 0) << (8 * j);
            }
            col = dim;
        }
        float inset = native_style ? 5 * cell : 6 * s;
        label(f, l + (!mirror ? inset : 6 * s), y + (h - fs) * .5f + text_offset_y * s, fs,
              r - l - inset - 6 * s, col, buf);
        if (!logged && m.id) {
            char msg[256];
            snprintf(msg, sizeof msg, "HUD %06x area=%d %s parts=%d", m.id, m.near_area, buf, show_parts);
            a->log(a, 1, msg);
            logged = 1;
        }
        y += h;
        if (show_parts)
            for (int j = 0; j < 8; j++) {
                Part p = m.parts[j];
                if (!p.hp && p.durability <= 0 && !p.stagger && !p.broken)
                    continue;
                snprintf(buf, sizeof buf, use_english ? "P%d: Stagger %u" : "P%d: 怯%u", j + 1, p.hp);
                if (p.durability > 0 || p.broken)
                    snprintf(buf + strlen(buf), sizeof buf - strlen(buf),
                             use_english ? " / Break %d" : " / 破%d", p.durability);
                if (p.broken)
                    snprintf(buf + strlen(buf), sizeof buf - strlen(buf), " [%u]", p.broken);
                y += 2 * s;
                label(f, x + 8 * s, y, ps, w - 12 * s, col, buf);
                y += ps;
            }
        y += gap - h;
    }
}
RM_NATIVE_EXPORT int rmod_init(const RmHostApi *a) {
    if (!a || a->version != 17 || a->size < sizeof *a)
        return -1;
    RmHudAddFn add = (RmHudAddFn)symbol("rm_native_hud_add");
    if (!add || settings(a, 1)) {
        a->log(a, 3, add ? a->last_error(a) : "Missing rm_native_hud_add");
        return -1;
    }
    RmNativeUiFontV1Fn fonts = (RmNativeUiFontV1Fn)symbol("rm_native_ui_font_v1");
    a->config_get_bool(a, "custom_font", &custom_font);
    if (fonts && custom_font) {
        const RmNativeUiFontV1 *api = fonts();
        int handle = 0;
        if (api && api->size >= sizeof *api && !api->load_asset(a, "font.ttf", 24, &handle))
            api->use(a, handle);
    }
    RmHudSpec spec = {sizeof spec, 1, draw, NULL};
    int id;
    return add(a, &spec, &id);
}
