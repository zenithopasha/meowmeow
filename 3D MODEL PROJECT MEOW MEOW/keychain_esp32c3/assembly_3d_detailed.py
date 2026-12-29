from build123d import *

# ==============================================================================
# UPGRADED Ultra-Detailed 3D Electronics Assembly (Body unchanged)
# Includes: hollow USB-C ports, SMD resistors/caps, IC pins, tactile buttons,
#           TTP223 touch ring, MPU-6050 MEMS + LDO, OLED FPC flex ribbon,
#           LiPo PCM + Kapton + JST-PH, solder domes & full 3D wiring!
# ==============================================================================

WHITE = Color(0.95, 0.95, 0.95)
ORANGE = Color(0.96, 0.56, 0.06)
PCB_BLUE = Color(0.11, 0.34, 0.72)
PCB_DARK = Color(0.11, 0.12, 0.15)
PCB_RED = Color(0.76, 0.13, 0.13)
PCB_TEAL = Color(0.06, 0.45, 0.42)
IC_BLK = Color(0.04, 0.04, 0.05)
SILVER = Color(0.80, 0.82, 0.86)
GOLD = Color(0.93, 0.75, 0.18)
COPPER = Color(0.85, 0.50, 0.15)
LIPO_SLV = Color(0.74, 0.77, 0.80)
KAPTON = Color(0.88, 0.62, 0.10)
CERAMIC_RED = Color(0.75, 0.15, 0.12)
SMD_TAN = Color(0.72, 0.56, 0.35)
CYAN = Color(0.22, 0.82, 0.96)
LED_RED = Color(0.95, 0.15, 0.15)
LED_GRN = Color(0.15, 0.90, 0.35)

W_RED = Color(0.86, 0.12, 0.12)
W_BLK = Color(0.12, 0.12, 0.14)
W_ORG = Color(0.95, 0.42, 0.05)
W_YEL = Color(0.92, 0.75, 0.05)
W_GRN = Color(0.10, 0.68, 0.25)
W_BLU = Color(0.15, 0.42, 0.90)

BODY_W, BODY_H, BODY_D = 40.2, 37.2, 28.0
WALL_T, CORNER_R = 1.6, 6.5
CAV_W, CAV_H = BODY_W - 2 * WALL_T, BODY_H - 2 * WALL_T
PLATE_Z = 26.0
PLATE_M2_X, PLATE_M2_Y = CAV_W / 2 - 3.1, CAV_H / 2 - 3.1
OLED_HOLE_DX, OLED_HOLE_DY = 25.0 / 2, 23.0 / 2
POST_R, POST_H, POST_HOLE_D = 3.2, 7.5, 3.6
POST_TOP_Y = BODY_H / 2 + POST_H

solids = []
def add(part, label, col):
    part.label = label
    part.color = col
    solids.append(part)

# ==============================================================================
# 1. CASING & ACCESSORIES (Unchanged)
# ==============================================================================
with BuildPart() as body_bp:
    with BuildSketch(Plane.XY):
        RectangleRounded(BODY_W, BODY_H, CORNER_R)
    extrude(amount=BODY_D)
    with BuildSketch(Plane.XZ.offset(-(BODY_H / 2 - 1.0))):
        with Locations((0.0, BODY_D / 2)):
            Circle(POST_R)
    extrude(amount=-(POST_H + 1.0))
    with BuildSketch(Plane.YZ.offset(-POST_R - 0.5)):
        with Locations((BODY_H / 2 + POST_H / 2, BODY_D / 2)):
            Circle(POST_HOLE_D / 2)
    extrude(amount=2 * POST_R + 1.0, mode=Mode.SUBTRACT)
    with BuildSketch(Plane.XY.offset(WALL_T)):
        RectangleRounded(CAV_W, CAV_H, CORNER_R - WALL_T)
    extrude(amount=BODY_D - WALL_T + 0.5, mode=Mode.SUBTRACT)
    for sx in (-1, 1):
        for sy in (-1, 1):
            with Locations((sx * PLATE_M2_X, sy * PLATE_M2_Y, WALL_T)):
                Cylinder(radius=2.3, height=PLATE_Z - WALL_T, align=(Align.CENTER, Align.CENTER, Align.MIN))
            with Locations((sx * PLATE_M2_X, sy * PLATE_M2_Y, PLATE_Z - 6.5)):
                Cylinder(radius=0.85, height=7.0, align=(Align.CENTER, Align.CENTER, Align.MIN), mode=Mode.SUBTRACT)
    with BuildSketch(Plane.YZ.offset(-BODY_W / 2 - 0.2)):
        with Locations((8.0, WALL_T + 4.5)):
            SlotOverall(9.6, 4.0)
    extrude(amount=WALL_T + 0.6, mode=Mode.SUBTRACT)
    with BuildSketch(Plane.YZ.offset(BODY_W / 2 - WALL_T - 0.2)):
        with Locations((8.0, WALL_T + 4.5)):
            SlotOverall(9.6, 4.0)
    extrude(amount=WALL_T + 0.6, mode=Mode.SUBTRACT)
    with Locations((BODY_W / 2 - WALL_T / 2, -8.0, WALL_T + 4.5)):
        Box(WALL_T + 1.0, 8.8, 4.0, mode=Mode.SUBTRACT)
