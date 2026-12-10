#!/usr/bin/env python3
"""Magnet Fit Test (3-magnet stack)  ->  BB8 Body/Chassis/Magnet Fit Test.stl
Five cups, bores BORES = (10.5, 10.6, 10.7, 10.8, 10.9); depth/ribs/chamfer copy the Mast Cap v8 cups. See lib/fit_test.py
(HOLE 5.0 push-out, FLOOR 0.8, WALL 0.9, PITCH 15.8)."""
import cad_common as cc
import fit_test as ft
from drive_chassis import to_tri

def build():
    solid, xs = ft.coupon()
    t = to_tri(solid)
    ft.report(t, xs)
    return {'Magnet Fit Test.stl': cc.centre_on_bed(t)}

if __name__ == '__main__':
    raise SystemExit(cc.run(build, 'chassis', __doc__))
