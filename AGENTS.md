# 团队协作 / Team collaboration

**接到登记、更新、预留或上传源码请求时**，先读 [AI 登记流程](docs/ai-registration.md)。从实际 `mod.ini` 取运行 ID，先运行 `python tools/team.py plan ID --json`。新 ID 也可查。对照已交付版本和构建输入，分别确认源码公开范围与推送权限。新建源码入口先用 `team.py source ... --dry-run --json`，核对每个文件或外链字段。外链标为 private 也会公开仓库名、引用和路径。已有入口原位维护。完成后按 [PR 模板](.github/pull_request_template.md) 回报登记、源码对应关系、验证、缺口及 PR 或本地状态。默认不合并。

For registrations, releases, plans or source sharing, read the [AI workflow](docs/ai-registration.md) first. Use the exact runtime ID and run `python tools/team.py plan ID --json` even for new IDs. Verify the shipped build, disclosure rights and permission to push separately. Preview new imports or pointers with `team.py source ... --dry-run --json`. Even private links expose repo, ref and paths. Update existing entries in place. Report evidence, gaps and PR or local status using the [PR template](.github/pull_request_template.md). Leave merging to maintainers by default.

本库公开。先读 [团队开发](docs/team.md) 和 [登记规则](CONTRIBUTING.md)。使用 Python 3.10+ 标准库，从仓库根目录执行命令。

This repository is public. Read [Team development](docs/team.md) and [Contributing](CONTRIBUTING.md). Run commands from the root with the Python 3.10+ standard library.

1. 已知模块运行 `python tools/team.py list ID`，核对源码、构建方法、正式登记、已占用和开发预留。新模块用 `python tools/team.py reserve ... --dry-run` 试查。先解决重叠，再提交预留。Monster-Ports 已登记的内容沿用其快照。
2. 有写权限的成员可在分支上修改他人已授权共享的源码。保留作者和许可。修改 `shared/` 时核对所有 `uses` 使用者。外部项目改原仓库，私有仓库只保留获准公开的入口。
3. 源码和构建说明放 `sources/<id>/` 或 `shared/<name>/`。禁止上传游戏资源、反编译源码、存档、密钥、二进制、私人路径和原始采集记录。不要把开发预留写入 `mods/` 或玩家报告。
4. 运行 `python tools/team.py check` 和改动相关的测试。正式登记变化时按贡献说明检查两份报告。共享行为变化需隔离混装验证，交代两个加载顺序、平台及未测项。不得通过扩大豁免或移除原登记消除报错。
5. 经授权后推送自己的分支，提 PR 说明改动范围、证据和回退方法。保留其他成员尚未合并的工作。

1. For known IDs inspect `python tools/team.py list ID` for source, build instructions, ownership and plans. Preview new claims with `python tools/team.py reserve ... --dry-run`. Resolve overlaps before submitting. Reuse the Monster-Ports snapshot.
2. Writers may change any authorized shared project on a branch. Keep credits and notices. Check all `uses` consumers when changing `shared/`. Edit linked projects upstream. Publish only approved pointers to private code.
3. Keep source and build instructions in `sources/<id>/` or `shared/<name>/`. Exclude game assets, decompiled code, saves, keys, binaries, private paths and raw captures. Keep plans out of `mods/` and player reports.
4. Run `python tools/team.py check` and relevant tests. Validate both reports when releases change. For shared behavior test relevant combinations in isolation and state load orders, platforms and gaps. Preserve existing registrations and conflict evidence.
5. Push an authorized feature branch and open a PR with scope, evidence and rollback steps. Preserve other contributors' pending work.
