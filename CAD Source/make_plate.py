#!/usr/bin/env python3
"""Build a Bambu Studio print plate (.3mf) with the print orientation, support blockers and settings we use.

    python make_plate.py head           # Head - Plain: base + dome            -> Head - Plain - Print Ready.3mf
    python make_plate.py cap            # Magnet Mast Cap v8 (flipped, skin on bed, push-out-hole blockers)
    python make_plate.py head-base-cap  # head BASE + cap v8 (what we reprint after a magnet-cup change)
    python make_plate.py adapter        # TT to VEX Wheel Adapter v2 (slim), two copies
    python make_plate.py fit-test       # Magnet Fit Test coupon
    python make_plate.py --stl "BB8 Body/Chassis/Drive Chassis - Deck.stl" ...   # any STL(s), generic settings

Default output folder is ~/Downloads (the project rule: print plates go to Downloads). Use --out DIR to change it.
The plate is built from the generator scripts (not from the STL files), so run it after editing a part.
Chassis plates (Base/Deck/Tray/Bracket/Post/Driver) are NOT preset here: import their STLs in Bambu Studio with the
settings in the README / AGENTS.md table (or use --stl for a plain plate without support blockers).
"""
import os, sys, json, zipfile, argparse
import numpy as np, trimesh
import cad_common as cc
import plate_writer as pw
import head_plain as hp
import head as hd
import cap_v8 as C8
import adapter_v2 as A
import fit_test as ft
from drive_chassis import to_tri, m3, box

PROJECT_TITLE_IN_TEMPLATE = b'BB-8 Drive Chassis v3 (bolt + nut)'   # text inside the template that we rename
RX = np.diag([1.0, -1.0, -1.0, 1.0])                                  # 180 deg flip about x
I4 = np.eye(4)


