#!/usr/bin/env python3
"""STEP mode mock-ups (design, before the code): the page code renders each segment's settings over a custom pattern
(preview.c bits=), the segments are spliced into one window, and the labels are redrawn in the OP-1 font with STEP's
layout. python3 hl_sheet_step.py --font <opfont.svg> out.png   (needs ./preview built, as opfont_render.py)"""
import argparse, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import opfont_render as R
from PIL import Image, ImageDraw, ImageFont

W = 752; S = W / 320                                          # image px a unit
COL_X = (14, 99, 183, 268); ROW_Y = ((77, 92), (113, 128))
BRIGHT = ((0x69, 0x8E, 0xFF), (0x00, 0xED, 0x95), (0xB0, 0xB0, 0xBC), (0xFF, 0x5B, 0x37))
DIM = ((0x2A, 0x37, 0x60), (0x0B, 0x5A, 0x3D), (0x48, 0x48, 0x4F), (0x6A, 0x2A, 0x1E))
GREY = (0x73, 0x74, 0x7F); BLUE = BRIGHT[0]

def starts_bits(starts): return '%x' % sum(1 << s for s in starts)
def segments(starts, n=16):
    st = sorted(starts); return [(a, (st[i + 1] if i + 1 < len(st) else n)) for i, a in enumerate(st)]

def window(font, starts, cfgs, base, at, sel=None, shift=0, settings=0):
    """one frame: base settings, each segment's window columns from a render with that segment's settings"""
    bits = starts_bits(starts); segs = segments(starts)
    frames = {}
    def get(cfg):
        key = cfg + ':set=%d:shift=%d' % (settings, shift)
        if key not in frames: frames[key] = R.frame(font, 'ex:bits=%s:%s:at=%d:%s:x' % (bits, base, at, key), S).convert('RGB')
        return frames[key]
    out = get(cfgs[0]).copy()
    y0, y1 = round(33 * S), round(62.4 * S)
    shape = lambda cfg: cfg.split('shape=')[1].split(':')[0]
    for k, ((a, b), cfg) in enumerate(zip(segs, cfgs)):
        xa, xb = round((8 + 19 * a) * S), round((8 + 19 * b) * S)
        seg = get(cfg).crop((xa, y0, xb, y1))
        if not (shape(cfg) == 'squ' and shape(cfgs[k - 1]) == 'squ'):   # the - view's gap: only between two SQU
            col = seg.crop((4, 0, 5, seg.height))
            for x in range(4): seg.paste(col, (x, 0))
        out.paste(seg, (xa, y0))
        if sel is not None and (a, b) != segs[sel]:       # the other segments dimmed
            reg = out.crop((xa, y0, xb, y1)).point(lambda v: int(v * 0.38)); out.paste(reg, (xa, y0))
    if sel is None: return out                            # the page's own step lines: a line a segment (0.27)
    d = ImageDraw.Draw(out)                               # STEP: the selected segment's line in blue
    d.rectangle((round(7 * S), round(62.4 * S), round(313 * S), round(65.6 * S)), fill=(0, 0, 0))
    for k, (a, b) in enumerate(segs):
        x0, x1 = (8 + 19 * a) * S, (8 + 19 * b - 1) * S
        on = k == sel
        d.rectangle((round(x0), round(63.5 * S - (2.2 if on else 1.0)), round(x1), round(63.5 * S + (2.2 if on else 1.0))),
                    fill=BLUE if on else GREY)
    return out

def labels(font, img, cells, lit_row, dot=None):
    """cells[row][col] = (name, value, enabled); dims what is off or on the other row"""
    d = ImageDraw.Draw(img)
    for r in range(2):
        for c in range(4):
            x = COL_X[c]; x1 = (COL_X[c + 1] - 2) if c < 3 else 311
            d.rectangle((round((x - 2) * S), round((ROW_Y[r][0] - 1.5) * S), round(x1 * S), round((ROW_Y[r][1] + 11.5) * S)), fill=(0, 0, 0))
            name, val, on = cells[r][c]
            col = (BRIGHT if (on and r == lit_row) else DIM)[c] + (255,)
            R.draw_text(d, font, x, ROW_Y[r][0], 11, 0, name, col, S)
            R.draw_text(d, font, x, ROW_Y[r][1], 11, 0, val, col, S)
    if dot:                                               # a knob target's circle: (row, word, knob)
        r, word, k = dot
        on = cells[r][0][2] and r == lit_row
        cx = COL_X[0] + R.text_width(font, word, 11) + 3.5 + 2.75; cy = ROW_Y[r][1] + 5.3
        d.ellipse(((cx - 2.75) * S, (cy - 2.75) * S, (cx + 2.75) * S, (cy + 2.75) * S), fill=(BRIGHT if on else DIM)[k])
    return img

