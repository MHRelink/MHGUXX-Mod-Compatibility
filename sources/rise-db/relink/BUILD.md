# 曙光双刀 / Sunbreak Dual Blades · v3.7-Relink

`rise-db` · MHGU 1.4.0 · Relink Native ABI 17 · Windows x64 / Android ARM64

v3.7-Relink 使用 [Relink e1fd3f61](https://github.com/MHRelink/MHGUXX-Relink/tree/e1fd3f617afe0b21fa5bc4806cfa9f98b0e6d743/runtime) 的 RM 头文件。Windows x64 在 Linux Wine 下离线实测，Android ARM64 只验证构建。双刀与配装使用同一份 `sunbreak_api.h`。启用冰狼龙劫血挑战需要配装 v2.9-Relink、双刀 v3.7-Relink 和团队冰狼龙任务。普通 GU 任务无需安装冰狼龙。

v3.7-Relink was built with the RM headers at Relink e1fd3f61. Windows x64 was tested offline under Wine on Linux. Android ARM64 is build-checked only. The weapon and planner share `sunbreak_api.h`. The optional Bloodblight challenge requires Loadouts v2.9-Relink, Dual Blades v3.7-Relink and the team’s Lunagaron quest. Normal GU quests do not require Lunagaron.

[构建步骤 / Build instructions](01_plugins/rise_dual_blades/BUILD-LINUX.md) · [清单 / Manifest](01_plugins/rise_dual_blades/mod.ini) · [双刀说明 / Player guide](01_plugins/rise_dual_blades/曙光双刀-使用说明.txt) · [接入验证 / Integration tests](PILOT.md)

## 开发版本

候选清单 3.7.0。正式版登记暂留 2.2.0。使用同一个通用包单装或连接 [Sunbreak Core v2.9](https://github.com/MHRelink/MHGUXX-Sunbreak/pull/15)。核心提供村内菜单、装备数值、技能等级和本次双书选择。武器保留自己的配置、书页、命中和效果实现。只有有效配装提供新的生存快照时，双刀才接管裂伤并读取毅力等级；旧核心或单装仍按 GU 处理裂伤。

本目录已固定菜单、HUD、共用翔虫和原生桥接所需的模板。用本目录作为源码根，按上方 Linux 指南提供自己生成的私有输入和匹配的四个资源文件。不要复制其他武器工作树中更新的桥接实现。脚本会转换旧模板里的内部回调名，ARM 模块只与本地 RM 服务表通信。无需 Forge 头文件、插件或运行库。

此前的 2.8 版本以 [Relink bf1f8052](https://github.com/MHRelink/MHGUXX-Relink/commit/bf1f80525c03f57b61a8a16b7d9fb9d4656a9d4a) 头文件构建，使用 ABI 17 视图。未改变 2.2 的四个资源文件。若需改动素材或运行旧版 Windows 资源工具，请先查看 [2.2 构建记录](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/blob/c525b2247aa65eec9222ca6a0be5d5100bc59f97/sources/rise-db/relink/BUILD.md)。旧打包名称仅用于追溯。

## Development candidate

The candidate manifest is 3.7.0. The release catalog still describes 2.2.0. One universal package works standalone or with [Sunbreak Core v2.9](https://github.com/MHRelink/MHGUXX-Sunbreak/pull/15). The core provides village menus, gear stats, skill levels and quest scroll choices. The weapon retains its settings, scrolls, hits and effect implementations. Only a valid planner survival snapshot enables deferred bleeding and supplies the Guts rank. Older cores and standalone play retain GU bleeding.

Use this directory as the source root. Follow the Linux guide above and supply the private generated inputs and the four matching resources. This snapshot pins the menu, HUD, shared Wirebug code and bridge templates. Keep them together. The builder translates historical callback names in the templates. ARM calls bind to local RM services. No Forge headers, plugin or runtime are required.

The 2.8 build used Relink bf1f8052 with the ABI 17 view. The four resources are unchanged from 2.2. Refer to the [earlier build notes](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/blob/c525b2247aa65eec9222ca6a0be5d5100bc59f97/sources/rise-db/relink/BUILD.md) for the full asset pipeline and Windows tools. Earlier package names describe historical builds.

客户端兼容测试 / Client fallback and optional tail tests

```bash
gcc -std=c11 -Wall -Werror -I "$db" -I "$sdk/runtime" "$db/验证/v2.8-Relink/client_test.c" -o "$run/client" && "$run/client"
```

```bash
gcc -std=c11 -Wall -Werror "$db/验证/v2.6-Relink/scroll_test.c" -o "$run/scroll" && "$run/scroll"
```

```bash
gcc -std=c11 -Wall -Werror "$db/验证/v2.7-Relink/vital_test.c" -o "$run/vital" && "$run/vital"
```

```bash
gcc -std=c11 -Wall -Werror "$db/验证/v2.8-Relink/mantle_test.c" -o "$run/mantle" && "$run/mantle"
```

毅力、狂化和裂伤 / Guts, Berserk and bleeding (v3.4)

```bash
gcc -std=c11 -Wall -Wextra -Werror "$db/验证/v3.3-Relink/berserk_test.c" -lm -o "$run/berserk" && "$run/berserk"
```
