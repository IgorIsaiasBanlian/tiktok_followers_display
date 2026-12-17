#!/usr/bin/env python3
# Converte os arquivos .gif.jgz do firmware original do Devil's Eye em GIFs comuns.
# Uso:  python jgz2gif.py arquivo.gif.jgz [mais arquivos...]     (cria "arquivo.gif" ao lado de cada um)
# Requer: pip install pillow
# Formato do .jgz: [4 bytes: tamanho do cabeçalho, little-endian] [cabeçalho JSON] [fluxo zlib com todos os pedaços de quadro em RGB565].
# Cada quadro tem 0 ou mais retângulos (TopX, TopY, largura=BottomX, altura=BottomY, len bytes); quadros sem dados repetem o anterior.
import sys, struct, json, zlib, os
from PIL import Image

def decode(path, big_endian=True):
    d = open(path, 'rb').read()
    n = struct.unpack('<I', d[:4])[0]
    hdr = json.loads(d[4:4 + n])
    raw = zlib.decompress(d[4 + n:])
    canvas = Image.new('RGB', (240, 240), (0, 0, 0))
    frames, durs, pos = [], [], 0
    for fr in hdr['frames']:
        for p in fr['pics']:
            ln = p['len']
            if ln <= 0:
                continue
            w, h = p['BottomX'], p['BottomY']          # nestes arquivos, BottomX/BottomY são largura e altura
            buf = raw[pos:pos + ln]; pos += ln
            px = bytearray(w * h * 3)
            for i in range(w * h):
                v = (buf[2 * i] << 8 | buf[2 * i + 1]) if big_endian else (buf[2 * i + 1] << 8 | buf[2 * i])
                px[3 * i] = ((v >> 11) & 31) * 255 // 31
                px[3 * i + 1] = ((v >> 5) & 63) * 255 // 63
                px[3 * i + 2] = (v & 31) * 255 // 31
            canvas.paste(Image.frombytes('RGB', (w, h), bytes(px)), (p['TopX'], p['TopY']))
        frames.append(canvas.copy())
        durs.append(max(20, fr.get('delay', 2) * 40))   # ms (cada unidade do atraso = 40 ms: um quarto da velocidade do original)
    return hdr, frames, durs

def main():
    if len(sys.argv) < 2:
        print(__doc__ if __doc__ else 'uso: jgz2gif.py arquivo.gif.jgz'); sys.exit(1)
    for path in sys.argv[1:]:
        hdr, frames, durs = decode(path)
        out = path[:-4] if path.lower().endswith('.jgz') else path + '.gif'
        frames[0].save(out, save_all=True, append_images=frames[1:], duration=durs, loop=0, optimize=False)
        print(f"{path} -> {out}  ({len(frames)} quadros, {hdr.get('nickname_en','')})")

if __name__ == '__main__':
    main()
