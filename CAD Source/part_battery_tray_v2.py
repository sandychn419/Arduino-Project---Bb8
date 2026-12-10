#!/usr/bin/env python3
"""Drive Chassis - Battery Tray v2  ->  BB8 Body/Chassis/Drive Chassis - Battery Tray v2.stl   (2x 9 V PP3)
Parameters: lib/tray_bracket_v2.py  EXT = 8.0 (tray longer toward the front; env var EXT overrides) and the tray
constants in lib/drive_chassis.py (TR_A, TR_B, FLOOR, WALL_H, PP3).  Printed floor-down (flat, no supports)."""
import numpy as np
import cad_common as cc
import tray_bracket_v2 as tb
from drive_chassis import to_tri, frame_mat, t_vec, d_vec, TRAY_H0

def build():
    F = frame_mat(t_vec, np.array([0, 1.0, 0]), -d_vec, TRAY_H0 * d_vec); R = F[:, :3]; o = F[:, 3]
    inv = np.c_[R.T, -R.T @ o]                     # world -> tray-local (floor on the bed)
    t = to_tri(tb.tray_v2().transform(inv)); t.apply_translation(-t.bounds[0] * [0, 0, 1])
    return {'Drive Chassis - Battery Tray v2.stl': t}

if __name__ == '__main__':
    raise SystemExit(cc.run(build, 'chassis', __doc__))
