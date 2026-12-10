#!/usr/bin/env python3
"""Head - Plain  ->  Head/Head - Plain/Head - Plain - Base.stl  and  Head - Plain - Dome.stl
Cups copy the cap: edit POCKET / PUSH_HOLE in lib/cap_v8.py. Head-only numbers are in lib/head_plain.py:
  SKIN = 0.6   GAP = 0.6   CUP_WALL = 1.4   WALL = 0.85   BUMP_ANG / BUMP_R / BUMP_RAD (skid bumps, in lib/head.py)
The Base STL is stored upside down (seam face on the bed, bumps in the air); the Dome is stored as designed.
"""
import numpy as np
import cad_common as cc
import head_plain as hp
from drive_chassis import to_tri

RX = np.diag([1.0, -1.0, -1.0, 1.0])      # flip the base 180 deg about x: seam face goes on the bed

def build():
    base = to_tri(hp.base()); base.apply_transform(RX)
    dome = to_tri(hp.dome())
    return {'Head - Plain - Base.stl': cc.centre_on_bed(base), 'Head - Plain - Dome.stl': cc.centre_on_bed(dome)}

if __name__ == '__main__':
    raise SystemExit(cc.run(build, 'head', __doc__))
