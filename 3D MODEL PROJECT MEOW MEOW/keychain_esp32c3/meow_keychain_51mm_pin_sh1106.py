from build123d import *

# ==============================================================================
# Keychain Enclosure - 5.1 cm 3-Part Edition (51.0 x 48.0 x 30.0 mm)
# PLA, 0.20 mm layer | Parts:
#   1. Badan_Casing_51mm   (Back + Sides, open front)
#   2. Plate_OLED_51mm     (Internal OLED mounting plate)
#   3. Pelindung_Depan_51mm (Ultra-slim 1.2mm front protector frame, NO thick bezel)
# Grouped Side Layout (NO holes on bottom -Y):
#   - Left (-X):  ESP32-C3 USB-C (Y=+11mm) + TTP223 Touch Pocket (Y=-11mm, 0.8mm wall)
#   - Right (+X): TP4056 USB-C Charger (Y=+11mm) + SS12D00 Slide Switch (Y=-11mm)
#   - Top (+Y):   Keychain Ring only
#   - Bottom (-Y): Completely solid (0 holes)
# Screws: 4x M2.5x5mm (OLED -> Plate), 2x M2x6mm flat-head (Plate -> Casing)
# ==============================================================================

BODY_W = 51.0       # X: 5.1 cm
BODY_H = 48.0       # Y: 4.8 cm (57.2 mm with top ring)
BODY_D = 28.8       # Z: casing body depth
COVER_T = 1.2       # Z: ultra-slim front protector thickness (total Z = 30.0 mm)
WALL_T = 1.6        # 4 perimeters at 0.4mm nozzle, 0.20mm layer
CORNER_R = 4.5

CAV_W = BODY_W - 2 * WALL_T   # 47.8 mm
CAV_H = BODY_H - 2 * WALL_T   # 44.8 mm

# Front protector screen opening (wide & flush, NO thick bezel)
FRONT_OPEN_W = 35.6
FRONT_OPEN_H = 33.8

# Keychain ring at top (+Y)
RING_EXT = 9.2
RING_OD = 11.0
RING_ID = 5.2
RING_T = 4.0
RING_CY = BODY_H / 2 + RING_EXT - RING_OD / 2

# OLED Plate (sits recessed at Z = PLATE_Z .. PLATE_Z + PLATE_T)
PLATE_T = 2.0
PLATE_Z = 22.0
PLATE_W = CAV_W - 0.5   # 47.3 mm
PLATE_H = CAV_H - 0.5   # 44.3 mm

# 4x M2.5 x 5mm holes for OLED 1.3" SH1106 (30.5 x 29.0 mm pattern)
OLED_HOLE_DX = 30.5 / 2
OLED_HOLE_DY = 29.0 / 2
M25_PILOT_D = 2.1

# 2x M2 x 6mm flat-head screws for Plate -> Casing (left & right at Y=0)
PLATE_M2_X = CAV_W / 2 - 2.5   # ±21.4 mm
M2_CLEAR_D = 2.3
M2_CSK_TOP_D = 4.0
M2_PILOT_D = 1.7

# Cutouts
ESP_USBC_W = 9.6    # ESP32-C3 SuperMini USB-C on left wall (-X, Y=+11mm)
ESP_USBC_H = 4.6
TOUCH_W = 14.0      # TTP223 pocket on left inner wall (-X, Y=-11mm), 0.8mm wall
TOUCH_H = 11.0

USBC_CUT_W = 9.6    # TP4056 USB-C on right wall (+X, Y=+11mm)
USBC_CUT_H = 4.2
SW_CUT_W = 9.0      # SS12D00 slide switch on right wall (+X, Y=-11mm)
SW_CUT_H = 4.2

