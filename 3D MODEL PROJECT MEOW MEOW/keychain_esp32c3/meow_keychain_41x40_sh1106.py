from build123d import *

# ==============================================================================
# Keychain Enclosure - Exact Spec: 41.8 x 40.3 x 24.1 mm (49.5 mm with ring)
# PLA, 0.20 mm layer height | Parts: Badan Casing + Plate Dudukan OLED
# Fits: ESP32-C3 SuperMini, OLED 1.3" SH1106 I2C, TTP223, TP4056 USB-C,
#       Slide Switch SS12D00, LiPo 802535 (35x25x8mm), optional MPU-6050
# Screws: 4x M2.5x5mm (OLED -> Plate), 2x M2x6mm flat-head (Plate -> Casing)
# Ultra-slim flush front rim (NO thick bezel over screen)
# ==============================================================================

BODY_W = 41.8       # X
BODY_H = 40.3       # Y (without ring)
BODY_D = 24.1       # Z
TOTAL_H_WITH_RING = 49.5  # Y total including top ring (+9.2 mm above BODY_H)
WALL_T = 1.6        # 4 perimeters at 0.4mm nozzle, 0.20mm layer
CORNER_R = 4.0

CAV_W = BODY_W - 2 * WALL_T   # 38.6 mm
CAV_H = BODY_H - 2 * WALL_T   # 37.1 mm

# Ultra-slim front rim (NO thick bezel: just 1.0 mm lip at front Z=23.1..24.1)
FRONT_LIP_D = 1.0
FRONT_OPEN_W = 35.8   # Clear opening for 1.3" SH1106 (35.4 x 33.5 mm PCB)
FRONT_OPEN_H = 34.3

# Keychain ring at top (+Y): Y_max must reach +BODY_H/2 + 9.2 = +29.35 mm
RING_EXT = TOTAL_H_WITH_RING - BODY_H  # 9.2 mm
RING_OD = 11.0
RING_ID = 5.2
RING_T = 4.0
# Center Y of ring so top of ring = BODY_H/2 + RING_EXT
RING_CY = BODY_H / 2 + RING_EXT - RING_OD / 2  # 20.15 + 9.2 - 5.5 = 23.85 mm

# OLED Plate (sits inside cavity at Z = PLATE_Z .. PLATE_Z + PLATE_T)
PLATE_T = 2.0
PLATE_Z = BODY_D - FRONT_LIP_D - 5.0 - PLATE_T  # leaves 5.0mm front recess for OLED glass+PCB
PLATE_W = CAV_W - 0.5   # 38.1 mm
PLATE_H = CAV_H - 0.5   # 36.6 mm

# 4x M2.5 x 5mm holes for OLED 1.3" SH1106 (30.5 x 29.0 mm pattern)
OLED_HOLE_DX = 30.5 / 2
OLED_HOLE_DY = 29.0 / 2
M25_PILOT_D = 2.1

# 2x M2 x 6mm flat-head (countersunk) screws for Plate -> Casing (left & right)
PLATE_M2_X = CAV_W / 2 - 2.2   # ±17.1 mm
M2_CLEAR_D = 2.3
M2_CSK_TOP_D = 4.0
M2_PILOT_D = 1.7

# Cutouts
USBC_CUT_W = 9.6    # TP4056 USB-C on bottom wall (-Y)
USBC_CUT_H = 4.2
SW_CUT_W = 9.0      # SS12D00 slide switch on right wall (+X)
SW_CUT_H = 4.2
TOUCH_W = 15.5      # TTP223 pocket on top inner wall (+Y), wall thinned to 0.8mm
TOUCH_H = 11.5

