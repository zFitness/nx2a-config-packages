#!/usr/bin/env python3
"""Regenerate index.md from the configs/ tree: one row per config (tid, names, source,
adapted version, verification status, issue search link). Run after any ingest/update;

    python3 tools/build_index.py

Also syncs the game table into the GAMES:BEGIN/END blocks of both READMEs
(README.md gets the English table, README.zh-CN.md the Chinese one).
"""
import json
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
CONFIGS = REPO / 'configs'

HEADERS = {
    'zh': '| title ID | 游戏 | 来源 | 适配版本 | 验证 | 档案/overlay | 反馈 |',
    'en': '| title ID | Game | Source | Base version | Status | Profile/overlay | Feedback |',
}


def table(rows, lang):
    lines = [HEADERS[lang], '|---|---|---|---|---|---|---|']
    for r in rows:
        first, second, missing = (('en', 'zh', '(name TBD)') if lang == 'en'
                                  else ('zh', 'en', '（待补名）'))
        name = r[first] or r[second] or missing
        if r[first] and r[second]:
            name = f"{r[first]} / {r[second]}"
        issue = f'[issue](https://github.com/zFitness/nx2a-config-packages/issues?q={r["tid"]})'
        lines.append(f"| `{r['tid']}` | {name} | {r['source']} | {r['version']} | {r['status']} "
                     f"| {r['profile']}/{r['overlay']} | {issue} |")
    return lines


def main():
    rows = []
    for d in sorted(CONFIGS.iterdir()):
        man_path = d / 'manifest.json'
        if not d.is_dir() or not man_path.is_file():
            continue
        man = json.loads(man_path.read_text(encoding='utf-8'))
        prov = man.get('provenance', {})
        source = prov.get('detail') or man.get('source', '')
        if prov.get('url'):   # 来源带链接（如玩家的 nx2arm casefile issue）：来源列整段变链接
            source = f'[{source}]({prov["url"]})'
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
    # Verified configs first (play-verified / verified, then compile-verified), the rest after; title ID order within each rank
    rank = {'verified': 0, 'play-verified': 0, 'compile-verified': 1}
    rows.sort(key=lambda r: (rank.get(r['status'], 2), r['tid']))
    lines = [
        '# 配置索引 / Config index',
        '',
        f'共 {len(rows)} 个配置（自动生成：`python3 tools/build_index.py`，请勿手改）。',
        '',
    ] + table(rows, 'zh') + ['']
    (REPO / 'index.md').write_text('\n'.join(lines), encoding='utf-8')
    print(f'index.md: {len(rows)} 个配置')
    # 两个 README 的「游戏列表」段（GAMES:BEGIN/END 标记之间）各同步对应语言的表
    begin, end = '<!-- GAMES:BEGIN -->', '<!-- GAMES:END -->'
    for name, lang in (('README.md', 'en'), ('README.zh-CN.md', 'zh')):
        readme = REPO / name
        if not readme.is_file():
            continue
        text = readme.read_text(encoding='utf-8')
        if begin in text and end in text:
            text = (text[:text.index(begin) + len(begin)] + '\n' + '\n'.join(table(rows, lang))
                    + '\n' + text[text.index(end):])
            readme.write_text(text, encoding='utf-8')
            print(f'{name} 游戏列表已同步')
    missing = [r['tid'] for r in rows if not r['zh'] or not r['en']]
    if missing:
        print(f'双名待补 {len(missing)} 个：{"、".join(missing[:8])}{"..." if len(missing) > 8 else ""}')


if __name__ == '__main__':
    sys.exit(main())
