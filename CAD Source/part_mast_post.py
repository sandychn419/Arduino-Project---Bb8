#!/usr/bin/env python3
"""Magnet Mast Post  ->  BB8 Body/Chassis/Drive Chassis - Magnet Mast Post.stl
The post is stored in PRINT orientation (top face on the bed, peg up). Numbers in lib/magnet_mast.py:
NECK_R 8.0, PEG_D 7.9, PEG_L 13.5, FLAT 0.65 (D-flat for the deck lock screw, -x side), TOP_GAP 4.0,
TH_PITCH 0.5 / TH_RIN 1.25 / TH_ROUT 1.62 / TH_DEPTH 9.5 (modelled M3x0.5 thread for the cap bolt)."""
import cad_common as cc
import magnet_mast as mm
from drive_chassis import to_tri

def build():
    return {'Drive Chassis - Magnet Mast Post.stl': to_tri(mm.post_threaded())}

if __name__ == '__main__':
    raise SystemExit(cc.run(build, 'chassis', __doc__))
