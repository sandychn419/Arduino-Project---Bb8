#!/usr/bin/env python3
"""Magnet Mast Cap v8  ->  BB8 Body/Chassis/Magnet Mast Cap v8.stl
Edit the cup / hole numbers in lib/cap_v8.py:
  POCKET = 10.70 (cup bore)   RIB_ACROSS = 10.40   CHAMFER = 0.40   PUSH_HOLE = 3.00   PCD = 37.0   DROP = 4.0
The STL is stored in the design pose (sleeve down, cups open DOWNWARD). The Print Ready 3mf flips it so the cups
open UPWARD (no supports in the holes): see make_plate.py cap.
"""
import cad_common as cc
import cap_v8 as C8
from drive_chassis import to_tri

def build():
    return {'Magnet Mast Cap v8.stl': cc.centre_on_bed(to_tri(C8.cap8()))}

if __name__ == '__main__':
    raise SystemExit(cc.run(build, 'chassis', __doc__))
