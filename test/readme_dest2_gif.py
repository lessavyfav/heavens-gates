# README / release GIF (media/destination2.gif, the release's <id>-<ver>-playhead.gif): destination 2 at its own rate,
# three examples stacked (the top of each screen: the header and the window), one bar of destination 1 in 48 frames.
# Run from test/ (after building ./preview): python3 readme_dest2_gif.py <opfont.svg> <out.gif>
import sys, os
sys.path.insert(0, os.getcwd())
from PIL import Image, ImageDraw, ImageFont
import opfont_render as OR

fnt = OR.load_font(sys.argv[1]); out = sys.argv[2]
# rate codes: 1/16 52, 1/8T 51, 1/8 50, 2/1 56; at2 runs in destination 2's own steps (of 16 a bar at 1/16)
rows = [('VOLUME at 1/16 (white) + the green knob at 2/1 (lilac): a slow sweep',
         'pat=classic:shape=squ:tgt=vol:t2=inst1:d2=100:p2=pos:rt2=56', 1 / 32),
        ('VOLUME at 1/16 + the green knob at 1/8T: three against four',
         'pat=classic:shape=sin:tgt=vol:t2=inst1:d2=100:p2=pos:rt2=51', 3 / 4),
        ('VOLUME pump at 1/16 + PITCH + 7 st at 1/8: half speed',
         'pat=4th:shape=saw:width=100:tgt=vol:pol=neg:depth=80:t2=pitch:d2=7:p2=pos:rt2=50', 1 / 2)]
W, H, cap, pad = 564, 128, 28, 12
S = W / 320 * 3
f = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', 17, index=0)
frames = []
for i in range(48):
    at = i * 1600 / 48
    im = Image.new('RGB', (W + 2 * pad, pad + len(rows) * (cap + H + pad)), (28, 28, 30))
    d = ImageDraw.Draw(im)
    for j, (t, look, k) in enumerate(rows):
        y = pad + j * (cap + H + pad)
        d.text((pad, y + 4), t, font=f, fill=(210, 210, 215))
        sc = OR.frame(fnt, 'ex:%s:at=%d:at2=%d:d' % (look, at, at * k), S).resize((W, W // 2), Image.LANCZOS)
        im.paste(sc.crop((0, 0, W, H)), (pad, y + cap))
    frames.append(im.quantize(colors=64, method=Image.Quantize.MEDIANCUT))
frames[0].save(out, save_all=True, append_images=frames[1:], duration=40, loop=0, optimize=True)
print(out, len(frames), os.path.getsize(out) // 1024, 'KB')