# ------------------------------------------------------------------------------
# 1. BADAN CASING (open front)
# ------------------------------------------------------------------------------
with BuildPart() as body_bp:
    with BuildSketch(Plane.XY):
        RectangleRounded(BODY_W, BODY_H, CORNER_R)
    extrude(amount=BODY_D)

    # Top keychain ring
    with BuildSketch(Plane.XY.offset(BODY_D / 2 - RING_T / 2)):
        with Locations((0.0, RING_CY)):
            Circle(RING_OD / 2)
            Circle(RING_ID / 2, mode=Mode.SUBTRACT)
        with Locations((0.0, BODY_H / 2 + 1.5)):
            Rectangle(10.0, 5.0)
    extrude(amount=RING_T)
    with Locations((0.0, RING_CY, BODY_D / 2 - RING_T / 2 - 0.5)):
        Cylinder(
            radius=RING_ID / 2,
            height=RING_T + 1.0,
            align=(Align.CENTER, Align.CENTER, Align.MIN),
            mode=Mode.SUBTRACT,
        )

    # Hollow out internal cavity all the way through front (open front)
    with BuildSketch(Plane.XY.offset(WALL_T)):
        RectangleRounded(CAV_W, CAV_H, CORNER_R - WALL_T)
    extrude(amount=BODY_D - WALL_T + 0.5, mode=Mode.SUBTRACT)

    # 2x M2 screw bosses on left & right walls for Plate_OLED (at Y=0)
    for sx in (-1, 1):
        with Locations((sx * PLATE_M2_X, 0.0, WALL_T)):
            Cylinder(
                radius=2.5,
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

    # --- LEFT WALL (-X): ESP32-C3 + TTP223 Touch ---
    with Locations((-BODY_W / 2 + WALL_T / 2, 11.0, WALL_T + 5.0)):
        Box(WALL_T + 1.0, ESP_USBC_W, ESP_USBC_H, mode=Mode.SUBTRACT)
    with Locations((-BODY_W / 2 + 1.2, -11.0, BODY_D / 2 - 2.0)):
        Box(0.8, TOUCH_W, TOUCH_H, mode=Mode.SUBTRACT)

    # --- RIGHT WALL (+X): TP4056 Charger + SS12D00 Switch ---
    with Locations((BODY_W / 2 - WALL_T / 2, 11.0, WALL_T + 4.5)):
        Box(WALL_T + 1.0, USBC_CUT_W, USBC_CUT_H, mode=Mode.SUBTRACT)
    with Locations((BODY_W / 2 - WALL_T / 2, -11.0, WALL_T + 4.5)):
        Box(WALL_T + 1.0, SW_CUT_W, SW_CUT_H, mode=Mode.SUBTRACT)

body_part = body_bp.part
body_part.label = "Badan_Casing_51mm"

# ------------------------------------------------------------------------------
# 2. PLATE DUDUKAN OLED
# ------------------------------------------------------------------------------
with BuildPart() as plate_bp:
    with BuildSketch(Plane.XY.offset(PLATE_Z)):
        RectangleRounded(PLATE_W, PLATE_H, CORNER_R - WALL_T - 0.2)
    extrude(amount=PLATE_T)

    # Central cutout (24 x 18 mm) for OLED pin headers & wires
    with BuildSketch(Plane.XY.offset(PLATE_Z - 0.2)):
        RectangleRounded(24.0, 18.0, 2.0)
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
        with Locations((sx * PLATE_M2_X, 0.0, PLATE_Z + PLATE_T - 1.2)):
            Cone(
                bottom_radius=M2_CLEAR_D / 2,
                top_radius=M2_CSK_TOP_D / 2,
                height=1.25,
                align=(Align.CENTER, Align.CENTER, Align.MIN),
                mode=Mode.SUBTRACT,
            )

plate_part = plate_bp.part
plate_part.label = "Plate_OLED_51mm"

# ------------------------------------------------------------------------------
# 3. PELINDUNG DEPAN (Ultra-slim 1.2mm frame + 1.0mm snap alignment lip)
# ------------------------------------------------------------------------------
with BuildPart() as cover_bp:
    # Outer slim front frame (Z = BODY_D .. BODY_D + COVER_T)
    with BuildSketch(Plane.XY.offset(BODY_D)):
        RectangleRounded(BODY_W, BODY_H, CORNER_R)
    extrude(amount=COVER_T)

    # Inner alignment lip that friction-fits into cavity (Z = BODY_D - 1.0 .. BODY_D)
    with BuildSketch(Plane.XY.offset(BODY_D - 1.0)):
        RectangleRounded(CAV_W - 0.25, CAV_H - 0.25, CORNER_R - WALL_T - 0.1)
    extrude(amount=1.0)

    # Wide open screen cutout (no thick bezel)
    with BuildSketch(Plane.XY.offset(BODY_D - 1.2)):
        RectangleRounded(FRONT_OPEN_W, FRONT_OPEN_H, 2.2)
    extrude(amount=COVER_T + 1.5, mode=Mode.SUBTRACT)

cover_part = cover_bp.part
cover_part.label = "Pelindung_Depan_51mm"

part = Compound(children=[body_part, plate_part, cover_part])
