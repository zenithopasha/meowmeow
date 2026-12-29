from build123d import *

# ==============================================================================
# Keychain Enclosure - 5.1 cm Slim 26mm Edition (51.0 x 48.0 x 26.0 mm)
# PLA, 0.20 mm layer | Parts:
#   1. Badan_Casing   (Open front, zero thick bezel, 4x M2 corner bosses,
#                      NO internal dividers, pill-shaped USB-C cutouts,
#                      slim SS12D00 mounting cradle)
#   2. Plate_OLED     (Flush OLED mounting plate at Z=20.0..22.0 mm -> 4.0mm flush)
# Grouped Side Layout (NO holes on bottom -Y):
#   - Left (-X):  ESP32-C3 USB-C (9.6x4.0mm pill) + TTP223 Touch Pocket (0.8mm wall)
#   - Right (+X): TP4056 USB-C (9.6x4.0mm pill) + SS12D00 Slide Switch (8.8x4.0mm + cradle)
#   - Top (+Y):   Keychain Ring only
#   - Bottom (-Y): Completely solid (0 holes)
# Screws: 4x M2.5x5mm (OLED -> Plate), 4x M2x6mm flat-head (Plate -> Casing)
# ==============================================================================

BODY_W = 51.0       # X: 5.1 cm
BODY_H = 48.0       # Y: 4.8 cm (57.2 mm with top ring)
BODY_D = 26.0       # Z: 2.6 cm (slimmer profile, fits pin headers beside LiPo)
WALL_T = 1.6        # 4 perimeters at 0.4mm nozzle, 0.20mm layer
CORNER_R = 4.5

CAV_W = BODY_W - 2 * WALL_T   # 47.8 mm
CAV_H = BODY_H - 2 * WALL_T   # 44.8 mm

# Keychain ring at top (+Y)
RING_EXT = 9.2
RING_OD = 11.0
RING_ID = 5.2
RING_T = 4.0
RING_CY = BODY_H / 2 + RING_EXT - RING_OD / 2

# OLED Plate (Z=20.0..22.0 mm -> leaves 4.0mm so 1.3" SH1106 glass sits flush at 26.0mm)
PLATE_T = 2.0
PLATE_Z = 20.0
PLATE_W = CAV_W - 0.5   # 47.3 mm
PLATE_H = CAV_H - 0.5   # 44.3 mm

# 4x M2.5 x 5mm holes for OLED 1.3" SH1106 (30.5 x 29.0 mm pattern)
OLED_HOLE_DX = 30.5 / 2
OLED_HOLE_DY = 29.0 / 2
M25_PILOT_D = 2.1

# 4x M2 x 6mm flat-head screws for Plate -> Casing (4 corners, clear of OLED & ports)
PLATE_M2_X = CAV_W / 2 - 2.5   # ±21.4 mm
PLATE_M2_Y = CAV_H / 2 - 2.5   # ±19.9 mm
M2_CLEAR_D = 2.3
M2_CSK_TOP_D = 4.0
M2_PILOT_D = 1.7

# Pill-shaped USB-C cutouts (9.6 x 4.0 mm, stadium/oval ends)
USBC_PILL_W = 9.6
USBC_PILL_H = 4.0

TOUCH_W = 14.0      # TTP223 pocket on left inner wall (-X, Y=-9.5mm), 0.8mm wall
TOUCH_H = 11.0

SW_CUT_W = 8.8      # SS12D00 slide switch on right wall (+X, Y=-11mm)
SW_CUT_H = 4.0
SW_Y = -11.0
SW_Z = WALL_T + 4.5 # 6.1 mm

