#!/usr/bin/env python3
"""STEP mode from the plugin's own page code (0.27): a CUSTOM set of 5 periods (4, 3, 1, 4, 4 steps) with values of
their own, the STEP pages, a tie and an untie, RESET and CLEAR, and the pages outside STEP (CUST and evening).
python3 hl_sheet_steps.py --font <opfont.svg> out.png   (needs ./preview built with hl_steps.c, as opfont_render.py)"""
import argparse, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import opfont_render as R
from PIL import Image, ImageDraw, ImageFont

W = 752
BASE = 'pol=neg:tgt=vol:rate=52:shape=squ:depth=100:width=50:at=930'
SEG4 = 'own=4/shape/saw:own=4/depth/60:own=4/target/inst0:own=4/ofs/20:own=4/t2/pitch:own=4/d2/7:own=4/p2/bi'
REST = 'own=0/width/75:own=8/shape/tri:own=12/shape/was:own=12/depth/80:own=12/width/30'
OWN = SEG4 + ':' + REST
SEG6 = SEG4.replace('own=4/', 'own=6/')                  # the untied step: a segment with seg 4's values

def scene(*parts): return 'ex:' + ':'.join(parts) + ':x'

def main():
    ap = argparse.ArgumentParser(); ap.add_argument('--font', required=True); ap.add_argument('out'); a = ap.parse_args()
    font = R.load_font(a.font)
    SS = 4; S = W / 320 * SS
    shot = lambda sc: R.frame(font, sc, S).resize((W, W // 2), Image.LANCZOS)
    st = 'cbits=1191:orig=gallop:' + OWN
    shots = [
        (scene(BASE, st, 'stepm=1:sel=4'), 'STEP (blue push): blue picks a period (2nd of the 5); its own DEPTH and SHAPE; MODE stays global'),
        (scene(BASE, st, 'stepm=1:sel=4:shift=1'), 'STEP + Shift: blue ties / unties single steps; the period\'s WIDTH'),
        (scene(BASE, st, 'stepm=1:sel=4:set=1'), 'STEP settings (red push): the period\'s TARGET and POLARITY'),
        (scene(BASE, st, 'stepm=1:sel=4:set=1:shift=1'), 'STEP settings + Shift: TARGET 2 and DEPTH 2 (the window shows destination 2: only this period has one)'),
    ]
    strips = [
        (scene(BASE, st, 'stepm=1:sel=4:shift=1'), 'TIE 3 STEPS'),
        (scene(BASE, 'cbits=1111:orig=gallop:' + OWN, 'stepm=1:sel=4:shift=1'), 'Shift + blue right: TIE 4 STEPS (the 1-step period joins)'),
        (scene(BASE, 'cbits=11d1:orig=gallop:' + OWN + ':' + SEG6, 'stepm=1:sel=4:shift=1'), 'Shift + blue left: TIE 2 STEPS (its last step is a new period)'),
    ]
    even = OWN.replace(':own=4/depth/60', '').replace(':own=12/depth/80', '')
    after = [
        (scene(BASE, st, 'stepm=1:sel=reset'), 'Blue left of period 1: RESET. The window shows what the blue push out gives: the pattern it came from (GALLOP)'),
        (scene(BASE, st, 'stepm=1:sel=clear'), 'Left again: CLEAR. The push out leaves 16 single steps, nothing of their own'),
        (scene(BASE, st), 'Main page outside STEP: CUSTOM; controls the periods set themselves read CUST'),
        (scene(BASE.replace('depth=100', 'depth=70'), 'cbits=1191:orig=gallop:' + even), 'Turn DEPTH there: every period even at 70 %; SHAPE and WIDTH stay CUST'),
        (scene(BASE, st, 'set=1'), 'Settings outside STEP: TARGET, TARGET 2 and DEPTH 2 read CUST (period 2 has its own)'),
    ]
    f = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', 17, index=0)
    pad, cap, H = 14, 28, W // 2
    y0, y1 = round(30 / 320 * W), round(67 / 320 * W); sh = y1 - y0
    total = pad + (len(shots) + len(after)) * (cap + H + pad) + cap + len(strips) * (cap + sh + pad)
    sheet = Image.new('RGB', (W + 2 * pad, total), (28, 28, 30)); d = ImageDraw.Draw(sheet); y = pad
    for sc, txt in shots:
        d.text((pad, y + 4), txt, font=f, fill=(215, 215, 220)); sheet.paste(shot(sc), (pad, y + cap)); y += cap + H + pad
    d.text((pad, y + 4), 'Tie / untie, on the selected 3-step period:', font=f, fill=(215, 215, 220)); y += cap
    for sc, txt in strips:
        d.text((pad, y + 4), txt, font=f, fill=(180, 180, 188)); sheet.paste(shot(sc).crop((0, y0, W, y1)), (pad, y + cap)); y += cap + sh + pad
    for sc, txt in after:
        d.text((pad, y + 4), txt, font=f, fill=(215, 215, 220)); sheet.paste(shot(sc), (pad, y + cap)); y += cap + H + pad
    sheet.save(a.out); print('saved', a.out, sheet.size)

if __name__ == '__main__':
    main()
