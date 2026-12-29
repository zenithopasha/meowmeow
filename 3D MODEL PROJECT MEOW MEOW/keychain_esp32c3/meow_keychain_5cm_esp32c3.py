from build123d import *

# ==============================================================================
# Meow-Meow Keychain Enclosure - Compact 5cm Edition (50.0 x 46.0 x 22.5 mm)
# Fits: LiPo 35x30x8mm + ESP32-C3 SuperMini + OLED (27x20mm glass, 26x29mm PCB)
#       + TP4056 USB-C + TTP223 Touch + Mini Slide Switch
# All dimensions in mm.
# ==============================================================================

BODY_W = 50.0       # X: 5.0 cm!
BODY_H = 46.0       # Y: 4.6 cm (32.0mm clear between corner M2 bosses for 29mm PCB)
WALL_T = 2.0        # Strong 2.0mm walls
BACK_DEPTH = 19.0   # Z: back shell
FRONT_DEPTH = 3.5   # Z: slim front bezel (total Z = 22.5 mm)
CORNER_R = 5.5

CAV_W = BODY_W - 2 * WALL_T   # 46.0 mm
CAV_H = BODY_H - 2 * WALL_T   # 42.0 mm

# OLED window (2.7 x 2.0 cm glass)
OLED_WIN_W = 27.0
OLED_WIN_H = 20.0
OLED_WIN_Y = 2.5

USBC_CUT_W = 10.0   # TP4056 USB-C port cutout on bottom wall (-Y)
USBC_CUT_H = 4.6

SW_CUT_W = 9.5      # Mini slide switch cutout on right wall (+X)
SW_CUT_H = 4.6

TOUCH_W = 16.0      # TTP223 touch sensor pocket on top inner wall (+Y)
TOUCH_H = 12.0

# Keychain loop
LOOP_ID = 4.5
LOOP_OD = 9.5
LOOP_T = 4.0

# M2 screw bosses (4 corners)
BOSS_OD = 4.5
M2_PILOT_D = 1.7
M2_CLEAR_D = 2.3
M2_HEAD_D = 4.0

# ------------------------------------------------------------------------------
# 1. BACK SHELL
# ------------------------------------------------------------------------------
with BuildPart() as back_bp:
    with BuildSketch(Plane.XY):
        RectangleRounded(BODY_W, BODY_H, CORNER_R)
    extrude(amount=BACK_DEPTH)

    # Cute cat ears on top (+Y = BODY_H / 2)
    for sx in (-1, 1):
        with BuildSketch(Plane.XY) as sk_ear:
            with Locations((sx * 15.5, BODY_H / 2 - 2.0)):
                Polygon((-6.0, 0.0), (6.0, 0.0), (sx * 1.2, 9.5), align=None)
                fillet(sk_ear.vertices(), radius=1.5)
        extrude(amount=BACK_DEPTH - 2.0)

    # Keychain loop centered at top (+Y)
    with BuildSketch(Plane.XY.offset(BACK_DEPTH / 2 - LOOP_T / 2)):
        with Locations((0.0, BODY_H / 2 + 3.2)):
            Circle(LOOP_OD / 2)
            Circle(LOOP_ID / 2, mode=Mode.SUBTRACT)
    extrude(amount=LOOP_T)

    # Hollow out main internal cavity
    with BuildSketch(Plane.XY.offset(WALL_T)):
        RectangleRounded(CAV_W, CAV_H, CORNER_R - WALL_T)
    extrude(amount=BACK_DEPTH - WALL_T + 0.5, mode=Mode.SUBTRACT)

    # 4x M2 screw bosses inside corners
    boss_x = CAV_W / 2 - BOSS_OD / 2 - 0.5
    boss_y = CAV_H / 2 - BOSS_OD / 2 - 0.5
    for sx in (-1, 1):
        for sy in (-1, 1):
            with Locations((sx * boss_x, sy * boss_y, WALL_T)):
                Cylinder(
                    radius=BOSS_OD / 2,
                    height=BACK_DEPTH - WALL_T - 0.4,
                    align=(Align.CENTER, Align.CENTER, Align.MIN),
                )
            with Locations((sx * boss_x, sy * boss_y, BACK_DEPTH - 8.0)):
                Cylinder(
                    radius=M2_PILOT_D / 2,
                    height=8.5,
                    align=(Align.CENTER, Align.CENTER, Align.MIN),
                    mode=Mode.SUBTRACT,
                )

    # LiPo 35x30mm retention ribs (31.0mm clear in Y)
    for sy in (-1, 1):
        with Locations((0.0, sy * 16.2, WALL_T)):
            Box(34.0, 1.4, 4.5, align=(Align.CENTER, Align.CENTER, Align.MIN))

    # TTP223 touch sensor pocket on top inner wall (+Y), thins wall to ~1.0 mm
    with Locations((0.0, BODY_H / 2 - 1.5, BACK_DEPTH / 2)):
        Box(TOUCH_W, 1.0, TOUCH_H, mode=Mode.SUBTRACT)

    # TP4056 USB-C charger cutout on bottom wall (-Y)
    with Locations((9.5, -BODY_H / 2 + WALL_T / 2, WALL_T + 4.5)):
        Box(USBC_CUT_W, WALL_T + 1.0, USBC_CUT_H, mode=Mode.SUBTRACT)

    # Mini slide switch (ON/OFF) cutout on right wall (+X)
    with Locations((BODY_W / 2 - WALL_T / 2, -5.0, WALL_T + 6.0)):
        Box(WALL_T + 1.0, SW_CUT_W, SW_CUT_H, mode=Mode.SUBTRACT)

    try:
        fillet(back_bp.edges().filter_by(Plane.XY).sort_by(Axis.Z)[0], radius=1.0)
    except Exception:
        pass

