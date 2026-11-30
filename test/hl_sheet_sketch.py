# Tim's sketch, drawn by the plugin's screen code (option C): the window strip of each case with its caption, then
# two whole screens
import sys
from PIL import Image, ImageDraw, ImageFont
src, out = sys.argv[1], sys.argv[2]
cases = [('sketch-v3-vbi-v100-v0', '100% depth, bipolar'), ('sketch-v3-vbi-v100-v25', '100% depth, offset +25%, bipolar'),
         ('sketch-v3-vbi-v60-v0', '60% depth, bipolar'), ('sketch-v3-vbi-v50-v-20', '50% depth, offset -20%, bipolar'),
         ('sketch-v3-vpos-v50-v20', '50% depth, offset +20%, polar +'), ('sketch-v3-vpos-v50-v0', '50% depth, polar +'),
         ('sketch-v3-vneg-v100-v0', '100% depth, polar -'), ('sketch-v3-vpos-v100-v0', '100% depth, polar +')]
W, y0, y1, pad, capw = 752, 76, 156, 22, 470
full = [('main-v3', 'As it loads: CLASSIC SQU, - at 100 %'), ('neg50-v3', 'CLASSIC SQU, - at 50 %')]
H = y1 - y0
sheet = Image.new('RGB', (W + capw + 3 * pad, pad + len(cases) * (H + pad) + 50 + 376 + 60), (255, 255, 255))
d = ImageDraw.Draw(sheet); f = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', 24, index=0)
for i, (sc, t) in enumerate(cases):
    y = pad + i * (H + pad)
    sheet.paste(Image.open('%s/hvnsg8s-%s.png' % (src, sc)).convert('RGB').crop((0, y0, W, y1)), (pad, y))
    d.text((2 * pad + W, y + H // 2 - 14), t, font=f, fill=(20, 20, 20))
y = pad + len(cases) * (H + pad) + 20
small = (W // 2 + 60, (W // 2 + 60) // 2)
for k, (sc, t) in enumerate(full):
    x = pad + k * (small[0] + pad)
    d.text((x, y), t, font=f, fill=(20, 20, 20))
    sheet.paste(Image.open('%s/hvnsg8s-%s.png' % (src, sc)).convert('RGB').resize(small, Image.LANCZOS), (x, y + 34))
sheet = sheet.crop((0, 0, sheet.width, y + 34 + small[1] + pad))
sheet.save(out); print('saved', out, sheet.size)
