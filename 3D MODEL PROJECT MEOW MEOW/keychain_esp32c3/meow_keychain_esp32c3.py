from build123d import *

# ==============================================================================
# Meow-Meow Keychain Enclosure (Rev 3: Slimmer 3.5mm Front Bezel)
# ESP32-C3 SuperMini + OLED (27x20mm window, 26x29mm PCB) + LiPo 50mm
# + TP4056 USB-C + TTP223 Touch + Slide Switch
# All dimensions in mm.
# ==============================================================================

# Outer body dimensions
BODY_W = 60.0       # X: fits 50mm LiPo + wiring/switch clearance
BODY_H = 50.0       # Y: 34.2mm clear between corner bosses for 29mm OLED PCB
WALL_T = 2.4        # Nominal wall thickness
BACK_DEPTH = 20.0   # Z: back shell depth
FRONT_DEPTH = 3.5   # Z: slim front bezel depth (total Z = 23.5 mm)
CORNER_R = 6.0

# Inner cavity
CAV_W = BODY_W - 2 * WALL_T   # 55.2 mm
CAV_H = BODY_H - 2 * WALL_T   # 45.2 mm

# OLED window (user-measured glass 2.0 x 2.7 cm -> 27.0 x 20.0 mm landscape)
OLED_WIN_W = 27.0
OLED_WIN_H = 20.0
OLED_WIN_Y = 3.0    # shifted slightly up (+Y) to leave room for cat nose/whiskers

USBC_CUT_W = 10.0   # TP4056 USB-C port cutout on bottom wall (-Y)
USBC_CUT_H = 4.6

SW_CUT_W = 9.5      # Mini slide switch (SS-12D00) cutout on right wall (+X)
SW_CUT_H = 4.6

TOUCH_W = 16.0      # TTP223 touch sensor pocket on top inner wall (+Y)
TOUCH_H = 12.0

# Keychain loop
LOOP_ID = 5.0
LOOP_OD = 10.5
LOOP_T = 4.5

# M2 screw bosses (4 corners)
BOSS_OD = 5.0
M2_PILOT_D = 1.7
M2_CLEAR_D = 2.3
M2_HEAD_D = 4.2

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
            with Locations((sx * 19.0, BODY_H / 2 - 2.0)):
                Polygon((-7.0, 0.0), (7.0, 0.0), (sx * 1.5, 10.5), align=None)
                fillet(sk_ear.vertices(), radius=1.8)
        extrude(amount=BACK_DEPTH - 2.0)

    # Keychain loop centered at top (+Y)
    with BuildSketch(Plane.XY.offset(BACK_DEPTH / 2 - LOOP_T / 2)):
        with Locations((0.0, BODY_H / 2 + 3.5)):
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

    # LiPo 50mm retention ribs (31.6mm clear between ribs for 30mm wide LiPo)
    for sy in (-1, 1):
        with Locations((0.0, sy * 16.5, WALL_T)):
            Box(44.0, 1.4, 4.5, align=(Align.CENTER, Align.CENTER, Align.MIN))

    # TTP223 touch sensor recessed pocket on top inner wall (+Y)
    with Locations((0.0, BODY_H / 2 - 1.7, BACK_DEPTH / 2)):
        Box(TOUCH_W, 1.4, TOUCH_H, mode=Mode.SUBTRACT)

    # TP4056 USB-C charger cutout on bottom wall (-Y)
    with Locations((12.0, -BODY_H / 2 + WALL_T / 2, WALL_T + 4.5)):
        Box(USBC_CUT_W, WALL_T + 1.0, USBC_CUT_H, mode=Mode.SUBTRACT)

    # Mini slide switch (ON/OFF) cutout on right wall (+X)
    with Locations((BODY_W / 2 - WALL_T / 2, -6.0, WALL_T + 6.0)):
        Box(WALL_T + 1.0, SW_CUT_W, SW_CUT_H, mode=Mode.SUBTRACT)

    try:
        fillet(back_bp.edges().filter_by(Plane.XY).sort_by(Axis.Z)[0], radius=1.2)
    except Exception:
        pass

back_shell = back_bp.part
back_shell.label = "BackShell_Meow"

# ------------------------------------------------------------------------------
# 2. SLIM FRONT BEZEL (3.5 mm total thickness, 1.6 mm front face)
# ------------------------------------------------------------------------------
with BuildPart() as front_bp:
    with BuildSketch(Plane.XY.offset(BACK_DEPTH)):
        RectangleRounded(BODY_W, BODY_H, CORNER_R)
    extrude(amount=FRONT_DEPTH)

    # Shallow inner recess on back of bezel (1.9 mm deep, leaving 1.6 mm front face)
    with BuildSketch(Plane.XY.offset(BACK_DEPTH - 0.1)):
        RectangleRounded(CAV_W - 0.4, CAV_H - 0.4, CORNER_R - WALL_T)
    extrude(amount=FRONT_DEPTH - 1.5, mode=Mode.SUBTRACT)

    # OLED 27.0 x 20.0 mm viewing window
    with Locations((0.0, OLED_WIN_Y, BACK_DEPTH + FRONT_DEPTH / 2)):
        Box(OLED_WIN_W, OLED_WIN_H, FRONT_DEPTH + 2.0, mode=Mode.SUBTRACT)

    # Cute cat nose & whiskers below OLED window (0.4 mm engraving depth)
    with Locations((0.0, -13.0, BACK_DEPTH + FRONT_DEPTH - 0.2)):
        Box(6.0, 1.2, 0.5, mode=Mode.SUBTRACT)
    for sx in (-1, 1):
        with Locations((sx * 16.0, -11.0, BACK_DEPTH + FRONT_DEPTH - 0.2)):
            Box(8.0, 1.0, 0.5, mode=Mode.SUBTRACT)
        with Locations((sx * 16.0, -14.0, BACK_DEPTH + FRONT_DEPTH - 0.2)):
            Box(8.0, 1.0, 0.5, mode=Mode.SUBTRACT)

    # 4x M2 through-holes + 1.4 mm counterbore at corners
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
front_bezel.label = "FrontBezel_Meow"

part = Compound(children=[back_shell, front_bezel])
