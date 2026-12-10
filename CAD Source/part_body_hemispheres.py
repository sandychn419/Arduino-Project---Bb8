#!/usr/bin/env python3
"""Body hemispheres  ->  BB8 Body/Body Hemisphere Top - Joints.stl  and  Body Hemisphere Bottom.stl
Built from the ORIGINAL top shell in inputs/ (made by hand, no generator) plus the twist-lock joint (lib/build_v3.py):
R_OUT 114.3, WALL 8.0 (R_IN 106.3), SPIGOT 2.5, LUG_D 2.3, C_RAD 0.25, plus LUG_*/TRAVEL/DETENT in lib/build_joints.py.
This one is slow (about a minute)."""
import cad_common as cc
import build_v3

def build():
    tj, bt = build_v3.build()
    return {'Body Hemisphere Top - Joints.stl': tj, 'Body Hemisphere Bottom.stl': bt}

if __name__ == '__main__':
    raise SystemExit(cc.run(build, 'body', __doc__))
