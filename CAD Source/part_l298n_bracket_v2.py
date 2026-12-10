#!/usr/bin/env python3
"""Drive Chassis - L298N Bracket v2  ->  BB8 Body/Chassis/Drive Chassis - L298N Bracket v2.stl
Parameters: lib/tray_bracket_v2.py  SHIFT = 6.0 (board moves away from the tower wall; env var SHIFT overrides);
L298_S (36.6 mm square board holes), BRK_T / BRK_Z0 in lib/drive_chassis.py. Printed shelf-down, flange up."""
import cad_common as cc
import tray_bracket_v2 as tb
from drive_chassis import to_tri

def build():
    t = to_tri(tb.l298_bracket_v2()); t.apply_translation([0, 0, -t.bounds[0][2]])
    return {'Drive Chassis - L298N Bracket v2.stl': t}

if __name__ == '__main__':
    raise SystemExit(cc.run(build, 'chassis', __doc__))
