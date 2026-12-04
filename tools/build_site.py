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
UPSTREAM_PULL = 'https://github.com/shirai91/nx2android/pull/'
FORK_PULL = 'https://github.com/zFitness/nx2androidX/pull/'

HEADING = re.compile(r'^\s{0,3}#+\s*')
# 描述里的来源套话（导入时写进 manifest 的记账文字）不在站点展示——来源有结构化字段
BOILER = ('上游未合并 PR', 'porting-notes', '三方合并')


def clean_description(text: str) -> str:
    kept = [s for s in re.split(r'(?<=。)', text or '')
            if s.strip() and not any(b in s for b in BOILER)]
    return ''.join(kept).strip()


def issue_label(url: str) -> str:
    """https://github.com/zFitness/nx2arm/issues/242 -> nx2arm#242 (falls back to the bare URL)."""
    m = re.match(r'https?://github\.com/[^/]+/([^/]+)/issues/(\d+)', url or '')
    return f'{m.group(1)}#{m.group(2)}' if m else (url or '')


def source_of(man: dict) -> dict:
    """manifest 的 provenance → 站点用的结构化来源：用户修复上传，或可点击的 PR / issue 链接。"""
    prov = man.get('provenance') or {}
    kind, detail = prov.get('kind', ''), (prov.get('detail') or '')
    if prov.get('url'):
        return {'kind': 'issue', 'label': issue_label(prov['url']), 'url': prov['url']}
    if kind == 'upstream-pr':
        n = detail.lstrip('#')
        return {'kind': 'pr', 'label': f'PR #{n}', 'url': UPSTREAM_PULL + n}
    if kind == 'fork-pr':
        m = re.search(r'#(\d+)$', detail)
        return {'kind': 'pr', 'label': f'PR {detail}', 'url': FORK_PULL + (m.group(1) if m else '')}
    m = re.search(r'上游未合并 PR #(\d+)', man.get('source', ''))   # 老 manifest 的兜底
    if m:
        return {'kind': 'pr', 'label': f'PR #{m.group(1)}', 'url': UPSTREAM_PULL + m.group(1)}
    return {'kind': 'user', 'label': '', 'url': ''}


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
            'description': clean_description(man.get('description') or spec_fallback(d)),
            'source': source_of(man),
            'version': man.get('base_code_version', ''),
            'status': man.get('verification', 'pending'),
            'profile': sum(1 for k in files if k.startswith('profile/')),
            'overlay': sum(1 for k in files if k.startswith('overlay/')),
            'download': f'{RELEASE}/{tid}.zip',
            'issue': f'{ISSUES}{tid}',
        })
    # Verified configs first (play-verified / verified, then compile-verified), the rest after; title ID order within each rank
    rank = {'verified': 0, 'play-verified': 0, 'compile-verified': 1}
    games.sort(key=lambda g: (rank.get(g['status'], 2), g['tid']))
    SITE.mkdir(exist_ok=True)
    (SITE / '.nojekyll').touch()
    out = SITE / 'games.json'
    out.write_text(json.dumps(games, ensure_ascii=False, indent=1) + '\n', encoding='utf-8')
    print(f'{out.relative_to(REPO)}: {len(games)} 个游戏')
    # shields.io endpoint badge for the READMEs (https://img.shields.io/endpoint?url=.../badge.json)
    badge = {'schemaVersion': 1, 'label': 'games', 'message': str(len(games)), 'color': 'blue'}
    (SITE / 'badge.json').write_text(json.dumps(badge) + '\n', encoding='utf-8')
    print(f'{SITE.relative_to(REPO)}/badge.json: games={len(games)}')


if __name__ == '__main__':
    main()
