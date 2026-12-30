# 开发预留 / Development reservations

先从最新 `main` 试查。以下示例只读，编号仅用于说明。

Preview from the latest `main`. This example is read-only and uses illustrative IDs.

```sh
python tools/team.py reserve example --owner your-login --purpose "New quest" --claim quest:12000900 --dry-run
```

确认结果后去掉 `--dry-run`，将生成的 `<id>.json` 提交 PR。合并后团队才可据此排期。已有项目只填新增占用。发布或取消后在 PR 中移除相应预留。[完整示例和冲突说明](../docs/team.md#reserve)

Remove `--dry-run` to create `<id>.json`. Submit it in a PR. The reservation takes effect on merge. For existing projects declare only additions. Release the reservation in a PR on shipment or cancellation. [Examples and conflict handling](../docs/team.md#reserve)
