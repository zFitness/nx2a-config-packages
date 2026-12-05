#!/usr/bin/env python3
# Blizzard's console packages (Diablo III: Eternal Collection keeps its whole RomFS in 37 of them: CPKs/*.cpk and Update/CPKs/*.cpk, 16 GB). They are not CRI's CPK, whatever the
# extension says: 'D4 C3 B2 A1', u32 version 7, then the archive's own tables, bit-packed and indexed by 64-bit name hashes (main+0x76088c and main+0x7611b0 in 2.7.7 read them).
# Those tables are not read here: every file in the package is found by its own record header instead - {u32 decoded length, u16 stored length} directly in front of a zlib stream,
# and the stream must inflate to exactly the declared length. That length check is what makes the scan trustworthy: half of the '78 da' occurrences in a package are inside other
# records' compressed bytes, and none of those inflates to exactly its header's length. A file stored rather than compressed has the two lengths equal and its bytes after the
# header; only a stored file that starts with the SNO magic (0xDEADBEEF) is found, by that magic (nothing of Diablo III's needs one). The game's assets are SNO files, and the
# shaders sit inside them: each program is a 0x850-byte control section directly followed by its code area (shader_split.py's d3cpk_shaders). The packages are read a window at a
# time and one record is decoded at a time: 16 GB of packages, a few MB in memory whatever the package's size.
# Usage: d3cpk.py <file.cpk> lists the files of the package: record offset, stored length, decoded length, and the first bytes decoded.
import struct, sys, zlib

MAGIC = b'\xd4\xc3\xb2\xa1'
VERSION = 7
SNO = b'\xef\xbe\xad\xde'
ZLIB = b'\x78\xda'   # the stream header every record of Diablo III's packages uses: CMF 0x78 (deflate, 32 KB window), FLG 0xda (maximum compression, no preset dictionary)
STREAM = 0x10000     # a stored length is a u16: no record's bytes run past its own 64 KB
MAXREC = 1 << 26     # a record larger than this is not decoded (Diablo III's largest is 38 MB): a corrupted header cannot make a worker grow
CHUNK = 1 << 22      # bytes of a package held at a time

def is_package(head):
    """'D4 C3 B2 A1' and u32 version 7: the two things cpk.py's 'CPK ' test rejects, and the whole of what this reader needs to know about the package. Reads 8 bytes;
    another version is not read rather than guessed"""
    if head[:4] != MAGIC: return False
    if len(head) < 8: raise ValueError('truncated package header')
    v = struct.unpack_from('<I', head, 4)[0]
    if v != VERSION: raise ValueError(f'version {v}: only version {VERSION} is known')
    return True

def _decode(buf, p, n, c, cap):
    """The decoded bytes of the record whose stream starts at buf[p] and whose header says n decoded / c stored bytes, or None when it is not a record"""
    if not n or not c or n > cap: return None
    s = buf[p:p + c]
    if len(s) != c: return None
    o = zlib.decompressobj()
    try: head = o.decompress(s, 4)   # the first bytes first: most candidates are '78 da' bytes inside another record
    except zlib.error: return None
    if len(head) < 4: return None
    k = min(n, cap) - len(head)
    if k <= 0: return head if len(head) == n and o.eof else None   # a record of 4 bytes or fewer (the head may already be all of it)
    try: out = head + o.decompress(o.unconsumed_tail, k)
    except zlib.error: return None
    return out if len(out) == n and o.eof else None   # the declared length is what the stream holds: that is the record's proof

def records(path, lo=0, hi=None, cap=MAXREC):
    """Every file of the package whose zlib stream starts in the byte range [lo, hi) → (record offset, stored length, decoded length, decoded bytes), in the order they lie in
    the package. A file has one stream, so ranges of one package partition its files exactly - that is how shader_split.py spreads 16 GB over its workers. A record's header is
    the six bytes before its stream, which a range reads from behind its own start; the file is read a CHUNK at a time, never mapped and never read whole."""
    with open(path, 'rb') as f:
        f.seek(0, 2); size = f.tell()
        end = size if hi is None else min(hi, size)
        base = max(0, lo)
        while base < end:
            stop = min(base + CHUNK, end)          # the streams that start in [base, stop)
            skip = 6 if base >= 6 else base        # the header of the first one may lie 6 bytes behind base
            o0 = base - skip
            f.seek(o0); buf = f.read(min(size, stop + STREAM) - o0)
            i, j = skip, min(len(buf), stop - o0)  # candidates at buf[i:j]
            p = buf.find(ZLIB, i, j)
            while p >= 0:
                off = o0 + p - 6
                n, c = struct.unpack_from('<IH', buf, p - 6)
                d = _decode(buf, p, n, c, cap)
                if d is not None: yield off, c, n, d
                p = buf.find(ZLIB, p + 1, j)
            # a file stored rather than compressed: its bytes follow the header, and only the ones that start with the SNO magic are recognizable without the archive's tables
            p = buf.find(SNO, i, j)
            while p >= 0:
                off = o0 + p - 6
                n, c = struct.unpack_from('<IH', buf, p - 6)
                if n == c and n and p + n <= len(buf): yield off, c, n, buf[p:p + n]
                p = buf.find(SNO, p + 1, j)
            base = stop

def files(path):
    """→ [(record offset, stored length, decoded length)] of every file in the package. A full scan: it decodes everything (16 GB of packages here), which is why shader_split.py
    works in ranges (records) instead of listing first"""
    return [(off, csz, usz) for off, csz, usz, _d in records(path)]

def read(path, ent):
    """The decoded bytes of one file, an entry from files() → (record offset, stored length, decoded length)"""
    off, csz, usz = ent[:3]
    with open(path, 'rb') as f:
        f.seek(off); h = f.read(6 + csz)
    if len(h) != 6 + csz: raise ValueError(f'{path}@{off:#x}: the record runs past the end of the package')
    n, c = struct.unpack('<IH', h[:6])
    if n == c and h[6:10] == SNO: data = h[6:6 + n]
    else:
        o = zlib.decompressobj()
        data = o.decompress(h[6:])
        if not o.eof: raise ValueError(f'{path}@{off:#x}: the stream is not whole')
    if len(data) != usz: raise ValueError(f'{path}@{off:#x}: {len(data)} bytes, the header says {usz}')
    return data

if __name__ == '__main__':
    p = sys.argv[1]
    with open(p, 'rb') as f:
        if not is_package(f.read(8)): sys.exit(f'{p}: not a Blizzard console package')
    n = 0
    for off, csz, usz, d in records(p):
        n += 1
        print(f'{off:#012x}\t{csz:6d}\t{usz:9d}\t{d[:8].hex(" ")}\t{d[4:16]!r}')
    print(f'{n:,} files, {p}', file=sys.stderr)
