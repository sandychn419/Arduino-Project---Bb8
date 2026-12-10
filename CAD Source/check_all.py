#!/usr/bin/env python3
"""Rebuild EVERY part and compare with the STL files in the project (writes nothing).
    python check_all.py
Prints one line per script. 'identical' = byte-for-byte same STL. 'same shape' = volume and bounds match but the
file bytes differ by float rounding (this only happens for the Magnet Fit Test, whose text outlines come from matplotlib)."""
import os, sys, subprocess, glob
here = os.path.dirname(os.path.abspath(__file__))
bad = 0
for script in sorted(glob.glob(os.path.join(here, 'part_*.py'))):
    r = subprocess.run([sys.executable, script, '--check'], capture_output=True, text=True, cwd=here)
    out = r.stdout + r.stderr
    if r.returncode != 0 or 'Traceback' in out:
        status, bad = 'FAILED', bad + 1
    elif 'NOT byte-identical' in out:
        status = 'same shape (bytes differ by rounding)' if 'bounds equal: True' in out else 'DIFFERENT'
        bad += status == 'DIFFERENT'
    elif 'byte-identical' in out:
        status = 'identical'
    else:
        status = 'built (no existing STL to compare)'
    print('%-34s %s' % (os.path.basename(script), status))
    if status in ('FAILED', 'DIFFERENT'):
        print(out[-800:])
sys.exit(1 if bad else 0)
