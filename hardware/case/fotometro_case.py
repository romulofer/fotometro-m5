# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Rômulo Fernandes Evangelista — Fotômetro M5
"""Parametric 3D-print parts for the Fotometro M5 (FreeCAD 1.x, headless).

Parts:
  * suporte-sapata: cold-shoe holder for the M5StickC Plus in landscape.
  * domo-gy302-<w>: clip-on diffuser dome for a GY-302 (BH1750) module.

Run:
  flatpak run --command=freecadcmd org.freecad.FreeCAD -c \
      "CASE_DIR='/path/to/hardware/case'; exec(open(CASE_DIR + '/fotometro_case.py').read())"

Outputs go to CASE_DIR/stl, CASE_DIR/3mf and CASE_DIR/step. All sizes in mm.
"""
import os

import FreeCAD
import Mesh
import MeshPart
import Part

V = FreeCAD.Vector
CASE_DIR = globals().get("CASE_DIR") or os.path.dirname(os.path.abspath(__file__))

# --- M5StickC Plus body (official structure model: 48.0 x 24.0 x 13.5) -------
STICK_L = 48.0          # long axis (HAT end to USB end)
STICK_W = 24.0          # width (side with button B to side with power button)
STICK_T = 13.5          # thickness (back to screen)
FIT = 0.25              # clearance per side around the Stick

# Side buttons, distance from the centre of the Stick along the long axis.
# Button B sits towards the HAT end, the power button towards the USB end.
# The holder can take the Stick either way round, so it opens windows at
# both distances on both long sides.
BUTTON_SPANS = ((9.0, 12.5), (14.5, 18.5))
BUTTON_MARGIN = 2.0

# --- Holder -------------------------------------------------------------------
BACK_T = 2.0            # wall behind the Stick's back (faces the scene)
FLOOR_T = 2.5           # wall under the lower long side
TOP_T = 2.0             # wall over the upper long side
LIP_T = 1.6             # lips over the screen-side edges
LIP_IN = 1.6            # how far the lips reach over the front face
LIP_CHAMFER = 0.8       # 45 deg chamfer under the lip (matches the body radius)
LIFT = 12.0             # gap between shoe rails and the floor (finger room for the lower button)

# --- Cold-shoe foot (ISO 518 style; check against your camera) ---------------
FOOT_W = 17.8           # across the shoe (nominal 18)
FOOT_L = 17.0           # along the slide direction
FOOT_T = 1.9            # thickness under the rails (nominal 2)
FOOT_CHAMFER = 0.6      # lead-in on the slide ends
NECK_W = 11.0           # stem between the rails
NECK_H = 1.4            # stem height up to the column
COLUMN_W = 12.0         # column under the floor, across the shoe

# --- Dome for the GY-302 --------------------------------------------------------
GY_L = 18.5             # module length (header edge to far edge)
GY_WIDTHS = (13.9, 13.5)  # module widths seen from different sellers
GY_PCB = 1.6
GY_FIT_W = 0.15         # snug fit across the module (it holds the dome)
GY_FIT_L = 0.2
PIN_CLEAR = 2.6         # keep plate and dome clear of the header pin tails
PARTS_CLEAR = 1.3       # room for the parts on top of the module
PLATE_T = 1.2
SOCK_WALL = 1.2
DOME_R = 7.5            # outer radius
DOME_WALL = 0.7         # 0.6-0.8 mm diffuses well in white PLA/PETG
DOME_Y = 10.5           # dome centre, from the module's header edge


def box(x0, x1, y0, y1, z0, z1):
    return Part.makeBox(x1 - x0, y1 - y0, z1 - z0, V(x0, y0, z0))


def prism_x(points_yz, x0, x1):
    """Extrude a polygon given in the (y, z) plane along x from x0 to x1."""
    pts = [V(x0, y, z) for y, z in points_yz]
    face = Part.Face(Part.makePolygon(pts + [pts[0]]))
    return face.extrude(V(x1 - x0, 0, 0))


def prism_y(points_xz, y0, y1):
    """Extrude a polygon given in the (x, z) plane along y from y0 to y1."""
    pts = [V(x, y0, z) for x, z in points_xz]
    face = Part.Face(Part.makePolygon(pts + [pts[0]]))
    return face.extrude(V(0, y1 - y0, 0))


def fuse_all(shapes):
    out = shapes[0]
    for s in shapes[1:]:
        out = out.fuse(s)
    return out.removeSplitter()


