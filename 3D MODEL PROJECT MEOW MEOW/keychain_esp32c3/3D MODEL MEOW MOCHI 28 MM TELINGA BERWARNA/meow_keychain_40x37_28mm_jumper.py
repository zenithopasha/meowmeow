from build123d import *

# ==============================================================================
# Keychain Enclosure - Compact 40.2 x 37.2 x 28.0 mm (JUMPER / PIN-HEADER EDITION)
# Smartphone-style smooth rounded corners (R=6.5mm outer, R=4.9mm inner)
# + Separate Orange Cat Ears, Side Knobs, Round Keychain Post & Top Antenna Cap
# COLORWAY: White Body + Orange Plate, Cat Ears, Knobs & Antenna Cap
# ==============================================================================

WHITE = Color(0.96, 0.96, 0.96)
ORANGE = Color(0.96, 0.56, 0.06)

BODY_W = 40.2
BODY_H = 37.2
BODY_D = 28.0
WALL_T = 1.6
CORNER_R = 6.5

CAV_W = BODY_W - 2 * WALL_T   # 37.0 mm
CAV_H = BODY_H - 2 * WALL_T   # 34.0 mm

POST_R = 3.2
POST_H = 7.5
POST_HOLE_D = 3.6
POST_TOP_Y = BODY_H / 2 + POST_H  # 26.1 mm

PLATE_T = 2.0
PLATE_Z = BODY_D - PLATE_T    # 26.0 mm
PLATE_W = CAV_W - 0.5
PLATE_H = CAV_H - 0.5

OLED_HOLE_DX = 25.0 / 2
OLED_HOLE_DY = 23.0 / 2
M25_PILOT_D = 2.1

PLATE_M2_X = CAV_W / 2 - 3.1   # ±15.4 mm
PLATE_M2_Y = CAV_H / 2 - 3.1   # ±13.9 mm
M2_CLEAR_D = 2.3
M2_CSK_TOP_D = 4.0
M2_PILOT_D = 1.7

USBC_PILL_W = 9.6
USBC_PILL_H = 4.0
TOUCH_W = 12.0
TOUCH_H = 11.0
SW_CUT_W = 8.8
SW_CUT_H = 4.0
SW_Y = -8.0
SW_Z = WALL_T + 4.5

KNOB_Y = 0.0
KNOB_Z = 18.5
KNOB_R = 4.2
KNOB_H = 3.2

