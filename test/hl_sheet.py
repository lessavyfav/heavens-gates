# Heaven's Gates' (the LFO's) page sheet: the opfont renders two a row with captions (as Heaven's Gates' preview sheet)
import sys
from PIL import Image, ImageDraw, ImageFont
src, out = sys.argv[1], sys.argv[2]
scenes = [('main', 'As it loads: CLASSIC, SQU 50 %, depth 100 % on VOLUME'),
          ('main-shift', 'Shift held: SON SIN, depth 60 %, rotate -2, swing 58 %'),
          ('ex02', 'VOLUME, - at 80 %: 4TH SAW 100 %, a pump'),
          ('two', 'Two destinations: VOLUME at 1/16 (white), the green knob at 1/8T (lilac)'),
          ('free', 'Shift held at a free rate: 8.9 Hz, PITCH +- 14 st'),
          ('random', 'After pushes: green, white, Shift + green (saved)'),
          ('settings', 'Orange push: the settings page as it loads'),
          ('d2d', 'Settings, Shift held: destination 2, the green knob + 50 %'),
          ('step', 'Blue push: step editing, period 2 of 5 its own SAW'),
          ('custom', 'After step editing: CUSTOM, CUST per period')]
W, Ht, pad, cap = 752, 376, 28, 40
rows = (len(scenes) + 1) // 2
sheet = Image.new('RGB', (2 * W + 3 * pad, rows * (Ht + cap) + (rows + 1) * pad), (28, 28, 30))
d = ImageDraw.Draw(sheet); f = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', 21, index=0)
for i, (sc, t) in enumerate(scenes):
    cx = pad + (i % 2) * (W + pad); cy = pad + (i // 2) * (Ht + cap + pad)
    d.text((cx, cy), t, font=f, fill=(200, 200, 205))
    sheet.paste(Image.open('%s/hvnsg8s-%s.png' % (src, sc)).convert('RGB'), (cx, cy + cap))
sheet.save(out); print('saved', out, sheet.size)