def holder(print_pose=True):
    """Stand frame: x = Stick long axis, y = towards the screen, z = up.

    The cavity is y 0..cav_t (Stick back at y = 0 faces the scene), the foot
    is under z = 0. Print lying on the back wall (y = -BACK_T on the bed).
    """
    hl = STICK_L / 2 + FIT
    cav_t = STICK_T + 2 * FIT
    cav_w = STICK_W + 2 * FIT
    z0 = NECK_H + LIFT + FLOOR_T     # cavity floor
    z1 = z0 + cav_w                  # cavity ceiling
    y_front = cav_t + LIP_T

    parts = [box(-hl, hl, -BACK_T, 0, z0 - FLOOR_T, z1 + TOP_T)]  # back wall

    # Floor and top segments, with windows for the side buttons.
    w_lo = BUTTON_SPANS[0][0] - BUTTON_MARGIN
    w_hi = BUTTON_SPANS[-1][1] + BUTTON_MARGIN
    for xa, xb in ((-hl, -w_hi), (-w_lo, w_lo), (w_hi, hl)):
        parts.append(box(xa, xb, -BACK_T, y_front, z0 - FLOOR_T, z0))
        parts.append(box(xa, xb, -BACK_T, y_front, z1, z1 + TOP_T))
        c = LIP_CHAMFER
        lower_lip = [(cav_t - c, z0), (y_front, z0), (y_front, z0 + LIP_IN),
                     (cav_t, z0 + LIP_IN), (cav_t, z0 + c)]
        upper_lip = [(cav_t - c, z1), (y_front, z1), (y_front, z1 - LIP_IN),
                     (cav_t, z1 - LIP_IN), (cav_t, z1 - c)]
        parts.append(prism_x(lower_lip, xa, xb))
        parts.append(prism_x(upper_lip, xa, xb))

    # Column, stem and foot under the Stick's depth. The foot starts flush with
    # the back wall so the whole part sits on the bed when printed.
    fy0, fy1 = -BACK_T, -BACK_T + FOOT_L
    col_y0 = min(fy0, -BACK_T)
    parts.append(box(-COLUMN_W / 2, COLUMN_W / 2, col_y0, max(fy1, y_front),
                     NECK_H, z0 - FLOOR_T + 0.01))
    parts.append(box(-NECK_W / 2, NECK_W / 2, fy0, fy1, -0.01, NECK_H + 0.01))
    c = FOOT_CHAMFER
    foot_xz = [(-FOOT_W / 2, -FOOT_T), (FOOT_W / 2, -FOOT_T), (FOOT_W / 2, 0), (-FOOT_W / 2, 0)]
    foot = prism_y(foot_xz, fy0, fy1)
    # Lead-in chamfers on both slide ends, top and bottom.
    for y_end, sgn in ((fy0, 1), (fy1, -1)):
        for z_face, zs in ((-FOOT_T, 1), (0, -1)):
            cut = prism_x([(y_end, z_face), (y_end + sgn * c, z_face), (y_end, z_face + zs * c)],
                          -FOOT_W, FOOT_W)
            foot = foot.cut(cut)
    parts.append(foot)
    shape = fuse_all(parts)
    if not print_pose:
        return shape
    # Put the print face (back wall) on z = 0 for slicers: rotate so -y is down.
    shape.rotate(V(0, 0, 0), V(1, 0, 0), 90)
    bb = shape.BoundBox
    shape.translate(V(-bb.XMin, -bb.YMin, -bb.ZMin))
    return shape


def dome(width):
    """Clip-on dome: z = 0 is the module's top (sensor side), y = 0 its header edge.

    Three walls grip the module edges; the header end stays open for the pins
    or wires. Print dome up, open side on the bed, in white, 100 % infill.
    """
    hw = (width + 2 * GY_FIT_W) / 2
    y_end = GY_L + GY_FIT_L
    z_plate = PARTS_CLEAR
    z_top = z_plate + PLATE_T
    ow = hw + SOCK_WALL
    oy = y_end + SOCK_WALL
    outer = box(-ow, ow, 0, oy, -GY_PCB, z_top)
    pocket = box(-hw, hw, -1, y_end, -GY_PCB - 1, z_plate)
    pin_gap = box(-ow - 1, ow + 1, -1, PIN_CLEAR, -GY_PCB - 1, z_top + 1)
    sock = outer.cut(pocket).cut(pin_gap)
    centre = V(0, DOME_Y, z_plate)
    shell = Part.makeSphere(DOME_R, centre)
    inner = Part.makeSphere(DOME_R - DOME_WALL, centre)
    below = box(-50, 50, -50, 50, -50, z_plate)
    shell = shell.cut(below)
    shape = sock.fuse(shell).cut(inner).removeSplitter()
    bb = shape.BoundBox
    shape.translate(V(-bb.XMin - bb.XLength / 2, -bb.YMin - bb.YLength / 2, -bb.ZMin))
    return shape


def export(shape, name):
    for sub in ("stl", "3mf", "step"):
        os.makedirs(os.path.join(CASE_DIR, sub), exist_ok=True)
    mesh = MeshPart.meshFromShape(Shape=shape, LinearDeflection=0.02,
                                  AngularDeflection=0.15, Relative=False)
    mesh.write(os.path.join(CASE_DIR, "stl", name + ".stl"))
    mesh.write(os.path.join(CASE_DIR, "3mf", name + ".3mf"))
    shape.exportStep(os.path.join(CASE_DIR, "step", name + ".step"))
    bb = shape.BoundBox
    print("%-22s %5.1f x %5.1f x %5.1f mm  %6.2f cm3  valid=%s  facets=%d" % (
        name, bb.XLength, bb.YLength, bb.ZLength, shape.Volume / 1000,
        shape.isValid(), mesh.CountFacets))


if not globals().get("CASE_NO_EXPORT"):
    export(holder(), "suporte-sapata")
    for w in GY_WIDTHS:
        export(dome(w), "domo-gy302-%s" % ("%.1f" % w).replace(".", "_"))
