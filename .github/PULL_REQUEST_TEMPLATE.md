## 改了哪个游戏

- title ID：
- 游戏名（中 / 英）：

## 检查单

- [ ] 基于现有 `configs/<tid>/` 目录修改（没有并立第二个同 tid 目录）
- [ ] `manifest.json` 是 `nx2a.config.v2`，`name_en` / `name_zh` 双名已填
- [ ] 红线自查通过：无密钥、无游戏文件、无越界路径
- [ ] `--dry-run` 报告贴在下方（`python3 tools/config_unpack.py --dry-run <包.zip>`）
- [ ] 改动文件的 orig 基线已带（没有 orig 的会在 manifest 里标 unknown， reviewer 会重点看）

## dry-run 报告

```
（贴在这里）
```

## 说明

（修了什么、怎么验证的、基于哪个 app 版本）