def main():
    ap = argparse.ArgumentParser(); ap.add_argument('--font', required=True); ap.add_argument('out'); a = ap.parse_args()
    font = R.load_font(a.font)
    base = 'pol=neg:tgt=vol:rate=52'
    starts = (0, 4, 7, 8, 12)                             # segments of 4, 3, 1, 4 and 4 steps: no named pattern
    cfgs = ['shape=squ:depth=100:width=75', 'shape=saw:depth=60:width=50', 'shape=squ:depth=100:width=50',
            'shape=tri:depth=100:width=50', 'shape=was:depth=80:width=30']
    at = 930                                              # the playhead in the TRI segment
    step = lambda n, of: ('step', '%d of %d' % (n, of), True)
    main_cells = lambda: [[step(2, 5), ('depth', '60%', True), ('shape', 'saw', True), ('mode', 'norm', False)],
                          [('tie', '3 steps', True), ('width', '50%', True), ('rotate', '0', False), ('swing', '50%', False)]]
    set_cells = lambda: [[('target', 'inst', True), ('offset', '0%', False), ('trigger', 'sync', False), ('polar', '-', True)],
                         [('target 2', 'pitch', True), ('depth 2', '7 st', True), ('rate 2', 'same', False), ('pol 2', '+', False)]]
    shots = []
    img = labels(font, window(font, starts, cfgs, base, at, sel=1), main_cells(), 0)
    shots.append((img, 'STEP (blue push): blue picks a segment; its own DEPTH and SHAPE; MODE stays global'))
    img = labels(font, window(font, starts, cfgs, base, at, sel=1, shift=1), main_cells(), 1)
    shots.append((img, 'STEP + Shift: blue ties / unties steps; the segment\'s WIDTH'))
    img = labels(font, window(font, starts, cfgs, base + ':tgt=inst0', at, sel=1, settings=1), set_cells(), 0, dot=(0, 'inst', 0))
    shots.append((img, 'STEP settings (red push): the segment\'s TARGET and POLARITY'))
    img = labels(font, window(font, starts, cfgs, base + ':tgt=inst0', at, sel=1, settings=1, shift=1), set_cells(), 1, dot=(0, 'inst', 0))
    shots.append((img, 'STEP settings with Shift: the segment\'s TARGET 2 and DEPTH 2'))
    # tie / untie on segment 2 (3 steps)
    tie = (0, 4, 8, 12); untie = (0, 4, 6, 7, 8, 12)
    t_cfgs = [cfgs[0], cfgs[1], cfgs[3], cfgs[4]]; u_cfgs = [cfgs[0], cfgs[1], cfgs[1], cfgs[2], cfgs[3], cfgs[4]]
    strips = []
    for st, cf, txt in ((starts, cfgs, 'TIE 3 STEPS'), (tie, t_cfgs, 'Shift + blue right: TIE 4 STEPS (the 1-step segment joins)'),
                        (untie, u_cfgs, 'Shift + blue left: TIE 2 STEPS (its last step is a new segment)')):
        im = window(font, st, cf, base, at, sel=1, shift=1)
        strips.append((im.crop((0, round(30 * S), W, round(67 * S))), txt))
    # the main page after editing: PATTERN reads CUSTOM, each segment drawn with its own settings
    img = labels(font, window(font, starts, cfgs, base, at), [[('pattern', 'custom', True), ('depth', '???', True), ('shape', '???', True), ('mode', 'norm', True)],
                 [('rate', '1/16', True), ('width', '???', True), ('rotate', '0', True), ('swing', '50%', True)]], 0)
    shots.append((img, 'Main page (blue push): CUSTOM; per-segment controls read ???, as after a random push'))
    even = [c.split(':depth=')[0] + ':depth=70:' + c.split(':depth=')[1].split(':', 1)[1] for c in cfgs]
    img = labels(font, window(font, starts, even, base, at), [[('pattern', 'custom', True), ('depth', '70%', True), ('shape', '???', True), ('mode', 'norm', True)],
                 [('rate', '1/16', True), ('width', '???', True), ('rotate', '0', True), ('swing', '50%', True)]], 0)
    shots.append((img, 'Turn DEPTH there: every segment even at 70 %; SHAPE and WIDTH keep theirs'))
    f = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', 17, index=0)
    pad, cap = 14, 28; H = shots[0][0].height
    sh = len(strips[0][0].getdata()) and strips[0][0].height
    total = pad + len(shots) * (cap + H + pad) + cap + 3 * (cap + sh + pad)
    sheet = Image.new('RGB', (W + 2 * pad, total), (28, 28, 30)); d = ImageDraw.Draw(sheet); y = pad
    for img, txt in shots[:4]:
        d.text((pad, y + 4), txt, font=f, fill=(215, 215, 220)); sheet.paste(img, (pad, y + cap)); y += cap + H + pad
    d.text((pad, y + 4), 'Tie / untie, on the selected 3-step segment:', font=f, fill=(215, 215, 220)); y += cap
    for im, txt in strips:
        d.text((pad, y + 4), txt, font=f, fill=(180, 180, 188)); sheet.paste(im, (pad, y + cap)); y += cap + sh + pad
    for img, txt in shots[4:]:
        d.text((pad, y + 4), txt, font=f, fill=(215, 215, 220)); sheet.paste(img, (pad, y + cap)); y += cap + H + pad
    sheet.save(a.out); print('saved', a.out, sheet.size)

if __name__ == '__main__':
    main()
