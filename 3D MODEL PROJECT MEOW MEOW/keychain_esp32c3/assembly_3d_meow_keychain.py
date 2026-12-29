from build123d import *

# ==============================================================================
# 3D Assembly & Wiring Layout: Meow-Meow Keychain (28mm Jumper/Spacious Layout)
# Shows exact 3D placement of every component, solder pads, and color-coded wires
# inside the White+Orange casing so the user can see how everything fits!
# ==============================================================================

WHITE = Color(0.95, 0.95, 0.95, 0.55)
ORANGE = Color(0.96, 0.56, 0.06)
PCB_BLUE = Color(0.10, 0.28, 0.65)
PCB_DARK = Color(0.10, 0.12, 0.16)
PCB_RED = Color(0.75, 0.12, 0.12)
PCB_TEAL = Color(0.06, 0.45, 0.42)
SILVER = Color(0.78, 0.80, 0.84)
GOLD = Color(0.92, 0.72, 0.15)
SCREEN_BLK = Color(0.05, 0.06, 0.09)
LIPO_SLV = Color(0.72, 0.75, 0.78)
KAPTON = Color(0.88, 0.62, 0.10)

W_RED = Color(0.86, 0.12, 0.12)
W_BLK = Color(0.12, 0.12, 0.14)
W_ORG = Color(0.95, 0.42, 0.05)
W_YEL = Color(0.92, 0.75, 0.05)
W_GRN = Color(0.10, 0.68, 0.25)
W_BLU = Color(0.15, 0.42, 0.90)

BODY_W, BODY_H, BODY_D = 40.2, 37.2, 28.0
WALL_T, CORNER_R = 1.6, 6.5
CAV_W, CAV_H = BODY_W - 2 * WALL_T, BODY_H - 2 * WALL_T
PLATE_T, PLATE_Z = 2.0, 26.0
PLATE_M2_X, PLATE_M2_Y = CAV_W / 2 - 3.1, CAV_H / 2 - 3.1

# 1. Casing Cutaway (front-bottom corner kept open/translucent for clear internal view)
with BuildPart() as body_bp:
    with BuildSketch(Plane.XY):
        RectangleRounded(BODY_W, BODY_H, CORNER_R)
    extrude(amount=BODY_D)
    with BuildSketch(Plane.XY.offset(WALL_T)):
        RectangleRounded(CAV_W, CAV_H, CORNER_R - WALL_T)
    extrude(amount=BODY_D - WALL_T + 0.5, mode=Mode.SUBTRACT)
    # Cutaway window on lower-right side wall to see internal stackup clearly
    with Locations((0.0, -BODY_H / 2, BODY_D / 2 + 2.0)):
        Box(26.0, 5.0, 18.0, mode=Mode.SUBTRACT)
    for sx in (-1, 1):
        for sy in (-1, 1):
            with Locations((sx * PLATE_M2_X, sy * PLATE_M2_Y, WALL_T)):
                Cylinder(radius=2.2, height=PLATE_Z - WALL_T, align=(Align.CENTER, Align.CENTER, Align.MIN))
casing = body_bp.part
casing.label = "Casing_Cutaway"
casing.color = WHITE

# 2. Plate OLED (Z=26..28)
with BuildPart() as plate_bp:
    with BuildSketch(Plane.XY.offset(PLATE_Z)):
        RectangleRounded(CAV_W - 0.5, CAV_H - 0.5, CORNER_R - WALL_T - 0.2)
    extrude(amount=PLATE_T)
    with BuildSketch(Plane.XY.offset(PLATE_Z - 0.2)):
        with Locations((0.0, -1.5)):
            RectangleRounded(18.0, 12.0, 2.0)
        with Locations((0.0, 10.5)):
            SlotOverall(12.0, 3.6)
    extrude(amount=PLATE_T + 0.4, mode=Mode.SUBTRACT)
plate = plate_bp.part
plate.label = "Plate_OLED"
plate.color = ORANGE

# 3. Baterai LiPo 802535 (35x25x8 mm) at Z=1.8..9.8
with BuildPart() as lipo_bp:
    with Locations((0.0, 3.5, 1.8)):
        Box(34.0, 24.0, 8.0, align=(Align.CENTER, Align.CENTER, Align.MIN))
lipo = lipo_bp.part
lipo.label = "LiPo_802535"
lipo.color = LIPO_SLV

# 4. TP4056 USB-C Charger (25x17x1.6 mm) at X=+5.5, Y=+3.0, Z=10.6..12.2
with BuildPart() as tp_bp:
    with Locations((5.5, 3.0, 10.6)):
        Box(24.5, 16.5, 1.6, align=(Align.CENTER, Align.CENTER, Align.MIN))
    with Locations((15.5, 3.0, 12.2)):
        Box(6.5, 8.5, 3.0, align=(Align.CENTER, Align.CENTER, Align.MIN))
tp4056 = tp_bp.part
tp4056.label = "TP4056_Charger"
tp4056.color = PCB_BLUE

# 5. Saklar SS12D00 at right wall (+X, Y=-8.0, Z=4.1..8.1)
with BuildPart() as sw_bp:
    with Locations((16.5, -8.0, 4.1)):
        Box(4.0, 8.5, 3.6, align=(Align.CENTER, Align.CENTER, Align.MIN))
    with Locations((19.3, -8.0, 5.1)):
        Box(2.0, 2.8, 1.6, align=(Align.CENTER, Align.CENTER, Align.MIN))
sw = sw_bp.part
sw.label = "Saklar_SS12D00"
sw.color = PCB_DARK