# ------------------------------------------------------------------------------
# 1. BADAN CASING (Open front, zero bezel, no internal dividers)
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

    # Hollow out internal cavity cleanly (no internal divider ribs)
    with BuildSketch(Plane.XY.offset(WALL_T)):
        RectangleRounded(CAV_W, CAV_H, CORNER_R - WALL_T)
    extrude(amount=BODY_D - WALL_T + 0.5, mode=Mode.SUBTRACT)

    # 4x M2 screw bosses at corners for Plate_OLED
    for sx in (-1, 1):
        for sy in (-1, 1):
            with Locations((sx * PLATE_M2_X, sy * PLATE_M2_Y, WALL_T)):
                Cylinder(
                    radius=2.5,
                    height=PLATE_Z - WALL_T,
                    align=(Align.CENTER, Align.CENTER, Align.MIN),
                )
            with Locations((sx * PLATE_M2_X, sy * PLATE_M2_Y, PLATE_Z - 6.5)):
                Cylinder(
                    radius=M2_PILOT_D / 2,
                    height=7.0,
                    align=(Align.CENTER, Align.CENTER, Align.MIN),
                    mode=Mode.SUBTRACT,
                )

    # --- LEFT WALL (-X): Pill-shaped ESP32-C3 USB-C + TTP223 Touch ---
    with BuildSketch(Plane.YZ.offset(-BODY_W / 2 - 0.2)):
        with Locations((11.0, WALL_T + 4.5)):
            SlotOverall(USBC_PILL_W, USBC_PILL_H)
    extrude(amount=WALL_T + 0.6, mode=Mode.SUBTRACT)

    with Locations((-BODY_W / 2 + 1.2, -9.5, BODY_D / 2 - 1.5)):
        Box(0.8, TOUCH_W, TOUCH_H, mode=Mode.SUBTRACT)

    # --- RIGHT WALL (+X): Pill-shaped TP4056 USB-C + SS12D00 Switch + Slim Cradle ---
    with BuildSketch(Plane.YZ.offset(BODY_W / 2 - WALL_T - 0.2)):
        with Locations((11.0, WALL_T + 4.5)):
            SlotOverall(USBC_PILL_W, USBC_PILL_H)
    extrude(amount=WALL_T + 0.6, mode=Mode.SUBTRACT)

    with Locations((BODY_W / 2 - WALL_T / 2, SW_Y, SW_Z)):
        Box(WALL_T + 1.0, SW_CUT_W, SW_CUT_H, mode=Mode.SUBTRACT)

    # Slim SS12D00 internal mounting cradle (0.8mm walls, 3.8mm deep, open center for pins)
    inner_x = BODY_W / 2 - WALL_T   # 23.9 mm
    cradle_d = 3.8
    rail_t = 0.8
    for sz in (-1, 1):
        with Locations((inner_x - cradle_d / 2, SW_Y, SW_Z + sz * (SW_CUT_H / 2 + rail_t / 2))):
            Box(cradle_d, SW_CUT_W + 2 * rail_t, rail_t)
    for sy in (-1, 1):
        with Locations((inner_x - cradle_d / 2, SW_Y + sy * (SW_CUT_W / 2 + rail_t / 2), SW_Z)):
            Box(cradle_d, rail_t, SW_CUT_H + 2 * rail_t)
        with Locations((inner_x - cradle_d + 0.4, SW_Y + sy * (SW_CUT_W / 2 - 0.4), SW_Z)):
            Box(0.8, 1.6, SW_CUT_H + 2 * rail_t)

body_part = body_bp.part
body_part.label = "Badan_Casing"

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

    # 4x M2 x 6mm flat-head (countersunk) mounting holes at corners
    for sx in (-1, 1):
        for sy in (-1, 1):
            with Locations((sx * PLATE_M2_X, sy * PLATE_M2_Y, PLATE_Z - 0.2)):
                Cylinder(
                    radius=M2_CLEAR_D / 2,
                    height=PLATE_T + 0.4,
                    align=(Align.CENTER, Align.CENTER, Align.MIN),
                    mode=Mode.SUBTRACT,
                )
            with Locations((sx * PLATE_M2_X, sy * PLATE_M2_Y, PLATE_Z + PLATE_T - 1.2)):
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
