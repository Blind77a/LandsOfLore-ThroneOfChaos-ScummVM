# SPDX-License-Identifier: GPL-3.0-or-later
# Extracts a CPS image from your own Lands of Lore PAK files and saves it as PNG (for development only).
# Usage: python cps_dump.py <game data dir> <NAME.CPS> <out.png>
import sys, struct, glob, os, zlib

def pak_entries(path):
    d = open(path, 'rb').read()
    out, pos = {}, 0
    first = struct.unpack_from('<I', d, 0)[0]
    items = []
    while pos < first:
        off = struct.unpack_from('<I', d, pos)[0]; pos += 4
        if off == 0: break
        end = d.index(b'\0', pos); name = d[pos:end].decode('latin1'); pos = end + 1
        items.append((name, off))
    for i, (n, o) in enumerate(items):
        e = items[i+1][1] if i + 1 < len(items) else len(d)
        out[n.upper()] = d[o:e]
    return out

def lcw(src, size):
    dst = bytearray(); i = 0
    while len(dst) < size:
        c = src[i]; i += 1
        if c == 0x80: break
        if not c & 0x80:
            cnt = (c >> 4) + 3; off = ((c & 0xF) << 8) | src[i]; i += 1
            for _ in range(cnt): dst.append(dst[-off])
        elif not c & 0x40:
            cnt = c & 0x3F; dst += src[i:i+cnt]; i += cnt
        elif c == 0xFE:
            cnt, v = struct.unpack_from('<HB', src, i); i += 3; dst += bytes([v]) * cnt
        elif c == 0xFF:
            cnt, off = struct.unpack_from('<HH', src, i); i += 4
            for k in range(cnt): dst.append(dst[off + k])
        else:
            cnt = (c & 0x3F) + 3; off = struct.unpack_from('<H', src, i)[0]; i += 2
            for k in range(cnt): dst.append(dst[off + k])
    return bytes(dst[:size])

def png(path, w, h, rgb):
    raw = b''.join(b'\0' + rgb[y*w*3:(y+1)*w*3] for y in range(h))
    ch = lambda t, b: struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b) & 0xffffffff)
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) + ch(b'IDAT', zlib.compress(raw)) + ch(b'IEND', b''))

datadir, name, outp = sys.argv[1], sys.argv[2].upper(), sys.argv[3]
for pak in glob.glob(os.path.join(datadir, '*.PAK')):
    e = pak_entries(pak)
    if name in e:
        d = e[name]; print('found in', os.path.basename(pak)); break
else:
    sys.exit('not found')
comp = d[2]; size = struct.unpack_from('<I', d, 4)[0]; palsize = struct.unpack_from('<H', d, 8)[0]
pal = d[10:10+palsize]; img = d[10+palsize:]
pix = lcw(img, size) if comp == 4 else img[:size]
if palsize >= 768: P = [min(255, b * 255 // 63) for b in pal[:768]]
else: P = [v for i in range(256) for v in (i, i, i)]
rgb = bytes(P[p*3+k] for p in pix[:64000] for k in range(3))
png(outp, 320, 200, rgb); print('comp', comp, 'size', size, 'pal', palsize)
