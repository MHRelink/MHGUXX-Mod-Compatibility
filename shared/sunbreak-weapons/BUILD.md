# 曙光三武器源码准备 / Sunbreak weapon source setup

[冲突与预留 / Ownership and blockers](REVIEW.md) · [操虫棍 / Insect Glaive](../../sources/rise-ig/relink/BUILD.md) · [狩猎笛 / Hunting Horn](../../sources/rise-hh/relink/BUILD.md) · [大锤 / Hammer](../../sources/rise-hammer/relink/BUILD.md)

## 构建准备

2027-01-02 开发快照，目标为 MHGU 1.4.0、Relink API 1、Native ABI 17。Akumi-xu 授权公开源代码并由 MHRelink 团队共同修改。保留各文件原有署名与第三方许可。各模块独立加载。

在仓库根目录运行以下命令。选用已有父目录下尚不存在的目标。脚本只准备源码，可直接在仓库内阅读和检查登记。

```powershell
python -B shared/sunbreak-weapons/assemble.py ../sunbreak-review
```

脚本在同一目录下还原三个项目的相对路径。它按 [inputs.json](inputs.json) 复用库内已有的头文件、模板及直接构建输入。修改这些文件时要检查三项使用者，`team.py` 只自动追踪显式的 `uses`。W13 使用笛的步态规则、锤的视角和菜单适配、双刀的受击时间辅助。W12 也复用锤的菜单和翔虫生成器。公共道具箱布局由 `rise_charge_blade/build_book_menu.py` 生成。`forge.h` 是内部客体接口，三个宿主在 Relink 中处理请求。

构建请在独立的完整工程副本中按各模块的说明操作。准备目录仅用于源码审阅，仍需下列本地输入和上游工具的间接依赖。不要覆盖工作中的修改，也不要提交本地生成物。

- Windows x64，Python 3.13，NumPy、SciPy、Pillow、pyelftools、lz4、zstandard、Capstone。将 UCRT64 Clang 和 `arm-none-eabi-gcc` 15.2.1 加入 PATH。
- `.tools/relink-runtime-sdk/1.0-preview-abi17-992/runtime` 提供 Relink 头文件。`.tools/android-ndk-r27c` 用于 Android ARM64，API 29。
- 自备 GU 1.4.0 的 `04_assets/MHGU_romfs/romfs` 和曙光 Switch 16.0.1 的 `04_assets/MHRS_dump`，含游戏本体、patch_015 之前及该版更新和对应主程序。另备 REasy、RSZ 类型库、query_tdb、动作、音效、特效与贴图处理工具和 arcBarber 1.3。相关目录和格式见各项目的提取脚本。
- 目标目录需具备完整的动作和音画工具链，包括 `gu_lmt`、`mtgu_tex`、`effect_resource_graph`、`wwiser` 和 `06_tools` 的本地依赖。原始素材、提取物、生成表、安装包、玩家配置、运行日志和存档均不入库。各模块的 `mod.ini` 是构建输入。
- 在独立工作区运行 `00_env/work.ps1 -New`。确认每条命令成功后继续，使用全新任务目录。游戏验证仅限隔离副本。回退时切回原源码分支，保留原存档和各模块偏好。

## Build setup

This 2027-01-02 source snapshot targets MHGU 1.4.0, Relink API 1 and Native ABI 17. Akumi-xu authorizes public hosting and edits by the MHRelink team. Retain existing credits and third-party notices. Each module loads independently.

Run the command above at the repository root with a new destination outside the checkout. It assembles the three trees and reuses the public inputs in [inputs.json](inputs.json). Review all three consumers if those inputs change. Automatic impact analysis follows explicit `uses` only. W13 uses the Horn pace rules, Hammer view and menu templates and Dual Blades timing helpers. W12 also uses the Hammer menu and wire generators. All three build the same Item Box layout. The Relink hosts service the internal `forge.h` interface.

Use the module guides in a separate, fully provisioned workspace. The assembled review tree still needs the local inputs and transitive generator dependencies listed above. Put Clang and ARM GCC on PATH. Provide your own GU and Sunbreak Switch data through patch_015, the matching SDK and NDK, extraction tools, schema and audio, animation, texture and effect toolchains. Never overwrite an active tree or publish extracted data, logs, generated tables, saves or player settings. Each `mod.ini` is a build manifest. Create a fresh marked directory for each build. Stop on the first failed command. Use isolated game copies only. To roll back, switch back to the previous source branch and retain saves and preferences.
