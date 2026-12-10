#!/usr/bin/env python3
"""Drive Chassis - Base  ->  BB8 Body/Chassis/Drive Chassis - Base.stl
All chassis dimensions are at the top of lib/drive_chassis.py (R_IN 106.3, CLR 6.0, GB_W/GB_T motor gearbox,
PLATE_T 5.0, INSERT_*, HOLES = TT motor bolt pattern, CLEAR3 = 3.4 mm M3 clearance, nut-pocket sizes)."""
import cad_common as cc
import drive_chassis as dc
from drive_chassis import to_tri

def build():
    return {'Drive Chassis - Base.stl': to_tri(dc.base())}

if __name__ == '__main__':
    raise SystemExit(cc.run(build, 'chassis', __doc__))