# ------------------------------------------------------------------------------
# 1. BADAN CASING + ROUND CYLINDER POST (White)
# ------------------------------------------------------------------------------
with BuildPart() as body_bp:
    with BuildSketch(Plane.XY):
        RectangleRounded(BODY_W, BODY_H, CORNER_R)
    extrude(amount=BODY_D)

    # Round cylindrical keychain post rising along +Y
    with BuildSketch(Plane.XZ.offset(-(BODY_H / 2 - 1.0))):
        with Locations((0.0, BODY_D / 2)):
            Circle(POST_R)
    extrude(amount=-(POST_H + 1.0))

    # Sideways (left-to-right along X) keyring hole
    with BuildSketch(Plane.YZ.offset(-POST_R - 0.5)):
        with Locations((BODY_H / 2 + POST_H / 2, BODY_D / 2)):
            Circle(POST_HOLE_D / 2)
    extrude(amount=2 * POST_R + 1.0, mode=Mode.SUBTRACT)

    # Hollow out internal cavity cleanly
    with BuildSketch(Plane.XY.offset(WALL_T)):
        RectangleRounded(CAV_W, CAV_H, CORNER_R - WALL_T)
    extrude(amount=BODY_D - WALL_T + 0.5, mode=Mode.SUBTRACT)

    # 4x M2 screw bosses at corners for Plate_OLED
    for sx in (-1, 1):
        for sy in (-1, 1):
            with Locations((sx * PLATE_M2_X, sy * PLATE_M2_Y, WALL_T)):
                Cylinder(
                    radius=2.3,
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

    # LEFT WALL (-X): ESP32-C3 USB-C + TTP223 Touch
    with BuildSketch(Plane.YZ.offset(-BODY_W / 2 - 0.2)):
        with Locations((8.0, WALL_T + 4.5)):
            SlotOverall(USBC_PILL_W, USBC_PILL_H)
    extrude(amount=WALL_T + 0.6, mode=Mode.SUBTRACT)
    with Locations((-BODY_W / 2 + 1.2, -7.5, WALL_T + 8.0)):
        Box(0.8, TOUCH_W, TOUCH_H, mode=Mode.SUBTRACT)

    # RIGHT WALL (+X): TP4056 USB-C + SS12D00 Switch + Slim Cradle
    with BuildSketch(Plane.YZ.offset(BODY_W / 2 - WALL_T - 0.2)):
        with Locations((8.0, WALL_T + 4.5)):
            SlotOverall(USBC_PILL_W, USBC_PILL_H)
    extrude(amount=WALL_T + 0.6, mode=Mode.SUBTRACT)
    with Locations((BODY_W / 2 - WALL_T / 2, SW_Y, SW_Z)):
        Box(WALL_T + 1.0, SW_CUT_W, SW_CUT_H, mode=Mode.SUBTRACT)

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
body_part.label = "Badan_Casing_28mm_Jumper"
body_part.color = WHITE

# ------------------------------------------------------------------------------
# 2. PLATE DUDUKAN OLED (Orange)
# ------------------------------------------------------------------------------
with BuildPart() as plate_bp:
    with BuildSketch(Plane.XY.offset(PLATE_Z)):
        RectangleRounded(PLATE_W, PLATE_H, CORNER_R - WALL_T - 0.2)
    extrude(amount=PLATE_T)

    with BuildSketch(Plane.XY.offset(PLATE_Z - 0.2)):
        with Locations((0.0, -1.5)):
            RectangleRounded(18.0, 12.0, 2.0)
    extrude(amount=PLATE_T + 0.4, mode=Mode.SUBTRACT)

    with BuildSketch(Plane.XY.offset(PLATE_Z - 0.2)):
        with Locations((0.0, 10.5)):
            SlotOverall(12.0, 3.6)
    extrude(amount=PLATE_T + 0.4, mode=Mode.SUBTRACT)

    for sx in (-1, 1):
        for sy in (-1, 1):
            with Locations((sx * OLED_HOLE_DX, sy * OLED_HOLE_DY, PLATE_Z - 0.2)):
                Cylinder(
                    radius=M25_PILOT_D / 2,
                    height=PLATE_T + 0.4,
                    align=(Align.CENTER, Align.CENTER, Align.MIN),
                    mode=Mode.SUBTRACT,
                )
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
plate_part.label = "Plate_OLED_28mm_Jumper"
plate_part.color = ORANGE

# ------------------------------------------------------------------------------
# 3 & 4. SIDE KNOBS (Orange)
# ------------------------------------------------------------------------------
knobs = []
for sx, name in ((-1, "Knob_Kiri"), (1, "Knob_Kanan")):
    with BuildPart() as k_bp:
        with BuildSketch(Plane.YZ.offset(sx * BODY_W / 2)):
            with Locations((KNOB_Y, KNOB_Z)):
                Circle(KNOB_R)
        extrude(amount=sx * KNOB_H)
        try:
            fillet(k_bp.edges().sort_by(Axis.X)[-1 if sx > 0 else 0], radius=0.9)
        except Exception:
            pass
    kp = k_bp.part
    kp.label = name
    kp.color = ORANGE
    knobs.append(kp)

# ------------------------------------------------------------------------------
# 5. TOP ANTENNA CAP (Orange)
# ------------------------------------------------------------------------------
with BuildPart() as ant_bp:
    with BuildSketch(Plane.XZ.offset(-POST_TOP_Y + 0.2)):
        with Locations((0.0, BODY_D / 2)):
            Circle(POST_R)
    extrude(amount=-4.5)
    try:
        fillet(ant_bp.edges().sort_by(Axis.Y)[-1], radius=0.9)
    except Exception:
        pass

ant_part = ant_bp.part
ant_part.label = "Antena_Atas"
ant_part.color = ORANGE

# ------------------------------------------------------------------------------
# 6 & 7. CAT EARS (Orange, separate parts for easy multi-color printing)
# ------------------------------------------------------------------------------
ears = []
for sx, name in ((-1, "Telinga_Kiri"), (1, "Telinga_Kanan")):
    with BuildPart() as ear_bp:
        with BuildSketch(Plane.XY.offset(3.0)) as sk_ear:
            with Locations((sx * 11.5, BODY_H / 2 - 0.8)):
                Polygon((-4.2, 0.0), (4.2, 0.0), (sx * 1.1, 7.6), align=None)
                fillet(sk_ear.vertices(), radius=1.2)
        extrude(amount=BODY_D - 6.0)
    ep = ear_bp.part
    ep.label = name
    ep.color = ORANGE
    ears.append(ep)

part = Compound(children=[body_part, plate_part, *knobs, ant_part, *ears])
