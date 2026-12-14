# Heaven's Gates' (the LFO's) manual page in the hundekraft manual's format (its manual.css, encoder cards, figures and key images,
# GPL-3.0 from hundekraft.github.io/op1-workshop), laid out as Heaven's Gates' page, with the page drawn by
# test/opfont_render.py.
# Run from manual/: python3 make_page.py [--font <opfont.svg>] [--pdf]
#   --font renders the screens into img/ first (needs the firmware's opfont.svg; the font itself is never copied)
#   --pdf  prints index.html to "Heaven's Gates <version> manual.pdf" with Chrome
import argparse, html, json, os, re, subprocess
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
VERSION = json.load(open(os.path.join(ROOT, 'heavenslfo', 'plugin.json')))['version']

# step editing's example (0.27): periods of 4, 3, 1, 4 and 4 steps from GALLOP, period 2 an INST SAW at 60 %
STEP_BASE = ('ex:pol=neg:tgt=vol:rate=52:shape=squ:depth=100:width=50:at=930:cbits=1191:orig=gallop:own=0/width/75:'
             'own=4/shape/saw:own=4/depth/60:own=4/target/inst0:own=4/ofs/20:own=4/t2/pitch:own=4/d2/7:own=4/p2/bi:own=8/shape/tri:'
             'own=12/shape/was:own=12/depth/80:own=12/width/30')

def key(name, alt=None): return '<img class="okey" src="keys/%s.png" alt="%s" title="%s">' % (name, alt or name, alt or name)
def chipkey(name): return '<span class="okey okey-text" title="%s">%s</span>' % (name, name)
SHIFT, T4 = chipkey('Shift'), chipkey('T4')
def enc(c, name): return '<span class="enc enc-%s">%s</span>' % (c, name)
B, G, W, O = enc('b', 'blue'), enc('g', 'green'), enc('w', 'white'), enc('o', 'orange')

def steps(p):                                          # a pattern as lit / dark cells, a gap every 4
    cells = ''.join('<i class="%s"></i>%s' % ('on' if c == 'x' else '', '<b></b>' if i % 4 == 3 and i + 1 < len(p) else '')
                    for i, c in enumerate(p))
    return '<span class="steps%s">%s</span>' % (' long' if len(p) > 16 else '', cells)

def patterns():
    """the pattern groups from MANUAL.md: [(group, [(name, steps, why)])], two-bar rows joined"""
    md = open(os.path.join(ROOT, 'MANUAL.md')).read()
    md = md[md.index('## The patterns'):]
    groups, cur = [], None
    for ln in md.splitlines():
        m = re.match(r'\*\*(.+)\*\*$', ln.strip())
        if m: cur = (m.group(1), []); groups.append(cur); continue
        if cur and ln.startswith('| ') and not ln.startswith('| Pattern') and not ln.startswith('|---'):
            c = [x.strip() for x in ln.strip('|').split('|')]
            if len(c) == 3: cur[1].append((c[0], c[1].strip('`'), c[2]))
            elif len(c) == 4: cur[1].append((c[0], c[1].strip('`') + c[2].strip('`'), c[3]))
    assert sum(len(g[1]) for g in groups) == 30, [len(g[1]) for g in groups]
    return groups

FIG = [0]
def fig(img, alt, cap):                                # numbered in page order
    FIG[0] += 1
    return ('<figure class="screen"><img src="img/%s" width="752" height="376" alt="%s"><figcaption><b>Fig. %d</b> %s'
            '</figcaption></figure>' % (img, html.escape(alt), FIG[0], cap))

def card(c, name, does, shift=None, push=None, hold=None):
    s = '<div class="enccard"><img class="knobcap" src="keys/knob-%s.png" alt=""><div><b>%s</b>' % (c, name)
    s += '<p>%s</p>' % does
    if shift: s += '<p class="shift"><b>%s + turn:</b> %s</p>' % (SHIFT, shift)
    if push: s += '<p class="push"><b>Push:</b> %s</p>' % push
    if hold: s += '<p class="push"><b>Hold:</b> %s</p>' % hold
    return s + '</div></div>'

