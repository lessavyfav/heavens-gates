# README banner, animated as Sketch+'s (2026-12-02; from sketchplus/test/readme_banner_montage.py, design/templates/readme/): the card from readme_banner.py, its screen cutting straight through
# four features (no crossfade), drawn by ./preview frame by frame, with the encoder dot behind each clip lit and its caption:
# pick a rhythm (blue), gate two things (orange), edit the steps (blue push), roll the dice (green hold).
# Run from test/ (after building ./preview): python3 readme_banner_montage.py <opfont.svg> <out.gif>
import sys, os
sys.path.insert(0, os.getcwd())
from PIL import Image, ImageDraw, ImageFont
import opfont_render as OR
import readme_banner as RB

fnt = OR.load_font(sys.argv[1]); out = sys.argv[2]
W, H = RB.W, RB.H
STEP = 40                                                       # ms a frame
BLUE, GREEN, WHITE, ORANGE = (0x69, 0x8E, 0xFF), (0x00, 0xED, 0x95), (0xE8, 0xE8, 0xEE), (0xFF, 0x5B, 0x37)
DOTS = [BLUE, GREEN, WHITE, ORANGE]

# the card without its dots: the montage draws them per frame
base, (sx, sy, sw, sh) = RB.card("Heaven's Gates", 'A patterned trance gate,|as an LFO for the OP-1.', dots=False)
x0, dy = 88, RB.card.dots_y
corner = base.split()[3].point(lambda a: 255 if a < 128 else 0)
card = Image.alpha_composite(Image.new('RGBA', (W, H), (14, 14, 18, 255)), base).convert('RGB')
smask = Image.new('L', (sw, sh), 0); ImageDraw.Draw(smask).rounded_rectangle([0, 0, sw - 1, sh - 1], 10, fill=255)
cap = RB.font(0, 21)
S = sw / 320 * 3

def mix(c, a): return tuple(int(v * a + 40 * (1 - a)) for v in c)
def compose(screen, dot, text):
    f = card.copy(); f.paste(screen.resize((sw, sh), Image.LANCZOS), (sx, sy), smask)
    d = ImageDraw.Draw(f)
    for i, c in enumerate(DOTS):
        cx = x0 + 14 + i * 46; d.ellipse([cx - 14, dy - 14, cx + 14, dy + 14], fill=mix(c, 1.0 if i == dot else 0.35))
    d.text((x0 + 14 + 4 * 46 - 4, dy - 12), ' '.join(text), font=cap, fill=DOTS[dot])
    return f
def shot(scene): return OR.frame(fnt, 'ex:' + scene + ':b', S)

frames = []
def clip(scenes, dot, text):
    for sc in scenes: frames.append(compose(shot(sc), dot, text))

# 1. PICK A RHYTHM: patterns and shapes as blue and white turn, the playhead through a bar of each (1.6 s)
looks = ['pat=classic:shape=squ:depth=100', 'pat=4th:shape=saw:width=100:depth=80', 'pat=gallop:shape=sin:depth=100',
         'pat=son:shape=squ:width=30:depth=100']
clip(['%s:at=%d' % (lk, at) for lk in looks for at in range(0, 1600, 40)], 0, 'PICK A RHYTHM')

# 2. GATE TWO THINGS: the Settings Page, VOLUME and destination 2 on the red FX knob at half the speed (the old banner)
per = {0: ('sin', 100, 50, 'p'), 2: ('tri', 80, 20, 'n'), 3: ('squ', 90, 60, 'p'), 5: ('was', 70, 40, 'b'),
       6: ('tri', 100, 70, 'p'), 8: ('saw', 100, 92, 'p'), 10: ('squ', 60, 40, 'n'), 11: ('tri', 100, 70, 'b'),
       13: ('sin', 90, 50, 'n'), 15: ('squ', 100, 30, 'p')}
