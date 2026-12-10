"""Shared helpers for the CAD Source scripts (paths, STL writing, checking).

Every part script does:   from cad_common import run
and ends with:            run(build, folder='chassis', description='...')

Project root = the folder that CONTAINS "CAD Source/" (Arduino Project - Bb8). Nothing here uses absolute paths.
Default action: build the part and OVERWRITE the existing STL in its project folder (the project rule is
"edit files in place"). Use --check to build without writing, or --out DIR to write somewhere else.
"""
import os, sys, hashlib, argparse, tempfile
import numpy as np, trimesh

HERE = os.path.dirname(os.path.abspath(__file__))          # .../CAD Source
LIB = os.path.join(HERE, 'lib')
if LIB not in sys.path:
    sys.path.insert(0, LIB)
ROOT = os.path.dirname(HERE)                                # .../Arduino Project - Bb8
FOLDERS = {                                                 # where each part's STL lives
    'chassis': os.path.join(ROOT, 'BB8 Body', 'Chassis'),
    'body':    os.path.join(ROOT, 'BB8 Body'),
    'head':    os.path.join(ROOT, 'Head', 'Head - Plain'),
}
DOWNLOADS = os.path.join(os.path.expanduser('~'), 'Downloads')   # print plates (.3mf) go here


def md5(path):
    with open(path, 'rb') as f:
        return hashlib.md5(f.read()).hexdigest()


def centre_on_bed(t):
    """Centre x/y on 0 and put the lowest point on z = 0 (how the print-oriented STLs are stored)."""
    lo, hi = t.bounds
    t.vertices -= [(lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, lo[2]]
    return t


def describe(t):
    return 'watertight=%s  volume=%.3f cm3  extents=%s mm' % (t.is_watertight, t.volume / 1000, np.round(t.extents, 3).tolist())


def run(build, folder, description, argv=None):
    """build() -> {file name: trimesh}.  Writes (default), checks (--check) or writes elsewhere (--out)."""
    ap = argparse.ArgumentParser(description=description)
    ap.add_argument('--check', action='store_true', help='build only; compare with the existing STL; write nothing')
    ap.add_argument('--out', metavar='DIR', help='write the STL(s) into DIR instead of the project folder')
    a = ap.parse_args(argv)
    meshes = build()
    ok = True
    for name, t in meshes.items():
        print(f'[{name}] {describe(t)}')
        existing = os.path.join(FOLDERS[folder], name)
        if a.check or a.out is None:
            if os.path.exists(existing):
                old = trimesh.load(existing, process=False)
                same_box = np.allclose(old.bounds, t.bounds, atol=1e-3)
                dv = (t.volume - old.volume) / 1000
                print(f'   existing file: volume {old.volume/1000:.3f} cm3 (new - old = {dv:+.6f} cm3), bounds equal: {same_box}')
        if a.check:
            tmp = os.path.join(tempfile.mkdtemp(), name); t.export(tmp)
            if os.path.exists(existing):
                same = md5(tmp) == md5(existing)
                print('   byte-identical to the existing STL' if same else '   NOT byte-identical (see volume / bounds above)')
                ok = ok and same
            continue
        dest_dir = a.out or FOLDERS[folder]
        os.makedirs(dest_dir, exist_ok=True)
        dest = os.path.join(dest_dir, name)
        t.export(dest)
        print(f'   wrote {dest}  md5 {md5(dest)}')
    return 0
