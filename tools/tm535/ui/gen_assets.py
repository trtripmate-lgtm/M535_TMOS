"""M535 UI varlik uretici -> ui_assets.h  (M669 tools/hibrit/gen_hybrid_assets.py yaklasimi, M535 boyutlari)
Font: A8 glif tablolari (Turkce dahil). Ikon: A8 maske (SVG path -> rsvg-convert veya ImageMagick). Logo: ARGB.
Kullanim: python3 gen_assets.py <M669_new/tools/hibrit> <ui_assets.h>
Gerekli: Pillow, fontTools, rsvg-convert VEYA ImageMagick (magick/convert).
"""
import os, re, shutil, subprocess, sys, tempfile
from PIL import Image, ImageFont

hib, out_h = sys.argv[1:3]
fonts_dir = os.path.join(hib, 'fonts')
here = os.path.dirname(os.path.abspath(__file__))
tas = os.path.join(here, '..', '..', '..', 'docs', 'tasarim', 'gen_tasarim.py')

TR = 'ÇĞİÖŞÜçğıöşü°–·×—…'
LATX = 'äöüßéèêëàâîïôûùçœñáíóúãõąćęłńśźżÿìòÄÖÜÉÈÊËÀÂÎÏÔÛÙÇŒÑÁÍÓÚÃÕĄĆĘŁŃŚŹŻÌÒ¿¡«»'
CYR = ''.join(chr(c) for c in range(0x410, 0x450)) + 'Ёё'
ASCII = ''.join(chr(c) for c in range(32, 127))
FULL = ASCII + TR + LATX + CYR
FONTS = [  # (ad, ttf, boyut, karakterler)
    ('F_S220', 'Barlow-Bold.ttf', 220, '0123456789'),
    ('F_S116', 'Barlow-Bold.ttf', 116, '0123456789'),
    ('F_S96', 'Barlow-Bold.ttf', 96, '0123456789:'),
    ('F_S46', 'SairaCondensed-SemiBold.ttf', 46, '0123456789:'),
    ('F_S40', 'SairaCondensed-SemiBold.ttf', 40, '0123456789%:-./ '),
    ('F_B34', 'Barlow-Bold.ttf', 34, FULL),
    ('F_B28', 'Barlow-Bold.ttf', 28, FULL),
    ('F_B24', 'Barlow-SemiBold.ttf', 24, FULL),
    ('F_B22', 'Barlow-SemiBold.ttf', 22, FULL),
    ('F_B18', 'Barlow-SemiBold.ttf', 18, FULL),
    ('F_B14', 'Barlow-SemiBold.ttf', 14, FULL),
]
ICONS = [('sd', 28), ('sdyok', 28), ('wifi', 28), ('bt', 28),
         ('carplay', 48), ('cast', 48), ('apple', 48), ('android', 48), ('tel', 48), ('ileri', 30), ('geri', 28), ('kapat', 28),
         ('gunduz', 36), ('gece', 36), ('ayar', 36), ('mola', 30), ('odak', 36),
         ('tema', 36), ('surum', 36), ('lastik', 36),
         ('ekran', 36), ('zaman', 36), ('dil', 36), ('guncel', 36), ('sifirla', 36), ('hedef', 36),
         ('check', 24)]

# ikon path'leri docs/tasarim/gen_tasarim.py IC sozlugunden okunur
src = open(tas, encoding='utf-8').read()
PATH = dict(re.findall(r"\b([a-z]+)='([^']+)'", src))
PATH['check'] = 'M5 13l4 4L19 7'
PATH['cast'] = 'M2 16.1A5 5 0 0 1 5.9 20M2 12.05A9 9 0 0 1 9.95 20M2 8V6a2 2 0 0 1 2-2h16a2 2 0 0 1 2 2v12a2 2 0 0 1-2 2h-6M2 20h.01'
PATH['odak'] = 'M12 3a6 6 0 0 0 9 9 9 9 0 1 1-9-9zM19 3v4M21 5h-4'
PATH['apple'] = 'M18.71 19.5c-.83 1.24-1.71 2.45-3.05 2.47-1.34.03-1.77-.79-3.29-.79-1.53 0-2 .77-3.27.82-1.31.05-2.3-1.32-3.14-2.53C4.25 17 2.94 12.45 4.7 9.39c.87-1.52 2.43-2.48 4.12-2.51 1.28-.02 2.5.87 3.29.87.78 0 2.26-1.07 3.81-.91.65.03 2.47.26 3.64 1.98-.09.06-2.17 1.28-2.15 3.81.03 3.02 2.65 4.03 2.68 4.04-.03.07-.42 1.44-1.38 2.83M15.97 6.33c.64-.78 1.08-1.86.96-2.94-.93.04-2.06.62-2.72 1.4-.58.68-1.1 1.79-.96 2.84 1.04.08 2.09-.52 2.72-1.3'
PATH['android'] = 'M12 2.5L3.8 19.6c-.3.6.2 1.3.9 1.1L12 18.2l7.3 2.5c.7.2 1.2-.5.9-1.1L12 2.5zm0 5.4l4.1 8.8-4.1-1.4-4.1 1.4L12 7.9z'
FILLED_ICONS = {'apple', 'android'}

