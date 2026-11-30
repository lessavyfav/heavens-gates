# Heaven's Gates (the LFO) 0.15: the page changes for Tim's OK, two a row with captions
import sys
from PIL import Image, ImageDraw, ImageFont
src, out = sys.argv[1], sys.argv[2]
scenes = [('main', 'As it loads: the hint in dim red, DEPTH on green'),
          ('main-shift', 'Shift held: WIDTH on Shift + green, rate 1/16'),
          ('free', 'Shift held: a free rate (left past 1/2), +- 14 st on pitch'),
          ('settings-free', 'Settings at a free rate: SYNC reads FREE'),
          ('neg50', '- at depth 50 %: hangs from the top'),
          ('pos50', '+ at depth 50 %: stands on the floor'),
          ('bi70', '+- at 70 % on a knob: round the middle'),
          ('bi70-ofs', 'Settings: +- 70 %, offset +15 %')]
W, Ht, pad, cap = 752, 376, 28, 40
rows = (len(scenes) + 1) // 2
sheet = Image.new('RGB', (2 * W + 3 * pad, rows * (Ht + cap) + (rows + 1) * pad), (28, 28, 30))
d = ImageDraw.Draw(sheet); f = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', 21, index=0)
for i, (sc, t) in enumerate(scenes):
    cx = pad + (i % 2) * (W + pad); cy = pad + (i // 2) * (Ht + cap + pad)
    d.text((cx, cy), t, font=f, fill=(200, 200, 205))
    sheet.paste(Image.open('%s/hvnsg8s-%s.png' % (src, sc)).convert('RGB'), (cx, cy + cap))
sheet.save(out); print('saved', out, sheet.size)
