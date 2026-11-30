# the - polarity both ways: from the top (the sketch: what is cut) and from the floor (the level), the top of each screen
import sys
from PIL import Image, ImageDraw, ImageFont
src, out = sys.argv[1], sys.argv[2]
rows = [('ex01', 'VOLUME, - 100 %, CLASSIC SQU 50 % (as it loads)'), ('ex11', 'VOLUME, - 50 %, CLASSIC SQU 50 %'),
        ('ex02', 'VOLUME, - 80 %, 4TH SAW 100 % (pump)'), ('ex03', 'VOLUME, - 60 %, GALLOP SQU 30 %, FLIP')]
W, H, pad, cap, top = 752, 168, 24, 34, 50
sheet = Image.new('RGB', (2 * W + 3 * pad, top + len(rows) * (H + cap + pad) + pad), (28, 28, 30))
d = ImageDraw.Draw(sheet)
f = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', 22, index=0)
fb = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', 26, index=1)
d.text((pad, 14), 'From the top: what is cut (the sketch)', font=fb, fill=(235, 235, 240))
d.text((2 * pad + W, 14), 'From the floor: the level (suggested for -)', font=fb, fill=(235, 235, 240))
for j, (sc, t) in enumerate(rows):
    y = top + pad + j * (H + cap + pad)
    for k, suf in enumerate(('', 'd')):
        x = pad + k * (W + pad)
        d.text((x, y), t, font=f, fill=(200, 200, 205))
        sheet.paste(Image.open('%s/hvnsg8s-%s%s.png' % (src, sc, suf)).convert('RGB').crop((0, 0, W, H)), (x, y + cap))
sheet.save(out); print('saved', out, sheet.size)
