# the playhead dot as an animated GIF: three patterns stacked (the top of each screen), one bar in 48 frames
import sys
from PIL import Image, ImageDraw, ImageFont
src, out = sys.argv[1], sys.argv[2]
rows = [('f1', 'As it loads: VOLUME, - 100 %, CLASSIC SQU'), ('f2', 'VOLUME, - 80 %, 4TH SAW 100 % (pump)'),
        ('f3', 'VOLUME (white) + the green knob, ROTATE 2 +2 (lilac / black), 4TH SIN')]
W, H, cap, pad = 564, 128, 28, 12
f = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', 17, index=0)
frames = []
for i in range(48):
    im = Image.new('RGB', (W + 2 * pad, pad + len(rows) * (cap + H + pad)), (28, 28, 30))
    d = ImageDraw.Draw(im)
    for j, (k, t) in enumerate(rows):
        y = pad + j * (cap + H + pad)
        d.text((pad, y + 4), t, font=f, fill=(210, 210, 215))
        im.paste(Image.open('%s/hvnsg8s-%s-%02d.png' % (src, k, i)).convert('RGB').crop((0, 0, W, H)), (pad, y + cap))
    frames.append(im.quantize(colors=64, method=Image.MEDIANCUT))
frames[0].save(out, save_all=True, append_images=frames[1:], duration=42, loop=0, optimize=True)
print('saved', out)
