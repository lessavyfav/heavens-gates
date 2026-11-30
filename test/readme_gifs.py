# Heaven's Gates README GIF: a few patterns and shapes, the playhead running through each (run from heavenslfo/test)
import sys, os
sys.path.insert(0, os.getcwd())
import opfont_render as R
from PIL import Image
font = R.load_font(sys.argv[1]); out = sys.argv[2]
W = 640; S = W / 320 * 3
looks = ['pat=classic:shape=squ:depth=100', 'pat=4th:shape=saw:width=100:depth=80', 'pat=16th:shape=tri:width=0:depth=70',
         'pat=gallop:shape=sin:depth=100', 'pat=son:shape=squ:width=30:depth=100']
frames, durs = [], []
for lk in looks:
    for at in range(0, 1600, 50):
        im = R.frame(font, 'ex:%s:at=%d:g' % (lk, at), S).resize((W, W // 2), Image.LANCZOS)
        frames.append(im.quantize(colors=64, method=Image.Quantize.MEDIANCUT)); durs.append(45)
frames[0].save(out, save_all=True, append_images=frames[1:], duration=durs, loop=0, optimize=True)
print(out, len(frames), os.path.getsize(out) // 1024, 'KB')
