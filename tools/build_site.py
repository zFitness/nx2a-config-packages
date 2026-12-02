#!/usr/bin/env python3
"""Generate site/games.json from the configs/ tree for the GitHub Pages site.

Run after any ingest/update (same cadence as tools/build_index.py):

    python3 tools/build_site.py

The page itself (site/index.html) is a static, hand-written single file that
fetches games.json at runtime; only the data is generated here.
"""
import json
import re
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
CONFIGS = REPO / 'configs'
SITE = REPO / 'site'
RELEASE = 'https://github.com/zFitness/nx2a-config-packages/releases/download/snapshot'
ISSUES = 'https://github.com/zFitness/nx2a-config-packages/issues?q='

HEADING = re.compile(r'^\s{0,3}#+\s*')


def spec_fallback(d: Path) -> str:
    """First prose line of spec.md, for configs whose manifest has no description."""
    spec = d / 'spec.md'
    if not spec.is_file():
        return ''
    for line in spec.read_text(encoding='utf-8', errors='replace').splitlines():
        line = HEADING.sub('', line).strip()
        if line and not line.startswith('<!--'):
            return line[:200]
    return ''


def main():
    games = []
    for d in sorted(CONFIGS.iterdir()):
        man_path = d / 'manifest.json'
        if not d.is_dir() or not man_path.is_file():
            continue
        man = json.loads(man_path.read_text(encoding='utf-8'))
        tid = man.get('game', d.name)
        files = man.get('files', {})
        games.append({
            'tid': tid,
            'name_en': man.get('name_en', ''),
            'name_zh': man.get('name_zh', ''),
            'description': man.get('description') or spec_fallback(d),
            'source': (man.get('provenance') or {}).get('detail') or man.get('source', ''),
            'version': man.get('base_code_version', ''),
            'status': man.get('verification', 'pending'),
            'profile': sum(1 for k in files if k.startswith('profile/')),
            'overlay': sum(1 for k in files if k.startswith('overlay/')),
            'download': f'{RELEASE}/{tid}.zip',
            'issue': f'{ISSUES}{tid}',
        })
    SITE.mkdir(exist_ok=True)
    (SITE / '.nojekyll').touch()
    out = SITE / 'games.json'
    out.write_text(json.dumps(games, ensure_ascii=False, indent=1) + '\n', encoding='utf-8')
    print(f'{out.relative_to(REPO)}: {len(games)} 个游戏')


if __name__ == '__main__':
    main()
