# Daozaa 的 Relink 模块 / Relink modules

GU 1.4.0。以下五个 RM API 项目均已有正式登记。已核对发行清单、公开源码入口和构建说明。各 `source.json` 固定到对应的公开提交。五个 ID 均无同名开发预留或 Monster-Ports 归属。

| 模块与外部入口 / Module and source pointer | 发布版本 / Release | 登记依据与限制 / Scope |
| --- | --- | --- |
| [anime-toon](../sources/anime-toon/source.json) | [10.1.2](https://github.com/Daozaa/MHGU-Anime-Toon/releases/tag/v10.1.2) | entry.inc 的材质加载后置 Hook +0xb4570c 和 21 个固定 NVN 函数指针，按 4 字节独占写入登记。另一个 CommandBufferSetTexturePool 在 +0x191f700 至 +0x191ff00 之间动态定位，不将整段误报为独占。 |
| [better-camera](../sources/better-camera/source.json) | [2.0.0-preview.2](https://github.com/Daozaa/MHGU-Better-Camera/releases/tag/v2.0.0-preview.2) | Windows 预览版。better_camera.c 两处镜头入口负责转发，接触回调 +0x1720d4 需通过指令匹配。 |
| [hunter-wardrobe](../sources/hunter-wardrobe/source.json) | [3.3.2](https://github.com/Daozaa/MHGU-Hunter-Wardrobe/releases/tag/v3.3.2) | bridge.inc 的直接 HLE 链按 around 表示。菜单、语音、房间、换装路径共 25 个不同函数地址，含条件分支。标题与菜单更新共用 +0x3da8fc，只计一次。stream.inc 另有 5 个文件服务指针写入。未包含用户外观包。 |
| [diffuse-gi](../sources/diffuse-gi/source.json) | [0.9.2](https://github.com/Daozaa/MHGU-Light-Reconstruction/releases/tag/v0.9.2) | Windows x64，Lua 与 GLSL 使用宿主场景滤镜。无固定 GU Hook、ROMFS 覆盖或新增内容 ID。需要 Vulkan、关闭 MSAA。完整空气透视需 Scene FX 11。源码入口为 `runtime_mods/diffuse-gi/main.lua`，构建说明在 `README.md`。 |
| [yukumo-hall](../sources/yukumo-hall/source.json) | [0.9.7](https://github.com/Daozaa/MHGU-Yukumo-Hall/releases/tag/v0.9.7) | Windows x64 和 Android ARM64，最低 Native ABI 17。沿用已复核的 14 条 Hook。按 `stream.h` 登记 16 条资源路径。作者按发布包差异统计了 151 个成员；兼容检查按各 ARC 内的成员路径去重，[登记表](../mods/yukumo-hall/mod.json)中 10 个 ARC 共列出 143 条成员路径。源码入口为 `YukumoHall/hall.c`，构建说明在 `YukumoHall/BUILD.md`。 |

## 同址复核 / Shared sites

- 镜头与浴场共享 +0x1c33c、+0x1c358。核对浴场出入时的视角、视场角和还原。
- 衣橱与浴场共享 +0x152960、+0x27b34c、+0x288d10、+0x3da8fc。带外观包测试换装、场景切换及菜单关闭，检查两种加载顺序下的转发。
- 衣橱与浴场还共用四个文件服务指针槽 +0x1838258、+0x183825c、+0x1838268、+0x1838280。两侧处理器均保存前任、转发各自范围以外的请求，并仅在自己仍位于链首时还原。登记表的 patch 行表示独占写入，这四处共享由此处记载，需复核外观和浴场资源的实际转发。
- 衣橱还与 free-transmog 共用 +0x2861f0，与 guild-medal 共用 +0x539da4，并与 frontier-five 共享入口。复核外观刷新和部件可见性。浴场还与 frontier-five、qtan 共享入口。第三方组合仍待实测。
- Anime Toon 与光线重构同时调整画面。固定地址检查不覆盖动态 NVN 槽位或滤镜合成效果。应核对场景滤镜日志、角色材质、明暗和退出恢复。

## 隔离实测 / Isolated runtime checks

Windows x64，Relink 1.1-preview.scene-fx.11，GU 1.4.0，Vulkan，关闭 MSAA。顺序 A 为 `yukumo-hall → anime-toon → better-camera → hunter-wardrobe → diffuse-gi`，顺序 B 完全反转。

- 古代林第 2 区两次都加载五个发行版本、渲染场景滤镜和延后的空气透视、导出 F1 报告并正常退出。F1 v2 报告取 v1 工具可读的共同字段进行比较，采样未见注册或事件差异。Anime Toon 的固定 NVN 指针和衣橱的直接 HLE、文件服务指针需结合源码和实际行为复核。
- 结云村两次均加载并显示衣橱外观。脚本走到浴场外台阶。浴场内部、浴衣切换、镜头恢复、衣橱菜单换装、Android、联机及第三方组合仍待验证。

The five source pointers identify the versions reviewed. Diffuse GI 0.9.2 uses the host scene filter, and Yukumo Hall 0.9.7 declares its verified runtime paths and changed archive members. The author reports 151 archive members; the registry lists 143 distinct (archive, member path) pairs in 10 archives. The camera and hall share two entry points, and the wardrobe and hall share four file-service slots documented above. These cases still require scoped gameplay checks.
