from build123d import *

# ==============================================================================
# Keychain Enclosure - 5.1 cm ULTRA-SLIM 18.0 mm Edition (51.0 x 48.0 x 18.0 mm)
# Direct-soldered wiring (no tall Dupont headers); modules sit beside 8mm LiPo.
# PLA, 0.20 mm layer | Parts:
#   1. Badan_Casing_18mm (1.4mm back/side walls, 4x M2 corner bosses, no dividers)
#   2. Plate_OLED_18mm   (1.8mm plate at Z=12.2..14.0mm -> 4.0mm flush OLED)
# Stackup along Z:
#   0.0 ..  1.4 mm : Back wall (1.4 mm)
#   1.4 ..  9.4 mm : LiPo 802535 (8.0 mm)
#   9.4 .. 12.2 mm : Wiring & M2.5 screw tip clearance (2.8 mm)
#  12.2 .. 14.0 mm : Plate_OLED (1.8 mm)
#  14.0 .. 18.0 mm : OLED 1.3" SH1106 (4.0 mm, flush with front edge)
# ==============================================================================

BODY_W = 51.0       # X: 5.1 cm
BODY_H = 48.0       # Y: 4.8 cm (57.2 mm with top ring)
BODY_D = 18.0       # Z: 1.8 cm (thinnest practical body thickness)
WALL_T = 1.4        # 7 layers back / ~3-4 perimeters sides at 0.20mm layer
CORNER_R = 4.5

CAV_W = BODY_W - 2 * WALL_T   # 48.2 mm
CAV_H = BODY_H - 2 * WALL_T   # 45.2 mm

# Keychain ring at top (+Y)
RING_EXT = 9.2
RING_OD = 11.0
RING_ID = 5.2
RING_T = 3.6
RING_CY = BODY_H / 2 + RING_EXT - RING_OD / 2

# OLED Plate (Z=12.2..14.0 mm -> leaves 4.0mm so 1.3" SH1106 glass sits flush at 18.0mm)
PLATE_T = 1.8
PLATE_Z = 12.2
PLATE_W = CAV_W - 0.5   # 47.7 mm
PLATE_H = CAV_H - 0.5   # 44.7 mm

# 4x M2.5 x 5mm holes for OLED 1.3" SH1106 (30.5 x 29.0 mm pattern)
OLED_HOLE_DX = 30.5 / 2
OLED_HOLE_DY = 29.0 / 2
M25_PILOT_D = 2.1

# 4x M2 x 6mm flat-head screws for Plate -> Casing (4 corners)
PLATE_M2_X = CAV_W / 2 - 2.5   # ±21.6 mm
PLATE_M2_Y = CAV_H / 2 - 2.5   # ±20.1 mm
M2_CLEAR_D = 2.3
M2_CSK_TOP_D = 4.0
M2_PILOT_D = 1.7

# Pill-shaped USB-C cutouts (9.6 x 4.0 mm)
USBC_PILL_W = 9.6
USBC_PILL_H = 4.0

TOUCH_W = 14.0      # TTP223 pocket on left inner wall (-X, Y=-9.5mm), 0.7mm wall
TOUCH_H = 8.0

SW_CUT_W = 8.8      # SS12D00 slide switch on right wall (+X, Y=-11mm)
SW_CUT_H = 4.0
SW_Y = -11.0
SW_Z = WALL_T + 3.5 # 4.9 mm (fits cleanly below plate at Z=12.2mm)

# ------------------------------------------------------------------------------
# 1. BADAN CASING (18.0 mm ultra-slim)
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
            with Locations((sx * PLATE_M2_X, sy * PLATE_M2_Y, PLATE_Z - 6.0)):
                Cylinder(
                    radius=M2_PILOT_D / 2,
                    height=6.5,
                    align=(Align.CENTER, Align.CENTER, Align.MIN),
                    mode=Mode.SUBTRACT,
                )

    # --- LEFT WALL (-X): Pill-shaped ESP32-C3 USB-C + TTP223 Touch ---
    with BuildSketch(Plane.YZ.offset(-BODY_W / 2 - 0.2)):
        with Locations((11.0, WALL_T + 3.5)):
            SlotOverall(USBC_PILL_W, USBC_PILL_H)
    extrude(amount=WALL_T + 0.6, mode=Mode.SUBTRACT)

    with Locations((-BODY_W / 2 + 1.05, -9.5, WALL_T + 5.0)):
        Box(0.7, TOUCH_W, TOUCH_H, mode=Mode.SUBTRACT)

    # --- RIGHT WALL (+X): Pill-shaped TP4056 USB-C + SS12D00 Switch + Slim Cradle ---
    with BuildSketch(Plane.YZ.offset(BODY_W / 2 - WALL_T - 0.2)):
        with Locations((11.0, WALL_T + 3.5)):
            SlotOverall(USBC_PILL_W, USBC_PILL_H)
    extrude(amount=WALL_T + 0.6, mode=Mode.SUBTRACT)

    with Locations((BODY_W / 2 - WALL_T / 2, SW_Y, SW_Z)):
        Box(WALL_T + 1.0, SW_CUT_W, SW_CUT_H, mode=Mode.SUBTRACT)

    # Slim SS12D00 internal mounting cradle (0.8mm walls, 3.8mm deep, open center for pins)
    inner_x = BODY_W / 2 - WALL_T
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
body_part.label = "Badan_Casing_18mm"

# ------------------------------------------------------------------------------
# 2. PLATE DUDUKAN OLED (1.8 mm)
# ------------------------------------------------------------------------------
with BuildPart() as plate_bp:
    with BuildSketch(Plane.XY.offset(PLATE_Z)):
        RectangleRounded(PLATE_W, PLATE_H, CORNER_R - WALL_T - 0.2)
    extrude(amount=PLATE_T)

    # Central cutout (24 x 18 mm) for OLED wiring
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
plate_part.label = "Plate_OLED_18mm"

part = Compound(children=[body_part, plate_part])
