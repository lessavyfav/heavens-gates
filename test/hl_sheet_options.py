# the window options side by side (A: one colour, brightness = depth; B: the exact band over an outline), the top of
# each screen only (title, window, steps)
import sys
from PIL import Image, ImageDraw, ImageFont
src, out = sys.argv[1], sys.argv[2]
rows = [('main', '- at 100 % (as it loads)'), ('neg50', '- at 50 %'), ('pos50', '+ at 50 %'), ('bi70', '+- at 70 %'),
        ('bi70-ofs', '+- at 70 %, offset +15 %')]
W, H, pad, cap, top = 752, 168, 24, 34, 50
sheet = Image.new('RGB', (2 * W + 3 * pad, top + len(rows) * (H + cap + pad) + pad), (28, 28, 30))
d = ImageDraw.Draw(sheet)
f = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', 22, index=0)
fb = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', 26, index=1)
d.text((pad, 14), 'A  one colour, brightness = depth', font=fb, fill=(235, 235, 240))
d.text((2 * pad + W, 14), 'B  exact band over an outline', font=fb, fill=(235, 235, 240))
for j, (sc, t) in enumerate(rows):
    y = top + pad + j * (H + cap + pad)
    for k, v in enumerate((1, 2)):
        x = pad + k * (W + pad)
        d.text((x, y), t, font=f, fill=(200, 200, 205))
        im = Image.open('%s/hvnsg8s-%s-v%d.png' % (src, sc, v)).convert('RGB').crop((0, 0, W, H))
        sheet.paste(im, (x, y + cap))
sheet.save(out); print('saved', out, sheet.size)
