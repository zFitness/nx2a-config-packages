#!/usr/bin/env python3
"""Regenerate index.md from the configs/ tree: one row per config (tid, names, source,
adapted version, verification status, issue search link). Run after any ingest/update;

    python3 tools/build_index.py
"""
import json
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
CONFIGS = REPO / 'configs'


def main():
    rows = []
    for d in sorted(CONFIGS.iterdir()):
        man_path = d / 'manifest.json'
        if not d.is_dir() or not man_path.is_file():
            continue
        man = json.loads(man_path.read_text(encoding='utf-8'))
        prov = man.get('provenance', {})
        source = prov.get('detail') or man.get('source', '')
        status = man.get('verification', 'pending')
        files = man.get('files', {})
        n_profile = sum(1 for k in files if k.startswith('profile/'))
        n_overlay = sum(1 for k in files if k.startswith('overlay/'))
        rows.append({
            'tid': man.get('game', d.name),
            'en': man.get('name_en', ''), 'zh': man.get('name_zh', ''),
            'source': source, 'version': man.get('base_code_version', ''),
            'status': status, 'profile': n_profile, 'overlay': n_overlay,
        })
    lines = [
        '# 配置索引 / Config index',
        '',
        f'共 {len(rows)} 个配置（自动生成：`python3 tools/build_index.py`，请勿手改）。',
        '',
        '| title ID | 游戏 | 来源 | 适配版本 | 验证 | 档案/overlay | 反馈 |',
        '|---|---|---|---|---|---|---|',
    ]
    for r in rows:
        name = r['zh'] or r['en'] or '（待补名）'
        if r['zh'] and r['en']:
            name = f"{r['zh']} / {r['en']}"
        issue = f'[issue](https://github.com/zFitness/nx2a-config-packages/issues?q={r["tid"]})'
        lines.append(f"| `{r['tid']}` | {name} | {r['source']} | {r['version']} | {r['status']} "
                     f"| {r['profile']}/{r['overlay']} | {issue} |")
    lines.append('')
    (REPO / 'index.md').write_text('\n'.join(lines), encoding='utf-8')
    print(f'index.md: {len(rows)} 个配置')
    # README 的「游戏列表」段（GAMES:BEGIN/END 标记之间）同步同一张表
    readme = REPO / 'README.md'
    if readme.is_file():
        text = readme.read_text(encoding='utf-8')
        begin, end = '<!-- GAMES:BEGIN -->', '<!-- GAMES:END -->'
        if begin in text and end in text:
            table = '\n'.join(lines[4:])   # 跳过 index 的标题与说明行，表格本体相同
            text = text[:text.index(begin) + len(begin)] + '\n' + table + '\n' + text[text.index(end):]
            readme.write_text(text, encoding='utf-8')
            print('README.md 游戏列表已同步')
    missing = [r['tid'] for r in rows if not r['zh'] or not r['en']]
    if missing:
        print(f'双名待补 {len(missing)} 个：{"、".join(missing[:8])}{"..." if len(missing) > 8 else ""}')


if __name__ == '__main__':
    sys.exit(main())