DASH = '<span class="none">–</span>'
def table(head, rows, cls=''):
    h = '<div class="table"><table class="%s"><thead><tr>%s</tr></thead><tbody>' % (cls, ''.join('<th>%s</th>' % x for x in head))
    for r in rows: h += '<tr>%s</tr>' % ''.join('<td>%s</td>' % (c or DASH) for c in r)
    return h + '</tbody></table></div>'

def sheet(title, left, right, anchor='', cls=''):     # a landscape page: text on the left, knobs and screens on the right
    return ('<section class="sheet %s"><h4%s>%s</h4><div class="cols"><div class="l">%s</div><div class="r">%s</div></div></section>'
            % (cls, ' id="%s"' % anchor if anchor else '', title, left, right))

def glance(title, rows):                               # the quick start's map: encoders across, what each does down
    h = '<div class="glance"><h5>%s</h5><table><colgroup><col class="g0"><col><col><col><col></colgroup><thead><tr><th></th>' % title
    h += ''.join('<th>%s</th>' % e for e in (B, G, W, O)) + '</tr></thead><tbody>'
    for name, cells in rows:
        h += '<tr><th>%s</th>%s</tr>' % (name, ''.join('<td>%s</td>' % (c or DASH) for c in cells))
    return h + '</tbody></table></div>'

def quick():
    main = glance('The Main Page', [
        ('Turn', ('Pattern', 'Depth', 'Shape', 'Mode')),
        (SHIFT + ' + turn', ('Rate', 'Width', 'Rotate', 'Swing')),
        ('Push', ('Step Edit Page', '', '', 'Settings Page')),
        ('Hold', ('', 'Random depths', 'Random shapes', '')),
        (SHIFT + ' + hold', ('', 'Random widths', 'Random rotations', ''))])
    sets = glance('The Settings Page', [
        ('Turn', ('Target', 'Offset', 'Trigger', 'Pol 1')),
        (SHIFT + ' + turn', ('Target 2', 'Depth 2', 'Rate 2', 'Pol 2')),
        ('Push', ('Step Edit Page', '', '', 'Main Page')),
        ('Hold', ('Random targets', 'Random offsets', '', 'Random pol 1')),
        (SHIFT + ' + hold', ('Random targets 2', 'Random depths 2', '', 'Random pol 2'))])
    cards = [
        ('Load it', f'{SHIFT} + {T4}, pick <b class="in">hvnsg8s</b> on a synth or drum sound, and play. It gates the volume on 01 CLASS.'),
        ('Pick a rhythm', f'Turn {B} for 30 patterns, then USER 01 to USER 10. {G} sets the depth, {W} the shape, {O} the mode. {SHIFT} gives rate, width, rotate and swing: hold it, or tap it to keep it on (see <em>The Main Page</em>).'),
        ('Gate something else', f'Push {O} for the Settings Page. {B} picks the target: pitch, an engine knob, an envelope stage or an effect knob. Hold {SHIFT} there for a second target (see <em>The Settings Page</em>).'),
        ('Edit the steps', f'Push {B} for the Step Edit Page. {B} picks a step and the other knobs set its own values. {SHIFT} + {B} ties steps together. Push {B} again to close it (see <em>The Step Edit Page</em>).'),
        ('Roll the dice', 'Hold an encoder for half a second. The value spins; let go and every step gets a random value, shown as ???. Turn the knob to even them out (see <em>Get random</em>).'),
        ('Start over', f'On the Step Edit Page, turn {B} left past the first step to RESET or CLEAR, then push {B} (see <em>Tie, reset and clear</em>).')]
    lis = ''.join('<li><b>%s</b><p>%s</p></li>' % c for c in cards)
    return f"""<section class="hg-quick">
<h4 id="quick">Quick start</h4>
<ol class="qs-steps">{lis}</ol>
<div class="maps">{main}{sets}</div>
</section>"""

