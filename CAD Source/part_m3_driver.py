#!/usr/bin/env python3
"""M3 Driver  ->  BB8 Body/Chassis/M3 Driver.stl   (printed 2.5 mm hex screwdriver, T-handle)
Numbers at the top of lib/m3_driver.py: TIP_AF 2.45, TIP_L 7.0, NECK_D 5.5, NECK_L 32, SHAFT_D 10, T_LEN 90, KEY_AF 2.70.
Print: lying on its side, 100 % infill, 5 walls."""
import cad_common as cc
import m3_driver as md
from drive_chassis import to_tri

def build():
    man, shaft_end = md.driver()
    t = to_tri(man)
    t.vertices[:, 2] -= t.bounds[0][2]            # sit exactly on z = 0
    assert t.is_watertight and t.is_volume, 'driver mesh is not solid'
    return {'M3 Driver.stl': t}

if __name__ == '__main__':
    raise SystemExit(cc.run(build, 'chassis', __doc__))