# 6. Touch TTP223 vertical on left inner wall (X=-17.3, Y=-7.5, Z=5..15)
with BuildPart() as ttp_bp:
    with Locations((-17.3, -7.5, 10.0)):
        Box(1.6, 11.0, 10.0)
ttp = ttp_bp.part
ttp.label = "Touch_TTP223"
ttp.color = PCB_RED

# 7. ESP32-C3 SuperMini (22.5x18x1.6 mm) at X=-7.0, Y=+2.5, Z=15.5..17.1
with BuildPart() as esp_bp:
    with Locations((-7.0, 2.5, 15.5)):
        Box(22.0, 17.5, 1.6, align=(Align.CENTER, Align.CENTER, Align.MIN))
    with Locations((-15.8, 2.5, 17.1)):
        Box(6.5, 8.5, 3.0, align=(Align.CENTER, Align.CENTER, Align.MIN))
esp32 = esp_bp.part
esp32.label = "ESP32_C3_SuperMini"
esp32.color = PCB_DARK

# 8. MPU-6050 Optional at X=+6.5, Y=-7.5, Z=15.5..17.1
with BuildPart() as mpu_bp:
    with Locations((6.5, -7.5, 15.5)):
        Box(19.5, 14.5, 1.6, align=(Align.CENTER, Align.CENTER, Align.MIN))
mpu = mpu_bp.part
mpu.label = "MPU6050_Optional"
mpu.color = PCB_TEAL

# 9. OLED 1.3" SH1106 (30x28x3.8 mm) mounted proud on front (Z=28.0..31.8)
with BuildPart() as oled_bp:
    with Locations((0.0, 0.0, 28.0)):
        Box(30.0, 28.0, 1.6, align=(Align.CENTER, Align.CENTER, Align.MIN))
    with Locations((0.0, -1.0, 29.6)):
        Box(28.0, 19.0, 2.2, align=(Align.CENTER, Align.CENTER, Align.MIN))
oled = oled_bp.part
oled.label = "OLED_SH1106"
oled.color = PCB_BLUE

# 10. Color-Coded 3D Wires + Solder Pads
def make_wire(pts, col, name, r=0.42):
    with BuildPart() as wbp:
        with BuildLine() as wl:
            Spline(*pts)
        with BuildSketch(Plane(origin=pts[0], z_dir=Vector(pts[1]) - Vector(pts[0]))):
            Circle(r)
        sweep()
    wp = wbp.part
    wp.label = name
    wp.color = col
    return wp

wires = [
    # LiPo (+) -> TP4056 B+ (Red)
    make_wire([(15.0, -7.0, 6.0), (16.5, -3.0, 8.5), (15.0, 0.0, 10.6)], W_RED, "Wire_LiPo_Plus"),
    # LiPo (-) -> TP4056 B- (Black)
    make_wire([(12.5, -7.0, 6.0), (13.5, -3.0, 8.5), (13.0, 6.0, 10.6)], W_BLK, "Wire_LiPo_Minus"),
    # TP4056 OUT+ -> Saklar -> ESP32 5V (Red)
    make_wire([(-5.0, 0.0, 12.2), (6.0, -5.0, 10.0), (15.0, -8.0, 6.5)], W_RED, "Wire_TP_to_Switch"),
    make_wire([(15.0, -6.5, 6.5), (8.0, -3.0, 13.5), (2.5, 8.5, 16.5)], W_RED, "Wire_Switch_to_5V"),
    # Common GND: TP4056 OUT- -> ESP32 G -> OLED GND (Black)
    make_wire([(-5.0, 6.0, 12.2), (-1.0, 7.5, 14.5), (2.5, 6.5, 16.5)], W_BLK, "Wire_GND_Bus"),
    make_wire([(2.5, 6.5, 16.5), (1.0, 9.5, 22.0), (-3.8, 11.0, 29.0)], W_BLK, "Wire_GND_OLED"),
    # 3.3V: ESP32 3.3V -> OLED VCC & TTP223 VCC (Orange)
    make_wire([(2.5, 4.5, 16.5), (0.0, 8.5, 22.0), (-1.3, 11.0, 29.0)], W_ORG, "Wire_3V3_OLED"),
    make_wire([(2.5, 4.5, 16.5), (-6.0, -3.0, 14.0), (-16.2, -7.5, 8.0)], W_ORG, "Wire_3V3_Touch"),
    # SCL: ESP32 GPIO9 -> OLED SCL (Yellow)
    make_wire([(-2.0, -4.5, 17.1), (0.0, 4.0, 22.5), (1.3, 11.0, 29.0)], W_YEL, "Wire_SCL_OLED"),
    # SDA: ESP32 GPIO8 -> OLED SDA (Green)
    make_wire([(-4.5, -4.5, 17.1), (1.5, 4.0, 22.5), (3.8, 11.0, 29.0)], W_GRN, "Wire_SDA_OLED"),
    # Touch I/O -> ESP32 GPIO10 (Blue)
    make_wire([(-16.2, -7.5, 12.5), (-11.0, -4.5, 15.0), (-7.0, -4.5, 17.1)], W_BLU, "Wire_Touch_IO"),
]

# Solder pad dots on OLED 4-pin header
solder_pads = []
for i, px in enumerate((-3.8, -1.3, 1.3, 3.8)):
    with BuildPart() as sp:
        with Locations((px, 11.0, 29.6)):
            Sphere(radius=0.55)
    p = sp.part
    p.label = f"SolderPad_{i}"
    p.color = SILVER
    solder_pads.append(p)

part = Compound(children=[casing, plate, lipo, tp4056, sw, ttp, esp32, mpu, oled, *wires, *solder_pads])
