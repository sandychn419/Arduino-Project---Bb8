#!/usr/bin/env python3
"""TT to VEX Wheel Adapter v2 (slim)  ->  BB8 Body/Chassis/TT to VEX Wheel Adapter v2 (slim).stl
The STL holds TWO bodies: the adapter and its clamp collar (split with Split > To Objects in Bambu Studio to print one).
Numbers at the top of lib/adapter_v2.py: D_ROUND 5.78 / D_FLATS 4.03 (D-bore), D_DEPTH 9.6, FLOOR 0.8, OD 19.0,
KEY 3.05 (square key), KEY_L 28.05, CLR 3.4, SLOT_W/SLOT_T 6.2 x 3.2 (nut slot), COL_* (collar 16.5 x 10 x 7.5)."""
import cad_common as cc
import adapter_v2 as A
from drive_chassis import to_tri

def build():
    return {'TT to VEX Wheel Adapter v2 (slim).stl': cc.centre_on_bed(to_tri(A.adapter_with_collar()))}

if __name__ == '__main__':
    raise SystemExit(cc.run(build, 'chassis', __doc__))