out = []; w = out.append; total = 0
w('/* OTOMATIK URETILDI: tools/tm535/ui/gen_assets.py - elle duzenlemeyin. */')
w('#ifndef UI_ASSETS_H\n#define UI_ASSETS_H\n#include <stdint.h>\n')
w('typedef struct { uint16_t cp; int16_t w, h, xoff, yoff, adv; uint32_t off; } ui_glyph_t;')
w('typedef struct { const ui_glyph_t *g; int n; const uint8_t *data; int ascent; int size; } ui_font_t;')
w('typedef struct { uint16_t w, h; const uint8_t *a; } ui_icon_t;\n')

def carr(name, data):
    s = ['static const uint8_t %s[%d] = {' % (name, len(data))]
    for i in range(0, len(data), 40):
        s.append(','.join(str(b) for b in data[i:i + 40]) + ',')
    s.append('};')
    return '\n'.join(s)

from fontTools.ttLib import TTFont
_cmaps = {}
def _has(ttf, ch):
    if ttf not in _cmaps: _cmaps[ttf] = TTFont(os.path.join(fonts_dir, ttf)).getBestCmap()
    return ord(ch) in _cmaps[ttf]
def _fallback(ttf, size):
    f = ImageFont.truetype(os.path.join(fonts_dir, 'NotoSans-Cyr.ttf'), size)
    wght = 700 if 'Bold' in ttf else 600
    try: f.set_variation_by_axes([wght, 90])
    except Exception: pass
    return f

for fname, ttf, size, chars in FONTS:
    font = ImageFont.truetype(os.path.join(fonts_dir, ttf), size)
    asc, _ = font.getmetrics()
    fb = None
    data = bytearray(); gl = []
    for ch in sorted(set(chars), key=ord):
        gf, gasc = font, asc
        if ch.strip() and not _has(ttf, ch):
            if fb is None: fb = _fallback(ttf, size)
            gf, gasc = fb, fb.getmetrics()[0]
        mask, off = gf.getmask2(ch, mode='L')
        gw, gh = mask.size
        gl.append((ord(ch), gw, gh, off[0], off[1] - gasc, int(round(gf.getlength(ch))), len(data)))
        data += bytes(mask) if gw and gh else b''
    total += len(data)
    w(carr(fname + '_data', data))
    w('static const ui_glyph_t %s_g[%d] = {' % (fname, len(gl)))
    for g in gl: w('  {%d,%d,%d,%d,%d,%d,%d},' % g)
    w('};')
    w('static const ui_font_t %s = { %s_g, %d, %s_data, %d, %d };\n' % (fname, fname, len(gl), fname, asc, size))

def render(svgp, pngp, s):
    if shutil.which('rsvg-convert'):
        subprocess.run(['rsvg-convert', '-w', str(s), '-h', str(s), '-o', pngp, svgp], check=True)
    else:
        im = shutil.which('magick') or shutil.which('convert')
        if not im: sys.exit('rsvg-convert veya ImageMagick gerekli')
        # yuksek yogunluk -> sonra boyuta indir (path ince cizgiler icin)
        cmd = [im] + (['convert'] if os.path.basename(im).startswith('magick') else []) + \
              ['-background', 'none', '-density', '600', svgp, '-resize', '%dx%d' % (s, s), pngp]
        subprocess.run(cmd, check=True)

tmp = tempfile.mkdtemp()
for name, s in ICONS:
    sw = 2.0 if s <= 36 else 1.8
    if name in FILLED_ICONS:
        svg = ('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 24 24" fill="#fff" stroke="none">'
               '<path d="%s"/></svg>') % (s, s, PATH[name])
    else:
        svg = ('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 24 24" fill="none" stroke="#fff" '
               'stroke-width="%s" stroke-linecap="round" stroke-linejoin="round"><path d="%s"/></svg>') % (s, s, sw, PATH[name])
    sp = os.path.join(tmp, 'i.svg'); pp = os.path.join(tmp, 'i.png')
    open(sp, 'w').write(svg); render(sp, pp, s)
    a = Image.open(pp).convert('RGBA').resize((s, s)).split()[3].tobytes()
    total += len(a)
    w(carr('IC_%s_%d_a' % (name, s), a))
    w('static const ui_icon_t IC_%s_%d = { %d, %d, IC_%s_%d_a };' % (name, s, s, s, name, s))

# logo (tm_mark.png) ARGB 0xAARRGGBB, 40 px yukseklik
m = Image.open(os.path.join(hib, 'tm_mark.png')).convert('RGBA')
m.thumbnail((40, 40), Image.LANCZOS)
px = list(m.getdata())
w('static const uint32_t UI_LOGO_px[%d] = {' % len(px))
for i in range(0, len(px), 12):
    w(','.join('0x%02X%02X%02X%02Xu' % (p[3], p[0], p[1], p[2]) for p in px[i:i + 12]) + ',')
w('};')
w('static const int UI_LOGO_W = %d, UI_LOGO_H = %d;' % m.size)
total += len(px) * 4
w('\n/* toplam veri: %d bayt */\n#endif' % total)
open(out_h, 'w', encoding='utf-8').write('\n'.join(out) + '\n')
print('ok', out_h, total, 'bayt')