def page():
    FIG[0] = 0
    groups = ''
    for g, rows in patterns():
        groups += '<div class="pgroup"><h5>%s</h5><table class="pats"><colgroup><col class="c1"><col class="c2"><col class="c3"></colgroup><thead><tr><th>Pattern</th><th>Steps</th><th>Why</th></tr></thead><tbody>' % g
        for name, p, why in rows:
            groups += '<tr><td>%s</td><td>%s</td><td>%s</td></tr>' % (name, steps(p), html.escape(why).replace('&quot;', '"'))
        groups += '</tbody></table></div>'
    S = '<b>Shift</b>'                                 # Shift in running text (the key chips stay in cards and tables)
    main_page = sheet('The Main Page', f"""
<p class="lede">Heaven's Gates is an LFO that gates part of a sound to a rhythm: the volume, the pitch, an engine knob, an envelope stage or the effect. Each marked step of a pattern starts a <b>period</b>, one cycle of the gate, which lasts until the next marked step.</p>
<p class="loadline"><em>Load</em>{SHIFT} <span>+</span> {T4} <span>pick</span> <b>hvnsg8s</b> <span>on a synth or drum sound</span></p>
<p>It starts on 01 CLASS: SQU at 50 % width, gating the volume at full depth. It needs hundekraft 3.3.1 or newer.</p>
<p>Blue's push opens the Step Edit Page and orange's the Settings Page (see <em>The Settings Page</em> and <em>The Step Edit Page</em>). Holding an encoder randomizes (see <em>Get random</em>). USER 01 to USER 10, after the 30 patterns, are yours to fill (see <em>Tie, reset and clear</em>).</p>
<p><b>{S}:</b> on every page, hold it, or tap it to keep the {S} row on until you tap it again. Pushes still open the pages, and holds randomize the {S} row. Leaving the page turns it off.</p>
{fig('hvnsg8s-main.png', 'The Main Page: the title with STEPS, SETTINGS and PUSH next to it, the pattern window, and two rows of four controls with the top row boxed.', 'As it loads. STEPS lights up on the Step Edit Page, SETTINGS on the Settings Page.')}""",
        '<div class="enccards">'
        + card('b', 'Pattern', '01 to 30, then USER 01 to USER 10.', 'rate', 'Step Edit Page')
        + card('g', 'Depth', '0 to 100 %, or 0 to 24 semitones on PITCH.', 'width', None, 'random depths. ' + SHIFT + ' + hold: random widths')
        + card('w', 'Shape', 'SQU, SIN, TRI, SAW or WAS.', 'rotate', None, 'random shapes. ' + SHIFT + ' + hold: random rotations')
        + card('o', 'Mode', 'FLIP, NORM or HOLD.', 'swing', 'Settings Page')
        + '</div>', 'main')
    window = sheet('The window', """
<p>The window shows one pass of the pattern, 16 steps, on every page. Its height is the target's full range.</p>
<ul class="tight"><li><b>Dark blue</b> is the gate at 100 % depth.</li><li><b>Light blue</b> is the gate as set.</li></ul>
<p>Lower depth shrinks the light blue. Two controls on the Settings Page change it too (see <em>Target, polarity and trigger</em>): pol 1 sets which way it faces and the offset moves it up or down. With + the shape stands on the floor, with - it hangs from the top, and with +- it sits on the middle line.</p>
<p>A white dot follows the gate as it plays, with a short tail. A line under the window marks each period, and the playing step's line turns white. A small white triangle on the lines marks where rotate starts the pattern. With the KEY and SHOT triggers they follow the last note played.</p>
<p>The box marks the row the encoders turn; Shift, held or tapped on, moves it down. LFO OFF shows while the sound's LFO is off.</p>""",
        fig('hvnsg8s-ex02.png', 'A sidechain pump: 04 4TH SAW 100 % on VOLUME, - at 80 %.', 'VOLUME, - at 80 %: a pump.')
        + fig('hvnsg8s-ex04.png', 'A filter sweep: 02 16TH TRI 0 % on the green knob, + at 70 %, offset -20 %.', 'A knob, + at 70 %, offset -20 %.')
        + fig('hvnsg8s-ex05.png', 'A pitch wobble: 14 SON SIN 50 % on PITCH, +- 12 semitones at 8.9 Hz.', 'PITCH, +- 12 semitones at 8.9 Hz.'), 'window', 'figs3')
    shapes = sheet('Depth, shape and rate', f"""
<p><b>Depth</b> is how far the gate moves its target between shut and open. Pol 1, on the Settings Page, sets the direction.</p>
<p><b>Width</b> is a share of each period. On SQU it sets how long the gate stays open. On SIN and TRI it moves the peak: at 0 % the cycle falls from the top, at 100 % it rises to it. On SAW and WAS it bends the curve.</p>
<p><b>SAW</b> rises through each cycle and <b>WAS</b> falls; the page draws WAS as a mirrored SAW. At 50 % width both are straight. Lower widths make them exponential, higher ones logarithmic.</p>
<ul class="tight"><li>SAW at 100 %: a sidechain pump.</li><li>SAW at 0 %: a reverse swell.</li><li>WAS at 0 %: a pluck.</li><li>WAS at 100 %: hold, then cut.</li></ul>
<p><b>Mode:</b> NORM plays the gate as set, FLIP inverts it and HOLD keeps it open.</p>
<p><b>Rate</b> is the length of a step. Synced rates follow the tempo, from 1/32 to 2/1; at 1/16 a pattern lasts one bar. Past 2/1 come free rates, 0.05 to 80 Hz, counted in steps a second.</p>
<p><b>Rotate</b> sets where the pattern starts, in whole steps: at +4 it starts on step 5, at the white triangle. The window still shows the pattern as written, and destination 2 always starts on step 1. <b>Swing</b> delays every second step. 50 % is straight and 75 % a heavy shuffle; below 50 % the step comes early.</p>""",
        fig('hvnsg8s-main-shift.png', 'The Main Page with Shift held: the bottom row RATE, WIDTH, ROTATE, SWING is boxed.', 'Shift held: 14 SON, SIN, rotate -2, swing 58 %.')
        + fig('hvnsg8s-free.png', 'Shift held at a free rate: RATE reads 8.9 HZ.', 'A free rate: 8.9 steps a second.'), 'shapes', 'figs2')
    sets = sheet('The Settings Page', f"""
<p>Push {O} for the Settings Page; SETTINGS lights up. Push {O} again for the Main Page. The LFO page always opens on the Main Page.</p>
<p>The encoders work as on the Main Page: {B} picks from a long list, {G} sets an amount and {W} picks from a short list. Hold {S} for destination 2 (see <em>Destination 2</em>).</p>
<p>Blue's push opens the Step Edit Page here too, and holds randomize (see <em>Get random</em>).</p>
{fig('hvnsg8s-settings.png', 'The Settings Page as it loads: TARGET VOLUME, OFFSET 0 %, TRIGGER SYNC, POL 1 -.', 'As it loads.')}
{fig('hvnsg8s-settings-knob.png', 'The Settings Page with the green engine knob as the target, polarity +-, offset +20 %.', 'The green engine knob, +- at 80 %, offset +20 %.')}""",
        '<div class="enccards">'
        + card('b', 'Target', 'VOLUME, PITCH, an engine knob, an envelope stage or an effect knob.', 'target 2', 'Step Edit Page', 'random targets. ' + SHIFT + ' + hold: random targets 2')
        + card('g', 'Offset', '-100 to +100 %, or -24 to +24 semitones on PITCH.', 'depth 2', None, 'random offsets. ' + SHIFT + ' + hold: random depths 2')
        + card('w', 'Trigger', 'SYNC, KEY, MONO or SHOT.', 'rate 2')
        + card('o', 'Pol 1', '-, +- or +.', 'pol 2', 'Main Page', 'random pol 1. ' + SHIFT + ' + hold: random pol 2')
        + '</div>', 'settings', 'figsl')
    targets = sheet('Target, polarity and trigger', """
<p><b>Target</b> is what the gate moves:</p>
<ul class="tight"><li><b>VOLUME:</b> each voice's level. On drums, the whole kit.</li>
<li><b>PITCH:</b> up to two octaves either way. Synth only.</li>
<li><b>INST</b> (<b>DRUM</b> on drums) and a coloured circle: one of the sound's four engine knobs.</li>
<li><b>ENV A</b>, <b>ENV D</b>, <b>ENV S</b> or <b>ENV R:</b> an envelope stage.</li>
<li><b>FX</b> and a coloured circle: a knob of the sound's effect.</li></ul>
<p>On PITCH the depth and offset are in semitones. The knob, stage or effect knob being moved also moves on the OP-1's own synth pages.</p>
<p><b>Pol 1</b> is the polarity, the direction the gate moves the target:</p>
<ul class="tight"><li><b>-</b> pulls it down while the gate is shut: the classic volume gate.</li><li><b>+</b> pushes it up while the gate is open.</li><li><b>+-</b> swings half the depth each way.</li></ul>
<p><b>Offset</b> moves the whole gate up or down. On VOLUME only a negative offset has an effect, because the volume can't rise above the sound's level.</p>""", """
<p><b>Trigger</b> sets what starts the pattern:</p>
<ul class="tight"><li><b>SYNC</b> runs on the tempo. Playing the tape, or a MIDI START, restarts it at step 1. At a free rate it reads <b>FREE</b>.</li>
<li><b>KEY</b> gives each voice its own pattern, started by its note.</li>
<li><b>MONO</b> runs one pattern for all voices, restarted by every note.</li>
<li><b>SHOT</b> works like KEY but plays one pass, then the target returns to its setting.</li></ul>
<p>Drums and effect knobs have no voices, so KEY and MONO are the same there: every hit restarts the pattern.</p>
<p>VOLUME softens SQU's edges over 1.5 ms. On other targets SQU can click, so use a rounder shape there.</p>""", 'targets', 'text')
    d2 = sheet('Destination 2', f"""
<p>Hold {S} on the Settings Page for a second target, moved by the same gate. It starts OFF; once you pick a target, it starts at + 50 %.</p>
{table(['', 'Shift + turn'], [
    [B, 'Target 2: OFF, or any target except target 1'],
    [G, 'Depth 2: 0 to 100 %, or 0 to 24 semitones on PITCH'],
    [W, 'Rate 2: SAME, or a rate of its own'],
    [O, 'Pol 2: -, +- or +']], 'encs')}
<p><b>Rate 2</b> plays the same pattern and shape at another speed. Set the volume to 1/16 and a filter to 2/1 for a fast chop over a slow sweep, or a knob to 1/8T against 1/16 for three against four. A note or a tape start restarts both.</p>
<p>While {S} is held here, the window shows destination 2. A lilac dot follows it on every page. Rotate doesn't move destination 2, so a rotated volume gate can land off a second target.</p>""",
        fig('hvnsg8s-d2d.png', 'The Settings Page with Shift held: TARGET 2 INST with a green circle, DEPTH 2 50 %, RATE 2 SAME, POL 2 +, the window showing the green knob.', 'Shift held: target 2 is the green engine knob, + at 50 %.')
        + fig('hvnsg8s-two.png', 'The Main Page with two playhead dots, white and lilac, on 01 CLASS SIN.', 'Two dots: white for the volume, lilac for the green knob.'), 'dest2', 'figs2')
    step = sheet('The Step Edit Page', f"""
<p>Push {B} on the Main Page or the Settings Page to open the Step Edit Page and edit the pattern one period at a time. STEP shows where you are: 2 OF 5 is the second of five periods. Push {B} again to close it.</p>
<p>A period is a marked step and the steps after it, up to the next mark. In 04 4TH each period is four steps long; in 02 16TH every step is a period. The page calls them steps.</p>
<p>Each period can have its own shape, depth, width, target, offset, pol 1, target 2, depth 2 and pol 2. Mode, rotate, swing, trigger and rate 2 belong to the whole pattern and read dim.</p>
<p>Push {O} to switch between the period's Main Page values and its Settings Page values; SETTINGS lights up next to STEPS.</p>
{fig('hvnsg8s-step.png', 'The Step Edit Page: STEP 2 OF 5, the selected SAW period bright with a blue line under it, the other periods dimmed; DEPTH 60 %, SHAPE SAW; MODE, ROTATE and SWING dim.', 'Period 2 of 5: its own SAW at 60 %.')}""",
        table(['', 'Main Page values', S, 'Settings Page values', S], [
            [B, 'Period', 'Tie', 'Target', 'Target 2'],
            [G, 'Depth', 'Width', 'Offset', 'Depth 2'],
            [W, 'Shape', '', 'Period', 'Period'],
            [O, '', '', 'Pol 1', 'Pol 2']], 'encs steps-map')
        + f'<p>With the Settings Page values up, {W} picks the period, so you can set several in a row. With the Main Page values up, {S} + {B} ties steps (see <em>Tie, reset and clear</em>).</p>'
        + fig('hvnsg8s-step-set.png', 'The Step Edit Page with its Settings Page values: TARGET INST with a blue circle, OFFSET +20 % and POL 1 - lit; TRIGGER dim.', 'Settings Page values: period 2 targets the blue knob, offset +20 %.'), 'steps')
    tie = sheet('Tie, reset and clear', f"""
<p><b>Tie:</b> {S} + {B} right joins the next step onto the period. The next period loses a step, or goes if it had only one. {S} + {B} left splits off the last step as a new period with the same values. TIE shows the period's length.</p>
<p><b>Saving:</b> the first edit renames the pattern CUST after its number, so 04 4TH becomes 04 CUST. Edits belong to the pattern: every sound on 04 plays them, and they stay on the OP-1 until you edit, reset or clear them. USER 01 to USER 10 start as 16 single steps and keep their names, so they work as presets on any sound.</p>
<p>Outside the Step Edit Page, a control reads CUST when some periods have their own value, or ??? when all came from a hold (see <em>Get random</em>). Turning it gives every period the new value.</p>
<p><b>Reset and clear:</b> on the Step Edit Page, turn {B} left past the first period for RESET, then CLEAR. The window previews the result. Push {B} to apply it, or turn right to cancel.</p>
<ul class="tight"><li><b>RESET</b> restores the pattern and its name. A USER pattern goes back to 16 single steps.</li>
<li><b>CLEAR</b> makes every step a period with no values of its own and sets this sound's DEPTH and DEPTH 2 to 0. It can't be undone.</li></ul>""",
        fig('hvnsg8s-step-tie.png', 'The Step Edit Page with Shift held: TIE 3 STEPS and WIDTH 50 % lit.', 'Shift held: TIE 3 STEPS.')
        + fig('hvnsg8s-custom.png', 'The Main Page after editing steps: PATTERN 01 CUST, DEPTH, SHAPE and WIDTH read CUST.', 'Back on the Main Page: 01 CUST, and CUST for the edited controls.')
        + fig('hvnsg8s-step-clear.png', 'The Step Edit Page on CLEAR: the window shows 16 single steps, the other controls blank and dim.', 'CLEAR: 16 single steps, both depths at 0.'), 'tie', 'figs3')
    rnd = sheet('Get random', f"""
<p>Hold an encoder for half a second to give every period its own random value for that control. Hold {S} as well for the control below it. A quick push never randomizes.</p>
<p>While you hold, the value spins. Let go and it blinks twice, then reads ???. Hold again for new values, or turn the knob to give every period the same value. Edit one period by hand and ??? becomes CUST.</p>
{table(['Hold', 'Main Page', 'Settings Page'], [
    [B, '', 'Targets. ' + S + ': targets 2'],
    [G, 'Depths, up to the set depth. ' + S + ': widths, 10 to 90 %', 'Offsets, up to half the range. ' + S + ': depths 2'],
    [W, 'Shapes. ' + S + ': rotations', ''],
    [O, '', 'Pol 1. ' + S + ': pol 2']], 'holds')}
<p>Random values belong to the pattern, like edits on the Step Edit Page: every sound on that pattern plays them, and they stay when the OP-1 is off. Rotations belong to the sound, one for each pass, repeating every 8 passes, and move destination 1 only. A random target is never the period's other target.</p>""",
        fig('hvnsg8s-random.png', '01 CLASS after holds: DEPTH, SHAPE and WIDTH read ???, every cycle different.', 'After holding ' + G + ', ' + W + ' and Shift + ' + G + '.'), 'random')
    pats = f"""<section class="sheet pats"><h4 id="patterns">The patterns</h4>
<p class="patintro">A lit cell starts a period; each dark cell extends it by a step. At SQU 50 %, a two-step period plays open, shut. The classic trance gates are 01 CLASS, 03 8TH, 08 GALP, 21 L-SHT and 22 STUT. For a sixteenth offbeat, use 03 8TH with ROTATE at +1. USER 01 to USER 10 follow the 30.</p>
<div class="patcols">{groups}</div></section>"""
    good = """<section class="sheet flow"><h4 id="good">Good to know</h4><ul class="tight good">
<li>Heaven's Gates adds itself to the LFO list when the OP-1 starts. Remove the plugin and the entry goes after a restart; sounds that used it load with the tremolo LFO, switched off.</li>
<li>Some engines make their own envelope, so VOLUME may do nothing on them. Use an envelope stage or the effect instead.</li>
<li>This version replaces the Heaven's Gates effect (0.14 and earlier). Sounds that used the effect load with the stock filter effect, switched off.</li>
<li>Older sounds: REV GAL plays 01 CLASS, which now has its rhythm. The two-bar ROLL, GALROLL, RISER and DRIFT play 01 CLASS, 08 GALP, 05 HALF and 09 TREE. A CUSTOM pattern from 0.27 to 0.29 plays 01 CLASS. Sounds from HEAVENS LFO 0.1 load with the tremolo LFO.</li></ul></section>"""
    body = f"""
<h3 id="heavensgates" class="engine">Heaven's Gates</h3>
<p class="tagline">A trance gate as an LFO: a patterned gate on volume, pitch or any knob.</p>
{quick()}
{main_page}{window}{shapes}{sets}{targets}{d2}{step}{tie}{rnd}{pats}{good}
"""
    return f"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Heaven's Gates {VERSION} / Manual</title>
