# The README's banner: a dark card, the name, a tagline, the four encoder colours, and the plugin's real screen.
#   python3 readme_banner.py "<title>" "<line 1|line 2>" <screen.png> <out.png>
#   python3 readme_banner.py "<title>" "<line 1|line 2>" --animate <opfont.svg> <out.gif>   (Heaven's Gates: run from test/,
#     the screen drawn by ./preview frame by frame: randomized, with destination 2's dot at twice the speed)
import sys, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter
HN = '/System/Library/Fonts/HelveticaNeue.ttc'
def font(i, s): return ImageFont.truetype(HN, s, index=i)
W, H, R, SW = 1600, 520, 34, 760
GLOW = (0x69, 0x8E, 0xFF)

def card(title, tagline, dots=True):
    """the card without its screen, and where the screen goes"""
    out = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    bg = Image.new('RGBA', (W, H)); d = ImageDraw.Draw(bg)
    for x in range(W):                                    # a quiet left-to-right gradient
        t = x / W; d.line([(x, 0), (x, H)], fill=(int(14 + 9 * t), int(14 + 9 * t), int(18 + 11 * t), 255))
    g = Image.new('RGBA', (W, H), (0, 0, 0, 0))            # a soft glow behind the screen
    ImageDraw.Draw(g).ellipse([980, 40, 1560, 500], fill=GLOW + (70,))
    bg = Image.alpha_composite(bg, g.filter(ImageFilter.GaussianBlur(90)))
    mask = Image.new('L', (W, H), 0); ImageDraw.Draw(mask).rounded_rectangle([0, 0, W - 1, H - 1], R, fill=255)
    out.paste(bg, (0, 0), mask); d = ImageDraw.Draw(out)
    sh = SW // 2; sx, sy = W - SW - 80, (H - sh) // 2
    d.rounded_rectangle([sx - 16, sy - 16, sx + SW + 16, sy + sh + 16], 24, fill=(6, 6, 8, 255), outline=(48, 48, 58, 255), width=2)
    x0 = 88; maxw = sx - 16 - x0 - 50
    d.text((x0, 92), 'O P - 1   P L U G I N   ·   H U N D E K R A F T', font=font(0, 21), fill=(138, 138, 150, 255))
    size = 112
    while font(1, size).getlength(title) > maxw: size -= 2
    d.text((x0, 128), title, font=font(1, size), fill=(255, 255, 255, 255))
    ty = 128 + size + 26; lines = tagline.split('|')       # | breaks the line where it reads best
    for i, l in enumerate(lines): d.text((x0, ty + i * 40), l, font=font(7, 30), fill=(200, 200, 210, 255))
    dy = ty + len(lines) * 40 + 34
    for i, c in enumerate([(0x69, 0x8E, 0xFF), (0x00, 0xED, 0x95), (0xE8, 0xE8, 0xEE), (0xFF, 0x5B, 0x37)] if dots else []):
        cx = x0 + 14 + i * 46; d.ellipse([cx - 14, dy - 14, cx + 14, dy + 14], fill=c + (255,))
    card.dots_y = dy                                     # where the dots go (the montage draws its own)
    return out, (sx, sy, SW, sh)

def place(base, box, screen):
    sx, sy, sw, sh = box
    im = base.copy(); sc = screen.convert('RGB').resize((sw, sh), Image.LANCZOS)
    m = Image.new('L', (sw, sh), 0); ImageDraw.Draw(m).rounded_rectangle([0, 0, sw - 1, sh - 1], 10, fill=255)
    im.paste(sc, (sx, sy), m); return im

if __name__ == '__main__':
    title, tagline = sys.argv[1], sys.argv[2]
    base, box = card(title, tagline)
    if sys.argv[3] != '--animate':
        place(base, box, Image.open(sys.argv[3])).save(sys.argv[4]); print(sys.argv[4]); sys.exit()
    sys.path.insert(0, os.getcwd())
    import opfont_render as OR
    fnt = OR.load_font(sys.argv[4]); out = sys.argv[5]; S = SW / 320 * 3
    # CLASSIC's steps, each period with values of its own as a hold would give them (???): mixed shapes, depths and
    # widths, polarities up, down and both ways (Tim), and one SAW bowed far out by its width (92 %, Tim); rotate rolls
    # per pass; on the Settings Page (Tim: the page with the destinations): VOLUME, and destination 2 on the red FX knob
    # at 1/8, half dot 1's 1/16 (Tim: visibly slower)
    per = {0: ('sin', 100, 50, 'p'), 2: ('tri', 80, 20, 'n'), 3: ('squ', 90, 60, 'p'), 5: ('was', 70, 40, 'b'),
           6: ('tri', 100, 70, 'p'), 8: ('saw', 100, 92, 'p'), 10: ('squ', 60, 40, 'n'), 11: ('tri', 100, 70, 'b'),
           13: ('sin', 90, 50, 'n'), 15: ('squ', 100, 30, 'p')}
    own = ':'.join('own=%d/shape/%s:own=%d/depth/%d:own=%d/width/%d:own=%d/pol/%s' % (a, sh, a, d, a, w, a, p)
                   for a, (sh, d, w, p) in per.items())
    look = 'cbits=AD6D:orig=classic:crnd=17:rnd=2:%s:tgt=vol:t2=fx3:d2=80:rt2=50:set=1' % own
    frames = []
    for i in range(128):                                       # two passes of dot 1, one of dot 2
        at = (i * 25) % 1600; at2 = (i * 25) // 2
        frames.append(place(base, box, OR.frame(fnt, 'ex:%s:at=%d:at2=%d:b' % (look, at, at2), S)))
    # one palette for every frame (no flicker), its last entry kept for the card's rounded corners: transparent
    flat = [Image.alpha_composite(Image.new('RGBA', (W, H), (14, 14, 18, 255)), f).convert('RGB') for f in frames]
    pal = flat[0].quantize(colors=127, method=Image.Quantize.MEDIANCUT)
    colours = pal.getpalette()[:127 * 3] + [255, 0, 255]              # 127: the corners
    ref = Image.new('P', (1, 1)); ref.putpalette(colours + [0] * (768 - len(colours)))
    corner = frames[0].split()[3].point(lambda a: 255 if a < 128 else 0)
    q = []
    for f in flat:
        im = f.quantize(palette=ref, dither=Image.Dither.NONE); im.paste(127, mask=corner); q.append(im)
    q[0].save(out, save_all=True, append_images=q[1:], duration=40, loop=0, optimize=True, disposal=1, transparency=127)
    print(out, len(q), os.path.getsize(out) // 1024, 'KB')
