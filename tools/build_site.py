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
DESC_MAX = 110  # 卡片上只放得下两行；多出来的细节留给仓库里的 spec.md


def clean_description(text: str) -> str:
    kept = [s for s in re.split(r'(?<=。)', text or '')
            if s.strip() and not any(b in s for b in BOILER)]
    return ''.join(kept).strip()


def description_of(man: dict, d: Path) -> str:
    """卡片描述：manifest.summary 优先（手写短句），否则把长描述截到第一句/上限。"""
    summary = (man.get('summary') or '').strip()
    if summary:
        return summary
    text = clean_description(man.get('description') or spec_fallback(d))
    if len(text) <= DESC_MAX:
        return text
    # 优先在第一个句子边界截断；英文句号后跟空格，中文句号本身即可。
    m = re.search(r'(?<=[。！？])\s|(?<=[a-z0-9])\.\s', text[:DESC_MAX + 20])
    cut = m.end() if m and m.end() <= DESC_MAX else 0
    if not cut:
        cut = text.rfind(' ', 0, DESC_MAX)  # 英文按词截断，避免半个单词
    if cut <= 0:
        cut = DESC_MAX
    return text[:cut].rstrip(' ,;，；、') + '…'


def cheats_of(man: dict, d: Path) -> bool:
    """是否有金手指：只认明确的交付物（extras 的 cheats 文件 / 配置里的 hle_cheats 或 cheats 路径），
    不做关键词猜测——spec 里提到 'no cheat is in play' 或撤回的 dm_cheats_present 并不是有金手指。"""
    if man.get('cheats') is True:
        return True
    if any('hle_cheats' in k or '/cheats/' in k or k.startswith('cheats/')
           for k in man.get('files', {})):
        return True
    extras = d.parent.parent / 'extras' / d.name
    return extras.is_dir() and any(p.name.startswith('cheats-') for p in extras.iterdir())


def added_of(man: dict) -> str:
    """加入仓库的日期：优先 provenance.ingested_at，退回 created_at / updated_at。"""
    prov = man.get('provenance') or {}
    for value in (prov.get('ingested_at'), man.get('created_at'), man.get('updated_at')):
        if isinstance(value, str) and re.match(r'^\d{4}-\d{2}-\d{2}', value):
            return value[:10]
    return ''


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
        m = re.search(r'#(\d+)', detail)   # detail 应只含 PR 号；正则兜底，避免整段叙述被当成号拼进 URL
        if m:
            return {'kind': 'pr', 'label': f'PR #{m.group(1)}', 'url': UPSTREAM_PULL + m.group(1)}
    if kind == 'fork-pr':
        m = re.search(r'#(\d+)', detail)
        return {'kind': 'pr', 'label': f'PR {detail}' if m else 'PR', 'url': FORK_PULL + (m.group(1) if m else '')}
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
            'description': description_of(man, d),
            'cheats': cheats_of(man, d),
            'added': added_of(man),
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
    SITE.mkdir(parents=True, exist_ok=True)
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