back_shell = back_bp.part
back_shell.label = "BackShell_5cm"

# ------------------------------------------------------------------------------
# 2. SLIM FRONT BEZEL (3.5 mm)
# ------------------------------------------------------------------------------
with BuildPart() as front_bp:
    with BuildSketch(Plane.XY.offset(BACK_DEPTH)):
        RectangleRounded(BODY_W, BODY_H, CORNER_R)
    extrude(amount=FRONT_DEPTH)

    # Inner recess (1.9 mm deep, leaving 1.6 mm front face)
    with BuildSketch(Plane.XY.offset(BACK_DEPTH - 0.1)):
        RectangleRounded(CAV_W - 0.4, CAV_H - 0.4, CORNER_R - WALL_T)
    extrude(amount=FRONT_DEPTH - 1.5, mode=Mode.SUBTRACT)

    # OLED 27.0 x 20.0 mm viewing window
    with Locations((0.0, OLED_WIN_Y, BACK_DEPTH + FRONT_DEPTH / 2)):
        Box(OLED_WIN_W, OLED_WIN_H, FRONT_DEPTH + 2.0, mode=Mode.SUBTRACT)

    # Cute cat nose & whiskers below OLED window
    with Locations((0.0, -12.5, BACK_DEPTH + FRONT_DEPTH - 0.2)):
        Box(5.5, 1.2, 0.5, mode=Mode.SUBTRACT)
    for sx in (-1, 1):
        with Locations((sx * 14.0, -10.5, BACK_DEPTH + FRONT_DEPTH - 0.2)):
            Box(7.0, 1.0, 0.5, mode=Mode.SUBTRACT)
        with Locations((sx * 14.0, -13.5, BACK_DEPTH + FRONT_DEPTH - 0.2)):
            Box(7.0, 1.0, 0.5, mode=Mode.SUBTRACT)

    # 4x M2 through-holes + counterbore
    for sx in (-1, 1):
        for sy in (-1, 1):
            with Locations((sx * boss_x, sy * boss_y, BACK_DEPTH - 0.5)):
                Cylinder(
                    radius=M2_CLEAR_D / 2,
                    height=FRONT_DEPTH + 1.0,
                    align=(Align.CENTER, Align.CENTER, Align.MIN),
                    mode=Mode.SUBTRACT,
                )
            with Locations((sx * boss_x, sy * boss_y, BACK_DEPTH + FRONT_DEPTH - 1.4)):
                Cylinder(
                    radius=M2_HEAD_D / 2,
                    height=1.6,
                    align=(Align.CENTER, Align.CENTER, Align.MIN),
                    mode=Mode.SUBTRACT,
                )

front_bezel = front_bp.part
front_bezel.label = "FrontBezel_5cm"

part = Compound(children=[back_shell, front_bezel])