def oriented(mesh, M):
    """mesh -> trimesh moved by M, centred on x/y, lowest point on the bed (z=0). Returns (trimesh, centre)."""
    t = to_tri(mesh); t.apply_transform(M)
    lo, hi = t.bounds
    c = np.array([(lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, lo[2]])
    t.vertices -= c
    return t, c


# ---------------- per-object Bambu settings (same as the Print Ready files we printed) ----------------
BASE_SET = [('enable_support', '0'), ('wall_loops', '3'), ('sparse_infill_density', '15%'), ('sparse_infill_pattern', 'gyroid'),
            ('top_shell_layers', '4'), ('bottom_shell_layers', '4'), ('brim_type', 'outer_only'), ('brim_width', '4'),
            ('wall_generator', 'arachne'), ('seam_position', 'back')]
DOME_SET = [('enable_support', '1'), ('support_type', 'tree(auto)'), ('support_on_build_plate_only', '1'), ('support_style', 'tree_organic'),
            ('wall_loops', '3'), ('sparse_infill_density', '15%'), ('sparse_infill_pattern', 'gyroid'), ('top_shell_layers', '4'),
            ('bottom_shell_layers', '4'), ('brim_type', 'outer_only'), ('brim_width', '4'), ('wall_generator', 'arachne'), ('seam_position', 'back')]
CAP_SET = [('enable_support', '1'), ('support_type', 'tree(auto)'), ('support_style', 'tree_organic'), ('support_on_build_plate_only', '1'),
           ('wall_loops', '3'), ('sparse_infill_density', '25%'), ('sparse_infill_pattern', 'gyroid'), ('brim_type', 'outer_only'), ('brim_width', '8')]
ADAPTER_SET = [('wall_loops', '5'), ('sparse_infill_density', '40%'), ('enable_support', '0'), ('brim_type', 'no_brim')]
FIT_SET = [('enable_support', '0'), ('wall_loops', '2'), ('wall_generator', 'arachne'), ('sparse_infill_density', '15%'), ('sparse_infill_pattern', 'gyroid'),
           ('top_shell_layers', '3'), ('bottom_shell_layers', '4'), ('brim_type', 'outer_only'), ('brim_width', '3'), ('seam_position', 'back')]
GENERIC_SET = [('enable_support', '1'), ('support_type', 'tree(auto)'), ('wall_loops', '3'), ('sparse_infill_density', '15%'),
               ('sparse_infill_pattern', 'gyroid'), ('brim_type', 'outer_only'), ('brim_width', '4')]

# project-wide settings (the plate's "Process" tab): common part + overrides per preset
COMMON = dict(layer_height='0.2', initial_layer_print_height='0.2', sparse_infill_pattern='gyroid', support_on_build_plate_only='1',
              support_threshold_angle='35', support_top_z_distance='0.2', wall_generator='arachne', seam_position='back',
              bridge_no_support='1', curr_bed_type='Textured PEI Plate')
PROJ_HEAD = dict(COMMON, wall_loops='3', sparse_infill_density='15%', enable_support='1', support_type='tree(auto)',
                 support_style='tree_organic', top_shell_layers='4', bottom_shell_layers='4', brim_type='outer_only', brim_width='4')
PROJ_CAP = dict(PROJ_HEAD, sparse_infill_density='25%', brim_width='8')
PROJ_ADAPTER = dict(layer_height='0.2', initial_layer_print_height='0.2', wall_loops='5', sparse_infill_density='40%', sparse_infill_pattern='gyroid',
                    top_shell_layers='5', bottom_shell_layers='4', enable_support='0', brim_type='no_brim', curr_bed_type='Textured PEI Plate')
PROJ_FIT = dict(layer_height='0.2', initial_layer_print_height='0.2', wall_loops='2', wall_generator='arachne', sparse_infill_density='15%',
                sparse_infill_pattern='gyroid', top_shell_layers='3', bottom_shell_layers='4', enable_support='0', brim_type='outer_only',
                brim_width='3', seam_position='back', curr_bed_type='Textured PEI Plate')


# ---------------- the parts, in PRINT orientation, with their support blockers ----------------
def head_base():
    t, _ = oriented(hp.base(), RX)
    return t


def head_dome():
    t, c = oriented(hp.dome(), I4)
    blk = []
    for k, (x, y) in enumerate(hd.BOLT_XY):         # keep supports out of the 3 lug nut slots
        b = to_tri(box((x - 9, y - 9, hd.Z_SEAM - 1), (x + 9, y + 9, hd.Z_SEAM + 14)))
        b.vertices -= c
        blk.append((f'blk lug nut slot {k + 1}', b))
    return t, blk


def cap_flipped():
    """Cap printed SKIN DOWN (cups + sleeve open UP), blockers in the 3 mm push-out holes and the bolt bore."""
    t, c = oriented(C8.cap8(), RX)
    zb = C8.mm.Z_NECK - C8.DROP
    hblk = max(m[4] for m in C8.MAGS8) + 4.0 - (zb - 1)
    blk = []
    hole_r = C8.PUSH_HOLE / 2 + 0.5
    for x, y, d, h, zt in C8.MAGS8:
        b = to_tri(m3.Manifold.cylinder(hblk, hole_r, hole_r, 48).translate((x, y, zb - 1)))
        b.apply_transform(RX); b.vertices -= c
        blk.append((f'blk magnet push-out {len(blk) + 1}', b))
    b = to_tri(m3.Manifold.cylinder(hblk, 3.2 + 0.5, 3.2 + 0.5, 64).translate((0, 0, zb - 1)))
    b.apply_transform(RX); b.vertices -= c
    blk.append(('blk bolt + counterbore', b))
    return t, blk


def adapter():
    return cc.centre_on_bed(to_tri(A.adapter_with_collar()))


def fit_coupon():
    solid, _ = ft.coupon()
    return cc.centre_on_bed(to_tri(solid))


def P(x, y):
    return np.array([float(x), float(y), 0.0])


def preset(name):
    """-> (file name, plate title, objects dict, per-object names, per-object settings, project settings)"""
    if name == 'head':
        dome, blk = head_dome()
        res = {'HBase': dict(mesh=head_base(), blk=[], place=P(68, 80)), 'HDome': dict(mesh=dome, blk=blk, place=P(184, 172))}
        return ('Head - Plain - Print Ready.3mf', 'BB-8 Head - Plain (base + dome)', res,
                {'HBase': 'Head - Plain - Base.stl', 'HDome': 'Head - Plain - Dome.stl'}, {'HBase': BASE_SET, 'HDome': DOME_SET}, PROJ_HEAD)
    if name == 'cap':
        cap, blk = cap_flipped()
        res = {'MCap8': dict(mesh=cap, blk=blk, place=P(128, 128))}
        return ('Mast Cap v8 - Print Ready.3mf', 'BB-8 Magnet Mast Cap v8 (4 mm lower)', res,
                {'MCap8': 'Magnet Mast Cap v8.stl'}, {'MCap8': CAP_SET}, PROJ_CAP)
    if name == 'head-base-cap':
        cap, blk = cap_flipped()
        res = {'HBase': dict(mesh=head_base(), blk=[], place=P(80, 128)), 'MCap8': dict(mesh=cap, blk=blk, place=P(200, 128))}
        return ('BB-8 Plain Head + Mast Cap v8 - Print Ready.3mf', 'BB-8 Plain Head Base + Mast Cap v8', res,
                {'HBase': 'Head - Plain - Base.stl', 'MCap8': 'Magnet Mast Cap v8.stl'}, {'HBase': BASE_SET, 'MCap8': CAP_SET}, PROJ_HEAD)
    if name == 'adapter':
        a = adapter()
        res = {'VA1': dict(mesh=a, blk=[], place=P(113, 128)), 'VA2': dict(mesh=a.copy(), blk=[], place=P(143, 128))}
        n = 'TT to VEX Wheel Adapter v2 (slim).stl'
        return ('TT to VEX Wheel Adapter v2 - Print Ready (x2).3mf', 'BB-8 TT to VEX wheel adapter v2 x2 (1/8 in key + clamp collars)', res,
                {'VA1': n, 'VA2': n}, {'VA1': ADAPTER_SET, 'VA2': ADAPTER_SET}, PROJ_ADAPTER)
    if name == 'fit-test':
        res = {'Fit': dict(mesh=fit_coupon(), blk=[], place=P(128, 128))}
        return ('Magnet Fit Test - Print Ready.3mf', 'BB-8 Magnet Cup Fit Test', res,
                {'Fit': 'Magnet Fit Test.stl'}, {'Fit': FIT_SET}, PROJ_FIT)
    raise SystemExit('unknown preset ' + name)


def generic(paths):
    res, names, sets = {}, {}, {}
    meshes = [(p, trimesh.load(p, process=False)) for p in paths]
    total = sum(t.extents[0] for _, t in meshes) + 10 * (len(meshes) - 1)     # parts side by side, 10 mm apart
    x = 128 - total / 2
    for i, (p, t) in enumerate(meshes):
        k = f'S{i + 1}'
        t.vertices -= [(t.bounds[0][0] + t.bounds[1][0]) / 2, (t.bounds[0][1] + t.bounds[1][1]) / 2, t.bounds[0][2]]
        res[k] = dict(mesh=t, blk=[], place=P(x + t.extents[0] / 2, 128))
        x += t.extents[0] + 10
        names[k] = os.path.basename(p); sets[k] = GENERIC_SET
    return ('Custom - Print Ready.3mf', 'BB-8 custom plate', res, names, sets, dict(PROJ_HEAD))


def write_plate(spec, outdir):
    fname, title, res, names, sets, proj = spec
    pw.NAMES.update(names); pw.SETTINGS.update(sets)
    dst = os.path.join(outdir, fname)
    raw = dst + '.tmp'
    pw.write(res, raw)
    s = json.load(open(os.path.join(pw.TEMPLATE, 'Metadata', 'project_settings.config')))
    s.update(proj)
    with zipfile.ZipFile(raw) as zi, zipfile.ZipFile(dst, 'w', zipfile.ZIP_DEFLATED) as zo:
        for it in zi.infolist():
            data = zi.read(it.filename)
            if it.filename == 'Metadata/project_settings.config':
                data = json.dumps(s, indent=4).encode()
            if it.filename in ('3D/3dmodel.model', 'Metadata/model_settings.config'):
                data = data.replace(PROJECT_TITLE_IN_TEMPLATE, title.encode())
            zo.writestr(it.filename, data)
    os.remove(raw)
    print('wrote', dst)
    for k, d in res.items():
        b = d['mesh'].bounds + d['place']
        print('  %-6s x %.1f..%.1f  y %.1f..%.1f  height %.1f mm   blockers: %d' % (k, b[0, 0], b[1, 0], b[0, 1], b[1, 1], b[1, 2], len(d['blk'])))
    return dst


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('preset', nargs='?', choices=['head', 'cap', 'head-base-cap', 'adapter', 'fit-test'])
    ap.add_argument('--stl', nargs='+', metavar='FILE', help='make a generic plate from these STL files (paths relative to the project root are fine)')
    ap.add_argument('--out', default=cc.DOWNLOADS, help='output folder (default: ~/Downloads)')
    a = ap.parse_args()
    if a.stl:
        spec = generic([p if os.path.isabs(p) or os.path.exists(p) else os.path.join(cc.ROOT, p) for p in a.stl])
    elif a.preset:
        spec = preset(a.preset)
    else:
        ap.error('give a preset name or --stl FILE')
    write_plate(spec, a.out)
