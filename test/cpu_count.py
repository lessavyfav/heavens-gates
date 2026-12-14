"""cpu_count's output (addresses, calls per block) named from the binary's symbols: python3 cpu_count.py ./cpu_count <scene>"""
import subprocess, sys
exe = sys.argv[1]
out = subprocess.run([exe] + sys.argv[2:], capture_output=True, text=True, check=True).stdout.split('\n')
syms = {}
for line in subprocess.run(['nm', exe], capture_output=True, text=True, check=True).stdout.split('\n'):
    p = line.split()
    if len(p) == 3: syms[int(p[0], 16)] = p[2].lstrip('_')
main_rt = int(out[0].split()[1], 16)
slide = main_rt - [a for a, n in syms.items() if n == 'main'][0]
rows = []
for line in out[1:]:
    if not line: continue
    a, n = line.split(); a = int(a, 16) - slide
    rows.append((float(n), syms.get(a, hex(a))))
for n, s in sorted(rows, reverse=True): print('%10.2f  %s' % (n, s))
