# 发动技能显示 · RM v2.3.0 修改说明（供原作者“东”合并参考）

署名：东，二次修改 艾欧迪奥。

基线：原作者 v2.0.0（`main.lua` 10228 B）
产物：`main.lua`（19454 B，含文件头注释）、`mod.ini`（version 2.3.0）
改动范围：**仅 HUD 布局与调节方式**。技能表读取（`lib/skills.lua`）、`guest_read_*` 取数、
`build_rows()` 判定、`register_controller_v1(update, draw_hud)` 注册方式全部保持原样，一行未动。

补丁：原始提交包附带的 unified diff（+220 / −16 行）未纳入源码目录；本目录保留
完整运行时源码与改动说明。

---

## 一、为什么要改

原版把三件事写死成常量，在手机上体验受限：

| 常量 | 值 | 问题 |
|---|---|---|
| `BASE_X` | 16 | HUD 只能贴左边，挡小地图/血条区无法挪开 |
| `BASE_Y` | 316 | 纵向固定 |
| `FONT_PX` | 15 | 2400×1080 的机器上字偏小，且不能放大 |

另外 `draw_hud` 里 `menu_open` 就直接 `return`，菜单一开 HUD 不画，用户在 F1 里调滑条时看不到效果，
只能“盲调——退出菜单——发现不合适——再进菜单”。

## 二、四项改动

### 1) 位置滑条（1440×766 参考画布）

```lua
rm.setting_float { id = "pos_x", page = "mods", key = "pos_x",
    label = "HUD 左边距", min = 0, max = 1440, step = 4, default = 16, help = "..." }
rm.setting_float { id = "pos_y", page = "mods", key = "pos_y",
    label = "HUD 上边距", min = 0, max = 766, step = 2, default = 316, help = "..." }
```

沿用原版已有的 `w / BASE_W`、`h / BASE_H` 缩放体系，滑条值直接乘 `sx/sy`，逻辑坐标不变。
新增越界贴边：`x0 + block_w > w` 时回拉，保证整块面板留在屏内。

### 2) 字号缩放（60~300%）

```lua
local font = FONT_PX * (cfg.scale / 100.0)
local line_h = font * 1.36                 -- 行高随字号
local pad    = 6.0 * sx * k                -- 底框留白随字号
local shadow = 1.2 * k                     -- 阴影随字号
```

`rm.hud_measure(font, text)` 用缩放后的字号测量，因此底框宽度自动跟随，不会出现“字大了框没大”。

### 3) 调整模式开关（**本次关键修复**）

```lua
rm.setting_bool { id = "adjust_mode", page = "mods", key = "adjust_mode",
    label = "调整模式：开=可拖动/缩放，关=固定位置", default = false }

-- 每帧从宿主配置读取，切换即时生效
local adj = rm.config_get_bool(ADJ_KEY); if adj == nil then adj = false end
if edit.on ~= adj then
    edit.on = adj
    edit.mode = nil
    if not adj then persist() end     -- 关闭瞬间补存一次最终值
end
```

这里刻意**不用 `rm.setting_action`**：action 是“点一次执行一次”的一次性回调，只改 Lua 内部布尔，
外部看不到状态，一旦回调没触发或状态漂移，就只能靠重载模组退出调整模式（v2.2.0 的实测问题）。
改成 `setting_bool` 后，状态由宿主保存、每帧读取，F1 里直接显示开/关，切完立刻生效。

触摸处理：`rm.touch_points()`（0.29.0+ 原始指针流，≤10 指）

- 单指：记录按下时的 `cfg.x/cfg.y` 与基准 `dx/dy`，逐帧按增量移动；
- 双指：以第一帧两指间距为基准，`scale = s0 * d / d0`（60~300 夹取）；
- 松手：`persist()` 写 `data/hud_pos.bin`。

坐标换算（`dx/dy` 是“窗口高度单位”，`aspect = w/h`）：

```
ΔBASE_x = Δdx * 1440 / aspect
ΔBASE_y = Δdy * 766
```

### 4) 非任务场景可预览

```lua
local PLACEHOLDER = {
    { text = "发动技能",          color = TITLE_COLOR },
    { text = "● 攻击力UP【小】",   color = ON_COLOR },
    { text = "○ 弱点特效 未发动",  color = OFF_COLOR },
    { text = "● 挑战者+2",        color = ON_COLOR },
}
if adj and (not rows or #rows <= 1) then rows = PLACEHOLDER end
```

调整模式下即使不在任务里（`cached_rows == nil`）也画这 4 行示例，城镇里就能把位置摆好。

## 三、持久化与优先级

`data/hud_pos.bin`：`string.pack("<ffffff", x, y, scale, slider_x, slider_y, slider_scale)`，
后三个是保存当时的滑条值，用于启动时判断“滑条是否被改过”：

- 滑条与快照一致 → 采用触摸存下的 x/y/scale；
- 滑条被改过 → 采用滑条值（避免“滑条改了没反应”）；
- 文件不存在/损坏 → 用滑条值。

只读 12 字节旧格式（`<fff`）也兼容。

## 四、兼容性与边界

- 依赖 `rm.register_controller_v1`（PR #61）、`rm.touch_points`（0.29.0+）、
  `setting_bool/setting_float/config_get_bool/config_get_float`、`data_read/data_write`、
  `hud_rect/hud_text/hud_measure`，均为公开 API；**无 hook、无 guest 写、无 Forge 依赖**。
- 老宿主（无 `touch_points`）自动退化为“只有滑条可调”，其余功能不受影响。
- 已知限制：调整模式开启期间，游戏内任意触摸都会搬动 HUD（本地无第二套输入通道可区分），
  所以提示条明确写了“调完请切回关”。

## 五、实测记录（Android 真机）

- 设备：荣耀 X10（aarch64），2400×1080，内容区 1900×854（aspect 2.22）
- 宿主：MHGUXX-Relink 1.0-preview（versionCode 1500）
- 结果：单指拖动跟手 1:1；双指缩放连续无跳变；松手写盘；重进游戏位置保持；
  开关切回“关”后触摸不再搬动（v2.3.0 修复点）；三处滑条与触摸并存无冲突。

日志样例：

```
[rm:fadongjineng-rm] 发动技能显示 RM v2.3.0: 读取已存位置 x=736 y=98 字号=130%
[rm:fadongjineng-rm] 发动技能显示 RM v2.3.0: 调整模式 开（可拖动/缩放）
[rm:fadongjineng-rm] 发动技能显示 RM v2.3.0: 保存位置 x=744 y=102 字号=135%
[rm:fadongjineng-rm] 发动技能显示 RM v2.3.0: 调整模式 关（位置固定）
[rm:fadongjineng-rm] 发动技能显示 RM v2.3.0: HUD drawn at 1900x854 rows=9 pos=744,102 scale=135% adj=false
```

## 六、建议的回归点

1. 仅装 v2.3.0、不动任何设置 → HUD 应在左上角 (16,316)、字号 100%，与原版一致；
2. 只动滑条 → 即时生效，重启保持；
3. 调整模式开 → 拖动/缩放/松手存盘 → 切关 → 触摸不再生效；
4. 城镇（无任务）→ 调整模式开 → 应看到 4 行示例；
5. 极端值：pos_x=1440、字号 300% → 面板贴右边且不越界。

若上游只想收“位置+字号滑条”而不要触摸，可只取补丁中 `sync_from_sliders` / `draw_hud` 两段，
把 `handle_touch` 与 `adjust_mode` 相关代码删掉即可，其余不互相依赖。