add(body_bp.part, "Badan_Casing", WHITE)

for sx, nm in ((-1, "Telinga_Kiri"), (1, "Telinga_Kanan")):
    with BuildPart() as eb:
        with BuildSketch(Plane.XY.offset(3.0)) as sk:
            with Locations((sx * 11.5, BODY_H / 2 - 0.8)):
                Polygon((-4.2, 0.0), (4.2, 0.0), (sx * 1.1, 7.6), align=None)
                fillet(sk.vertices(), radius=1.2)
        extrude(amount=BODY_D - 6.0)
    add(eb.part, nm, ORANGE)

for sx, nm in ((-1, "Knob_Kiri"), (1, "Knob_Kanan")):
    with BuildPart() as kb:
        with BuildSketch(Plane.YZ.offset(sx * BODY_W / 2)):
            with Locations((0.0, 18.5)):
                Circle(4.2)
        extrude(amount=sx * 3.2)
    add(kb.part, nm, ORANGE)

with BuildPart() as ab:
    with BuildSketch(Plane.XZ.offset(-POST_TOP_Y + 0.2)):
        with Locations((0.0, BODY_D / 2)):
            Circle(POST_R)
    extrude(amount=-4.5)
add(ab.part, "Antena_Atas", ORANGE)

# ==============================================================================
# 2. LIPO 802535 + PCM + KAPTON + JST-PH CONNECTOR
# ==============================================================================
with BuildPart() as lb:
    with Locations((0.0, 3.0, 1.7)):
        Box(32.0, 24.0, 8.0, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(lb.part, "LiPo_802535_Cell", LIPO_SLV)

with BuildPart() as lpcm:
    with Locations((16.5, 3.0, 1.7)):
        Box(2.2, 23.6, 8.1, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(lpcm.part, "LiPo_Kapton_PCM", KAPTON)

with BuildPart() as ljst:
    with Locations((15.0, -7.0, 4.5)):
        Box(4.0, 5.2, 3.0, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(ljst.part, "LiPo_JST_Connector", WHITE)

# ==============================================================================
# 3. UPGRADED ESP32-C3 SUPERMINI (Hollow USB-C, Crystal, LDO, SMDs, Buttons)
# ==============================================================================
EX, EY, EZ = -7.0, 3.0, 10.4
with BuildPart() as esp_pcb:
    with Locations((EX, EY, EZ)):
        Box(22.0, 17.5, 1.6, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(esp_pcb.part, "ESP32_PCB", PCB_DARK)

# Hollow USB-C Receptacle
with BuildPart() as esp_usb:
    with Locations((EX - 8.5, EY, EZ + 1.6)):
        Box(6.8, 8.8, 3.0, align=(Align.CENTER, Align.CENTER, Align.MIN))
    with Locations((EX - 10.2, EY, EZ + 2.1)):
        Box(4.0, 7.6, 2.0, align=(Align.CENTER, Align.CENTER, Align.MIN), mode=Mode.SUBTRACT)
add(esp_usb.part, "ESP32_USBC_Shell", SILVER)

with BuildPart() as esp_tng:
    with Locations((EX - 9.8, EY, EZ + 2.8)):
        Box(3.5, 5.8, 0.6, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(esp_tng.part, "ESP32_USBC_Tongue", IC_BLK)

# QFN-32 MCU + 3.3V LDO + Tactile Buttons + Crystal
with BuildPart() as esp_ic:
    with Locations((EX + 1.5, EY, EZ + 1.6)):
        Box(5.0, 5.0, 0.9, align=(Align.CENTER, Align.CENTER, Align.MIN))
    with Locations((EX - 3.5, EY + 4.8, EZ + 1.6)):
        Box(2.8, 1.8, 0.9, align=(Align.CENTER, Align.CENTER, Align.MIN))  # 3.3V LDO
    for by in (-2.8, 2.8):
        with Locations((EX - 2.6, EY + by, EZ + 1.6)):
            Box(2.2, 1.6, 0.7, align=(Align.CENTER, Align.CENTER, Align.MIN))
            Cylinder(radius=0.55, height=1.2, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(esp_ic.part, "ESP32_IC_and_Buttons", IC_BLK)

with BuildPart() as esp_xtal:
    with Locations((EX + 4.8, EY + 3.6, EZ + 1.6)):
        Box(2.0, 1.6, 0.6, align=(Align.CENTER, Align.CENTER, Align.MIN))  # 40MHz Crystal
add(esp_xtal.part, "ESP32_Crystal", SILVER)

with BuildPart() as esp_smd:
    for sx, sy in ((-3.5, -4.5), (1.0, 4.2), (1.0, -4.2), (5.2, -3.2)):
        with Locations((EX + sx, EY + sy, EZ + 1.6)):
            Box(1.4, 0.8, 0.5, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(esp_smd.part, "ESP32_SMD_Passives", SMD_TAN)

with BuildPart() as esp_ant:
    with Locations((EX + 8.8, EY, EZ + 1.6)):
        Box(2.4, 5.2, 1.1, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(esp_ant.part, "ESP32_Ceramic_Antenna", CERAMIC_RED)

with BuildPart() as esp_pads:
    for i in range(8):
        px = EX - 7.5 + i * 2.2
        for sy in (-1, 1):
            with Locations((px, EY + sy * 7.6, EZ + 1.6)):
                Cylinder(radius=0.65, height=0.25, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(esp_pads.part, "ESP32_GoldPads", GOLD)

# ==============================================================================
# 4. UPGRADED TP4056 CHARGER (3 ICs w/ Pins, SMDs, Dual LEDs, Hollow USB-C)
# ==============================================================================
TX, TY, TZ = 5.8, 3.0, 13.5
with BuildPart() as tp_pcb:
    with Locations((TX, TY, TZ)):
        Box(24.5, 16.5, 1.6, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(tp_pcb.part, "TP4056_PCB", PCB_BLUE)

with BuildPart() as tp_usb:
    with Locations((TX + 9.8, TY, TZ + 1.6)):
        Box(6.8, 8.8, 3.0, align=(Align.CENTER, Align.CENTER, Align.MIN))
    with Locations((TX + 11.5, TY, TZ + 2.1)):
        Box(4.0, 7.6, 2.0, align=(Align.CENTER, Align.CENTER, Align.MIN), mode=Mode.SUBTRACT)
add(tp_usb.part, "TP4056_USBC_Shell", SILVER)

with BuildPart() as tp_ics:
    with Locations((TX + 2.8, TY, TZ + 1.6)):
        Box(4.8, 3.8, 1.0, align=(Align.CENTER, Align.CENTER, Align.MIN))  # TP4056E
    with Locations((TX - 3.6, TY + 2.8, TZ + 1.6)):
        Box(2.8, 2.8, 0.9, align=(Align.CENTER, Align.CENTER, Align.MIN))  # 8205A
    with Locations((TX - 3.6, TY - 2.8, TZ + 1.6)):
        Box(2.8, 1.8, 0.9, align=(Align.CENTER, Align.CENTER, Align.MIN))  # DW01
add(tp_ics.part, "TP4056_ICs", IC_BLK)

with BuildPart() as tp_pins:
    # Gull-wing silver pins on TP4056E & 8205A
    for py in (-1.4, -0.5, 0.5, 1.4):
        with Locations((TX + 2.8, TY + py, TZ + 1.6)):
            Box(5.8, 0.35, 0.35, align=(Align.CENTER, Align.CENTER, Align.MIN))
    for px in (-4.4, -3.6, -2.8):
        with Locations((TX + px, TY + 2.8, TZ + 1.6)):
            Box(0.35, 3.8, 0.35, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(tp_pins.part, "TP4056_IC_Pins", SILVER)

with BuildPart() as tp_smd:
    for sx, sy in ((5.8, 5.0), (5.8, -5.0), (-0.5, 5.5), (-0.5, -5.5), (-6.8, 0.0)):
        with Locations((TX + sx, TY + sy, TZ + 1.6)):
            Box(1.5, 0.85, 0.55, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(tp_smd.part, "TP4056_SMD_Parts", SMD_TAN)

with BuildPart() as tp_led1:
    with Locations((TX + 6.2, TY + 2.2, TZ + 1.6)):
        Box(1.6, 0.9, 0.6, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(tp_led1.part, "TP4056_LED_CHRG", LED_RED)

with BuildPart() as tp_led2:
    with Locations((TX + 6.2, TY - 2.2, TZ + 1.6)):
        Box(1.6, 0.9, 0.6, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(tp_led2.part, "TP4056_LED_STDBY", LED_GRN)

with BuildPart() as tp_pads:
    for py in (-6.0, -2.2, 2.2, 6.0):
        with Locations((TX - 10.6, TY + py, TZ + 1.6)):
            Cylinder(radius=0.85, height=0.25, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(tp_pads.part, "TP4056_GoldPads", GOLD)

# ==============================================================================
# 5. SAKLAR SS12D00 (Metal Frame + Actuator + 3x Silver Lugs)
# ==============================================================================
with BuildPart() as sw_shell:
    with Locations((16.5, -8.0, 4.1)):
        Box(4.0, 8.5, 3.6, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(sw_shell.part, "Saklar_MetalFrame", SILVER)

with BuildPart() as sw_act:
    with Locations((19.3, -8.0, 5.1)):
        Box(2.0, 2.8, 1.6, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(sw_act.part, "Saklar_Slider", IC_BLK)

with BuildPart() as sw_pins:
    for py in (-10.2, -8.0, -5.8):
        with Locations((13.6, py, 5.9)):
            Box(2.2, 0.6, 0.6)
add(sw_pins.part, "Saklar_Pins", SILVER)

# ==============================================================================
# 6. TOUCH TTP223 (Red PCB + Copper Touch Ring + IC + 3x Gold Pads)
# ==============================================================================
with BuildPart() as ttp_b:
    with Locations((-17.3, -7.5, 10.5)):
        Box(1.5, 11.0, 10.0)
add(ttp_b.part, "Touch_TTP223_PCB", PCB_RED)

with BuildPart() as ttp_ring:
    with BuildSketch(Plane.YZ.offset(-16.5)):
        with Locations((-7.5, 10.5)):
            Circle(3.2)
            Circle(1.8, mode=Mode.SUBTRACT)
    extrude(amount=0.25)
add(ttp_ring.part, "Touch_CopperRing", COPPER)

with BuildPart() as ttp_ic:
    with Locations((-16.2, -4.0, 10.5)):
        Box(0.8, 2.2, 1.8)
add(ttp_ic.part, "Touch_IC", IC_BLK)

# ==============================================================================
# 7. MPU-6050 (Teal PCB + MEMS QFN + LDO + SMDs + 8x Gold Pads)
# ==============================================================================
MX, MY, MZ = 5.0, -8.5, 16.5
with BuildPart() as mpu_b:
    with Locations((MX, MY, MZ)):
        Box(19.0, 13.5, 1.5, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(mpu_b.part, "MPU6050_PCB", PCB_TEAL)

with BuildPart() as mpu_ic:
    with Locations((MX, MY, MZ + 1.5)):
        Box(4.0, 4.0, 0.9, align=(Align.CENTER, Align.CENTER, Align.MIN))
    with Locations((MX - 4.5, MY + 2.0, MZ + 1.5)):
        Box(2.8, 1.6, 0.8, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(mpu_ic.part, "MPU6050_MEMS_IC", IC_BLK)

with BuildPart() as mpu_pads:
    for i in range(8):
        px = MX - 7.0 + i * 2.0
        with Locations((px, MY + 5.6, MZ + 1.5)):
            Cylinder(radius=0.6, height=0.25, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(mpu_pads.part, "MPU6050_GoldPads", GOLD)

# ==============================================================================
# 8. EXPLODED ORANGE PLATE + SCREWS + DETAILED OLED 1.3" SH1106 (FPC Ribbon!)
# ==============================================================================
EXP_PLATE_Z = 40.0
with BuildPart() as plate_bp:
    with BuildSketch(Plane.XY.offset(EXP_PLATE_Z)):
        RectangleRounded(CAV_W - 0.5, CAV_H - 0.5, CORNER_R - WALL_T - 0.2)
    extrude(amount=2.0)
    with BuildSketch(Plane.XY.offset(EXP_PLATE_Z - 0.2)):
        with Locations((0.0, -1.5)):
            RectangleRounded(18.0, 12.0, 2.0)
        with Locations((0.0, 10.5)):
            SlotOverall(12.0, 3.6)
    extrude(amount=2.4, mode=Mode.SUBTRACT)
    for sx in (-1, 1):
        for sy in (-1, 1):
            with Locations((sx * OLED_HOLE_DX, sy * OLED_HOLE_DY, EXP_PLATE_Z - 0.2)):
                Cylinder(radius=1.05, height=2.4, align=(Align.CENTER, Align.CENTER, Align.MIN), mode=Mode.SUBTRACT)
            with Locations((sx * PLATE_M2_X, sy * PLATE_M2_Y, EXP_PLATE_Z - 0.2)):
                Cylinder(radius=1.15, height=2.4, align=(Align.CENTER, Align.CENTER, Align.MIN), mode=Mode.SUBTRACT)
add(plate_bp.part, "Plate_OLED_FrontShell", ORANGE)

with BuildPart() as m2_scr:
    for sx in (-1, 1):
        for sy in (-1, 1):
            with Locations((sx * PLATE_M2_X, sy * PLATE_M2_Y, EXP_PLATE_Z + 1.5)):
                Cylinder(radius=1.9, height=1.0, align=(Align.CENTER, Align.CENTER, Align.MIN))
            with Locations((sx * PLATE_M2_X, sy * PLATE_M2_Y, EXP_PLATE_Z - 3.0)):
                Cylinder(radius=0.95, height=4.5, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(m2_scr.part, "Screws_M2_Plate", SILVER)

EXP_OLED_Z = 45.0
with BuildPart() as oled_pcb:
    with BuildSketch(Plane.XY.offset(EXP_OLED_Z)):
        RectangleRounded(30.0, 28.0, 1.5)
    extrude(amount=1.6)
    for sx in (-1, 1):
        for sy in (-1, 1):
            with Locations((sx * OLED_HOLE_DX, sy * OLED_HOLE_DY, EXP_OLED_Z - 0.2)):
                Cylinder(radius=1.35, height=2.0, align=(Align.CENTER, Align.CENTER, Align.MIN), mode=Mode.SUBTRACT)
add(oled_pcb.part, "OLED_PCB", PCB_BLUE)

with BuildPart() as oled_glass:
    with Locations((0.0, -1.5, EXP_OLED_Z + 1.6)):
        Box(27.5, 19.0, 2.0, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(oled_glass.part, "OLED_Screen_Glass", IC_BLK)

with BuildPart() as oled_fpc:
    with Locations((0.0, -11.8, EXP_OLED_Z + 1.6)):
        Box(12.0, 2.4, 0.4, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(oled_fpc.part, "OLED_FPC_Ribbon", COPPER)

with BuildPart() as oled_face:
    for sx in (-1, 1):
        with BuildSketch(Plane.XY.offset(EXP_OLED_Z + 3.6)):
            with Locations((sx * 5.2, 0.0)):
                SlotOverall(5.8, 3.6)
        extrude(amount=0.3)
    with BuildSketch(Plane.XY.offset(EXP_OLED_Z + 3.6)):
        with Locations((0.0, -5.0)):
            SlotOverall(3.8, 1.2)
    extrude(amount=0.3)
add(oled_face.part, "OLED_Meow_Face", CYAN)

with BuildPart() as m25_scr:
    for sx in (-1, 1):
        for sy in (-1, 1):
            with Locations((sx * OLED_HOLE_DX, sy * OLED_HOLE_DY, EXP_OLED_Z + 1.6)):
                Cylinder(radius=2.1, height=1.1, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(m25_scr.part, "Screws_M25_OLED", SILVER)

with BuildPart() as oled_hdr:
    for px in (-3.8, -1.3, 1.3, 3.8):
        with Locations((px, 10.8, EXP_OLED_Z + 1.6)):
            Cylinder(radius=0.7, height=0.7, align=(Align.CENTER, Align.CENTER, Align.MIN))
add(oled_hdr.part, "OLED_Solder_Domes", SILVER)

# ==============================================================================
# 9. FULL 3D COLOR-CODED WIRES (including MPU-6050 I2C!)
# ==============================================================================
def add_wire(pts, col, nm):
    with BuildPart() as wb:
        with BuildLine():
            Spline(*pts)
        with BuildSketch(Plane(origin=pts[0], z_dir=Vector(pts[1]) - Vector(pts[0]))):
            Circle(0.36)
        sweep()
    add(wb.part, nm, col)

add_wire([(15.5, -6.5, 6.0), (10.0, -6.0, 11.5), (-4.8, 0.8, 15.2)], W_RED, "Wire_LiPo_Plus_to_Bplus")
add_wire([(13.5, -6.5, 6.0), (7.0, -1.0, 11.5), (-4.8, 5.2, 15.2)], W_BLK, "Wire_LiPo_Minus_to_Bminus")
add_wire([(-4.8, -3.0, 15.2), (4.0, -6.0, 11.0), (13.6, -8.0, 6.0)], W_RED, "Wire_OUTplus_to_Switch")
add_wire([(13.6, -5.8, 6.0), (4.0, -2.0, 12.0), (-2.5, 10.6, 12.2)], W_RED, "Wire_Switch_to_ESP_5V")
add_wire([(-4.8, 9.0, 15.2), (-2.0, 10.6, 14.0), (-0.3, 10.6, 12.2)], W_BLK, "Wire_OUTminus_to_ESP_GND")
add_wire([(-16.5, -7.5, 13.5), (-12.5, -5.5, 13.0), (-9.2, -4.6, 12.2)], W_BLU, "Wire_Touch_to_ESP")

# OLED 4-pin wires through Plate slot
add_wire([(-0.3, 10.6, 12.2), (-2.0, 10.6, 26.0), (-3.8, 10.8, EXP_OLED_Z)], W_BLK, "Wire_GND_to_OLED")
add_wire([(1.9, 10.6, 12.2), (0.0, 10.6, 26.0), (-1.3, 10.8, EXP_OLED_Z)], W_ORG, "Wire_3V3_to_OLED")
add_wire([(-4.8, -4.6, 12.2), (0.5, 5.0, 26.0), (1.3, 10.8, EXP_OLED_Z)], W_YEL, "Wire_SCL_to_OLED")
add_wire([(-7.0, -4.6, 12.2), (2.5, 5.0, 26.0), (3.8, 10.8, EXP_OLED_Z)], W_GRN, "Wire_SDA_to_OLED")

# MPU-6050 I2C wires
add_wire([(-4.8, -4.6, 12.2), (-1.0, -4.0, 15.5), (2.0, -2.9, 18.0)], W_YEL, "Wire_SCL_to_MPU")
add_wire([(-7.0, -4.6, 12.2), (-2.0, -5.0, 15.5), (4.0, -2.9, 18.0)], W_GRN, "Wire_SDA_to_MPU")

part = Compound(children=solids)
