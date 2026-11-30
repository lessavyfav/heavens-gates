# 10 example settings on the 0.15 window (dark: the full waveform, light: the current range), two a row, two caption
# lines each: what it is, then the settings (target, polarity, depth, offset)
import sys
from PIL import Image, ImageDraw, ImageFont
src, out = sys.argv[1], sys.argv[2]
ex = [('ex01', '1. As it loads: a volume gate', 'VOLUME, -, depth 100 %, CLASSIC SQU 50 %'),
      ('ex02', '2. Sidechain pump', 'VOLUME, -, depth 80 %, 4TH SAW 100 %'),
      ('ex03', '3. Soft chop, inverted', 'VOLUME, -, depth 60 %, GALLOP SQU 30 %, FLIP'),
      ('ex04', '4. Filter sweeps down each step', 'INST green, +, depth 70 %, offset -20 %, 16TH TRI 0 %'),
      ('ex05', '5. Pitch wobble at a free rate', 'PITCH, +-, 12 st, 8.9 Hz, SON SIN 50 %'),
      ('ex06', '6. A fifth up on the offbeats', 'PITCH, +, 7 st, 8TH SQU 50 %'),
      ('ex07', '7. Decay plucks', 'ENV D, +, depth 50 %, offset +10 %, CLASSIC WAS 0 %'),
      ('ex08', '8. Effect knob, pushed past the top', 'FX blue, +-, depth 100 %, offset +25 %, ROLL (2 bars)'),
      ('ex09', '9. Two-bar riser on a knob', 'INST blue, +, depth 40 %, offset +30 %, RISER SIN 30 %'),
      ('ex10', '10. Random shapes, widths and depths', 'INST white, +-, depth 80 %, CLASSIC after 3 pushes')]
W, Ht, pad, cap = 752, 376, 28, 64
rows = (len(ex) + 1) // 2
sheet = Image.new('RGB', (2 * W + 3 * pad, rows * (Ht + cap) + (rows + 1) * pad), (28, 28, 30))
d = ImageDraw.Draw(sheet)
fb = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', 23, index=1)
f = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', 20, index=0)
for i, (sc, t, sub) in enumerate(ex):
    cx = pad + (i % 2) * (W + pad); cy = pad + (i // 2) * (Ht + cap + pad)
    d.text((cx, cy), t, font=fb, fill=(235, 235, 240))
    d.text((cx, cy + 30), sub, font=f, fill=(185, 185, 192))
    sheet.paste(Image.open('%s/hvnsg8s-%s.png' % (src, sc)).convert('RGB'), (cx, cy + cap))
sheet.save(out); print('saved', out, sheet.size)
