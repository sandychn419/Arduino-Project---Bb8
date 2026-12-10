#!/usr/bin/env python3
"""Drive Chassis - Deck  ->  BB8 Body/Chassis/Drive Chassis - Deck.stl   (UNO R4 deck + mast socket)
Key numbers in lib/drive_chassis.py: DECK_Z0 -16, DECK_T 4, MAST_D/MAST_OD/MAST_H (mast socket), UNO_HOLES_B, SW_XY (switch)."""
import cad_common as cc
import drive_chassis as dc
from drive_chassis import to_tri

def build():
    return {'Drive Chassis - Deck.stl': to_tri(dc.deck())}

if __name__ == '__main__':
    raise SystemExit(cc.run(build, 'chassis', __doc__))
