#!/usr/bin/env python3
"""Pack every config into one zip: dist/nx2a-config-packages-latest.zip
(configs/ + index.md + README.md). The release workflow attaches it to the rolling
snapshot release; players unzip and import the game they want. The name is stable on
purpose: the snapshot release has a 1000-asset cap, and a per-commit name would leak
one asset per commit instead of replacing.

    python3 tools/pack_zip.py              # the bulk zip
    python3 tools/pack_zip.py --per-config # also one zip per config (the app import entry eats those)
"""
import subprocess
import sys
import zipfile
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent


def main():
    dist = REPO / 'dist'
    dist.mkdir(exist_ok=True)
    out = dist / 'nx2a-config-packages-latest.zip'
    n = 0
    with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
        for name in ('index.md', 'README.md'):
            zf.write(REPO / name, name)
        for p in sorted((REPO / 'configs').rglob('*')):
            if p.is_file():
                zf.write(p, p.relative_to(REPO).as_posix())
                n += 1
    print(f'{out.name}: {n} 个文件，{out.stat().st_size / 1048576:.1f} MB')

    if '--per-config' in sys.argv:
        per = dist / 'configs'
        per.mkdir(exist_ok=True)
        for d in sorted((REPO / 'configs').iterdir()):
            if not d.is_dir():
                continue
            zpath = per / f'{d.name}.zip'
            with zipfile.ZipFile(zpath, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
                for p in sorted(d.rglob('*')):
                    if p.is_file():
                        zf.write(p, p.relative_to(d).as_posix())   # manifest.json 在 zip 根（导入入口的格式）
            print(f'  configs/{zpath.name} {zpath.stat().st_size // 1024} KB')


if __name__ == '__main__':
    sys.exit(main())