own = ':'.join('own=%d/shape/%s:own=%d/depth/%d:own=%d/width/%d:own=%d/pol/%s' % (a, s_, a, d, a, w, a, p)
               for a, (s_, d, w, p) in per.items())
two = 'cbits=AD6D:orig=classic:crnd=17:rnd=2:%s:tgt=vol:t2=fx3:d2=80:rt2=50:set=1' % own
clip(['%s:at=%d:at2=%d' % (two, (i * 25) % 1600, (i * 25) // 2) for i in range(96)], 3, 'GATE TWO THINGS')

# 3. EDIT THE STEPS: blue walks the periods (4, 3, 1, 4, 4 steps), then period 2 gets its own shape and depth
st = 'shape=squ:depth=100:cbits=1191:orig=gallop:stepm=1'
seq = []
for i, sel in enumerate([0, 4, 7, 8, 12, 4]):
    seq += [(sel, '') for _ in range(12)]
for sh_ in ['sin', 'tri', 'saw']:
    seq += [(4, 'own=4/shape/%s' % sh_) for _ in range(10)]
for dp in range(100, 55, -5):
    seq += [(4, 'own=4/shape/saw:own=4/depth/%d' % dp) for _ in range(2)]
seq += [(4, 'own=4/shape/saw:own=4/depth/60') for _ in range(20)]
clip(['%s:sel=%d%s:at=%d' % (st, sel, (':' + o) if o else '', (i * 25) % 1600) for i, (sel, o) in enumerate(seq)], 0, 'EDIT THE STEPS')

# 4. ROLL THE DICE: hold green (it spins past 0.4 s), let go: every period a depth of its own (???); then white: shapes
dice = 'cbits=AD6D:orig=classic:shape=squ:depth=100:width=50'
starts = [0, 2, 3, 5, 6, 8, 10, 11, 13, 15]
depths = dict(zip(starts, [100, 40, 80, 60, 100, 30, 90, 50, 70, 100]))
shapes = dict(zip(starts, ['sin', 'tri', 'squ', 'was', 'tri', 'saw', 'squ', 'tri', 'sin', 'saw']))
own_d = ':'.join('own=%d/depth/%d' % (a, v) for a, v in depths.items())
own_s = ':'.join('own=%d/shape/%s' % (a, v) for a, v in shapes.items())
seq, t = [], 0
def run(n, extra):
    global t
    for _ in range(n): seq.append('now=%d:%s:%s:at=%d' % (10000 + t * STEP, dice, extra, (t * 25) % 1600)); t += 1
run(10, '')
for k in range(24): run(1, 'hold=1/0/%d' % (k * STEP))                      # green held 0.96 s
for k in range(36): run(1, '%s:crnd=2:hold=1/0/960:rolled=%d' % (own_d, k * STEP))
for k in range(24): run(1, '%s:crnd=2:hold=2/0/%d' % (own_d, k * STEP))     # white held
for k in range(44): run(1, '%s:%s:crnd=3:hold=2/0/960:rolled=%d' % (own_d, own_s, k * STEP))
clip(seq, 1, 'ROLL THE DICE')

# one palette for every frame (no flicker), its last entry kept for the rounded corners: transparent
pick = frames[::10]
sample = Image.new('RGB', (W, H * len(pick)))
for i, f in enumerate(pick): sample.paste(f, (0, H * i))
pal = sample.quantize(colors=127, method=Image.Quantize.MEDIANCUT)
colours = pal.getpalette()[:127 * 3] + [255, 0, 255]
ref = Image.new('P', (1, 1)); ref.putpalette(colours + [0] * (768 - len(colours)))
q = []
for f in frames:
    im = f.quantize(palette=ref, dither=Image.Dither.NONE); im.paste(127, mask=corner); q.append(im)
q[0].save(out, save_all=True, append_images=q[1:], duration=STEP, loop=0, optimize=True, disposal=1, transparency=127)
print(out, len(q), 'frames', len(q) * STEP / 1000, 's', os.path.getsize(out) // 1024, 'KB')