# ------------------------------------------------------------------------------
# 1. BADAN CASING (Body_41x40)
# ------------------------------------------------------------------------------
with BuildPart() as body_bp:
    # Main outer body (41.8 x 40.3 x 24.1 mm)
    with BuildSketch(Plane.XY):
        RectangleRounded(BODY_W, BODY_H, CORNER_R)
    extrude(amount=BODY_D)

    # Top keychain ring (total Y = 49.5 mm)
    with BuildSketch(Plane.XY.offset(BODY_D / 2 - RING_T / 2)):
        with Locations((0.0, RING_CY)):
            Circle(RING_OD / 2)
            Circle(RING_ID / 2, mode=Mode.SUBTRACT)
        # Neck connecting ring to body top
        with Locations((0.0, BODY_H / 2 + 1.5)):
            Rectangle(10.0, 5.0)
    extrude(amount=RING_T)
    # Re-cut ring hole cleanly through neck
    with Locations((0.0, RING_CY, BODY_D / 2 - RING_T / 2 - 0.5)):
        Cylinder(
            radius=RING_ID / 2,
            height=RING_T + 1.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
            mode=Mode.SUBTRACT,
        )

    # Hollow out internal cavity from Z=WALL_T up to Z=BODY_D - FRONT_LIP_D
    with BuildSketch(Plane.XY.offset(WALL_T)):
        RectangleRounded(CAV_W, CAV_H, CORNER_R - WALL_T)
    extrude(amount=BODY_D - WALL_T - FRONT_LIP_D, mode=Mode.SUBTRACT)

    # Open front (NO thick bezel — just 1.0 mm slim perimeter lip!)
    with BuildSketch(Plane.XY.offset(BODY_D - FRONT_LIP_D - 0.1)):
        RectangleRounded(FRONT_OPEN_W, FRONT_OPEN_H, 2.5)
    extrude(amount=FRONT_LIP_D + 0.5, mode=Mode.SUBTRACT)

    # 2x M2 screw bosses on left & right walls to hold the OLED mounting plate
    for sx in (-1, 1):
        with Locations((sx * PLATE_M2_X, 0.0, WALL_T)):
            Cylinder(
                radius=2.4,
                height=PLATE_Z - WALL_T,
                align=(Align.CENTER, Align.CENTER, Align.MIN),
            )
        with Locations((sx * PLATE_M2_X, 0.0, PLATE_Z - 6.5)):
            Cylinder(
                radius=M2_PILOT_D / 2,
                height=7.0,
                align=(Align.CENTER, Align.CENTER, Align.MIN),
                mode=Mode.SUBTRACT,
            )

    # LiPo 802535 (35x25x8mm) retention ribs on back wall
    for sy in (-1, 1):
        with Locations((0.0, sy * 13.5, WALL_T)):
            Box(30.0, 1.2, 4.0, align=(Align.CENTER, Align.CENTER, Align.MIN))

    # TTP223 touch sensor pocket on top inner wall (+Y), thins wall to 0.8 mm
    with Locations((0.0, BODY_H / 2 - 1.2, BODY_D / 2 - 1.0)):
        Box(TOUCH_W, 0.8, TOUCH_H, mode=Mode.SUBTRACT)

    # TP4056 USB-C cutout on bottom wall (-Y)
    with Locations((7.0, -BODY_H / 2 + WALL_T / 2, WALL_T + 3.8)):
        Box(USBC_CUT_W, WALL_T + 1.0, USBC_CUT_H, mode=Mode.SUBTRACT)

    # SS12D00 slide switch cutout on right wall (+X)
    with Locations((BODY_W / 2 - WALL_T / 2, -6.5, WALL_T + 5.0)):
        Box(WALL_T + 1.0, SW_CUT_W, SW_CUT_H, mode=Mode.SUBTRACT)

body_part = body_bp.part
body_part.label = "Badan_Casing"

# ------------------------------------------------------------------------------
# 2. PLATE DUDUKAN OLED (Plate_OLED)
# ------------------------------------------------------------------------------
with BuildPart() as plate_bp:
    with BuildSketch(Plane.XY.offset(PLATE_Z)):
        RectangleRounded(PLATE_W, PLATE_H, CORNER_R - WALL_T - 0.2)
    extrude(amount=PLATE_T)

    # Central wiring & clearance cutout
    with BuildSketch(Plane.XY.offset(PLATE_Z - 0.2)):
        RectangleRounded(18.0, 14.0, 2.0)
    extrude(amount=PLATE_T + 0.4, mode=Mode.SUBTRACT)

    # 4x M2.5 x 5mm pilot holes for OLED 1.3" SH1106
    for sx in (-1, 1):
        for sy in (-1, 1):
            with Locations((sx * OLED_HOLE_DX, sy * OLED_HOLE_DY, PLATE_Z - 0.2)):
                Cylinder(
                    radius=M25_PILOT_D / 2,
                    height=PLATE_T + 0.4,
                    align=(Align.CENTER, Align.CENTER, Align.MIN),
                    mode=Mode.SUBTRACT,
                )

    # 2x M2 x 6mm flat-head (countersunk) mounting holes
    for sx in (-1, 1):
        with Locations((sx * PLATE_M2_X, 0.0, PLATE_Z - 0.2)):
            Cylinder(
                radius=M2_CLEAR_D / 2,
                height=PLATE_T + 0.4,
                align=(Align.CENTER, Align.CENTER, Align.MIN),
                mode=Mode.SUBTRACT,
            )
        # Flat-head countersink cone at top of plate
        with Locations((sx * PLATE_M2_X, 0.0, PLATE_Z + PLATE_T - 1.2)):
            Cone(
                bottom_radius=M2_CLEAR_D / 2,
                top_radius=M2_CSK_TOP_D / 2,
                height=1.25,
                align=(Align.CENTER, Align.CENTER, Align.MIN),
                mode=Mode.SUBTRACT,
            )

plate_part = plate_bp.part
plate_part.label = "Plate_OLED"

part = Compound(children=[body_part, plate_part])
