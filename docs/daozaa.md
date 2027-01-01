# Daozaa 的 Relink 模块 / Relink modules

GU 1.4.0。下表链接指向公开源码，团队库只保存外部入口和兼容元数据。各 source.json 固定到核对过的提交。前四项已比对发布 ZIP 与对应源码的 mod.ini，包内没有 romfs 叠加目录。未发现新增全局内容编号。未安装宿主升级包，未执行外部代码或重新进行游戏混装测试。

| 模块与外部入口 / Module and source pointer | 发布版本 / Release | 登记依据与限制 / Scope |
| --- | --- | --- |
| [anime-toon](../sources/anime-toon/source.json) | [10.1.2](https://github.com/Daozaa/MHGU-Anime-Toon/releases/tag/v10.1.2) | entry.inc 的材质加载后置 Hook +0xb4570c 和 21 个固定 NVN 函数指针，按 4 字节独占写入登记。另一个 CommandBufferSetTexturePool 在 +0x191f700 至 +0x191ff00 之间动态定位，不将整段误报为独占。 |
| [better-camera](../sources/better-camera/source.json) | [2.0.0-preview.2](https://github.com/Daozaa/MHGU-Better-Camera/releases/tag/v2.0.0-preview.2) | Windows 预览版。better_camera.c 两处镜头入口负责转发，接触回调 +0x1720d4 需通过指令匹配。 |
| [hunter-wardrobe](../sources/hunter-wardrobe/source.json) | [3.3.2](https://github.com/Daozaa/MHGU-Hunter-Wardrobe/releases/tag/v3.3.2) | bridge.inc 的直接 HLE 链按 around 表示。菜单、语音、房间、换装路径共 25 个不同函数地址，含条件分支。标题与菜单更新共用 +0x3da8fc，只计一次。stream.inc 另有 5 个文件服务指针写入。未包含用户外观包。 |
| [diffuse-gi](../sources/diffuse-gi/source.json) | [0.6.1](https://github.com/Daozaa/MHGU-Light-Reconstruction/releases/tag/v0.6.1) | Windows 预览版，Lua 与四份 GLSL 使用宿主场景滤镜，无固定 GU Hook。需要 Vulkan、关闭 MSAA。缺少 rm.reset_settings 时提前返回。 |
| [yukumo-hall](../sources/yukumo-hall/source.json) | [公开源码 0.9.1](https://github.com/Daozaa/MHGU-Yukumo-Hall/releases/tag/v0.9.1) | 仍按团队 RM-API-20261229 记录保留 0.9.6 和 14 条入口。未找到对应的公开 0.9.6，不能用 0.9.1 重建或验证这份登记。 |

## 同址复核 / Shared sites

- 镜头与浴场共享 +0x1c33c、+0x1c358。核对浴场出入时的视角、视场角和还原。
- 衣橱与浴场共享 +0x152960、+0x27b34c、+0x288d10、+0x3da8fc。带外观包测试换装、场景切换及菜单关闭，检查两种加载顺序下的转发。
- 衣橱还与 free-transmog 共用 +0x2861f0，与 guild-medal 共用 +0x539da4。复核外观刷新和部件可见性。先前空外观目录的采样不能覆盖这些条件分支。
- Anime Toon 与光线重构同时调整画面。固定地址检查不覆盖动态 NVN 槽位或滤镜合成效果。应核对场景滤镜日志、角色材质、明暗和退出恢复。

The first four release manifests match their pinned sources. Yukumo Hall retains the team's 0.9.6 evidence while only 0.9.1 is publicly linked. Hook entries include conditional HLE dispatch and fixed pointer writes. Static checks do not verify chaining, dynamic slots, visual composition or gameplay.