<link rel="stylesheet" href="css/style.css"><link rel="stylesheet" href="css/manual.css"><link rel="stylesheet" href="css/page.css">
</head><body class="manual-page">
<header><span class="wordmark">heaven&#x27;s gates <span>a plugin for hundekraft</span></span><span class="edition">ORIGINAL OP–1 · R246 · HVNSG8S {VERSION}</span></header>
<main class="manual">
<div class="manual-grid single"><article class="manual-body"><div class="eyebrow">HVNSG8S {VERSION} / MANUAL</div>{body}
<aside class="about"><p><b>Heaven&#x27;s Gates {VERSION}</b> for hundekraft 3.3.1 or newer on the original OP-1 (R246). Add <code>hvnsg8s.knl</code> under Your plugins in the hundekraft workshop, send it, and press {key('T1')} on the OP-1.</p><p>GPL-3.0-or-later with the OP-1 firmware permission. A community plugin, not part of hundekraft. This page follows the hundekraft manual&#x27;s layout (GPL-3.0). The screens are drawn from the plugin&#x27;s own screen code, with the OP-1&#x27;s font.</p></aside></article></div>
</main>
</body></html>
"""

if __name__ == '__main__':
    ap = argparse.ArgumentParser(); ap.add_argument('--font'); ap.add_argument('--pdf', action='store_true'); a = ap.parse_args()
    if a.font:
        subprocess.run(['python3', 'opfont_render.py', '--font', a.font, '--out', os.path.join(HERE, 'img'),
                        'main', 'main-shift', 'free', 'random', 'settings', 'settings-knob',
                        'ex:pat=4th:shape=saw:width=100:tgt=vol:pol=neg:depth=80:step=5:ex02',
                        'ex:pat=16th:shape=tri:width=0:tgt=inst1:pol=pos:depth=70:ofs=-20:step=5:ex04',
                        'ex:pat=son:shape=sin:width=50:tgt=pitch:pol=bi:depth=12:rate=14:step=5:ex05',
                        'ex:pat=classic:shape=sin:width=50:set=1:shift=1:tgt=vol:t2=inst1:d2=50:p2=pos:d2d',
                        'ex:pat=classic:shape=sin:width=50:tgt=vol:t2=inst1:d2=50:p2=pos:rt2=51:at=520:at2=390:two']
                       + [STEP_BASE + ':' + k for k in ('stepm=1:sel=4:step', 'stepm=1:sel=4:shift=1:step-tie', 'stepm=1:sel=4:set=1:step-set',
                                                        'stepm=1:sel=clear:step-clear', 'custom')],
                       cwd=os.path.join(ROOT, 'test'), check=True)
    open(os.path.join(HERE, 'index.html'), 'w').write(page()); print('wrote index.html')
    if a.pdf:
        out = os.path.join(HERE, "Heaven's Gates %s manual.pdf" % VERSION)
        chrome = '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'
        subprocess.run([chrome, '--headless', '--disable-gpu', '--no-pdf-header-footer', '--print-to-pdf=' + out,
                        'file://' + os.path.join(HERE, 'index.html')], check=True, capture_output=True)
        print('wrote', out)
