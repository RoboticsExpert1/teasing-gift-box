# Teasing Gift Box: Bill of Materials

[한국어](../Korean/BOM.md) · [Back to the guide](../README.md)

## 1. Printed parts

Print settings: 0.24 mm layers, 2 walls, 15% infill, PLA, no supports. The STL files in [3D Model](../3D%20Model) are already oriented for printing.

| No. | File | Part | Colour | Qty | Weight | Time |
|---|---|---|---|---|---|---|
| P1 | 01_body_red.stl | Body | Red | 1 | 53.1 g | 83 min |
| P2 | 02_base_red.stl | Base | Red | 1 | 13.0 g | 18 min |
| P3 | 03_front_panel_red.stl | Front panel | Red | 1 | 4.1 g | 12 min |
| P4 | 04_bow_red.stl | Bow | Red | 1 | 2.1 g | 7 min |
| P5 | 05_plugs_x2_red.stl | Plug | Red | 2 (both in one file) | 0.3 g (both) | 2 min |
| P6 | 06_lid_white.stl | Lid | White | 1 | 11.5 g | 21 min |
| P7 | 07_crank_white.stl | Crank | White | 1 | 1.9 g | 6 min |
| P8 | 08_liner_white.stl | Liner | White | 1 | 5.2 g | 7 min |
| P9 | 09_eyes_white.stl | Eye plate | White | 1 | 0.9 g | 3 min |
| P10 | 10_bait_gift_pink.stl | Bait gift | Pink (any colour) | 1 | 4.2 g | 10 min |

Filament total: red about 73 g, white about 20 g, pink about 4 g, about 97 g in all.
Print time total: about 167 min (2 h 47 min).

Weights and times are Bambu Studio estimates for a P2S at the stock 0.24 mm profile, one part at a time. Bed preparation (heating, calibration) is not included. Your printer and settings will change the numbers.

## 2. Electronics

| No. | Part | Spec | Qty | Used for |
|---|---|---|---|---|
| E1 | Stepper motor | 28BYJ-48, 5 V | 1 | Moves the lid |
| E2 | Motor driver | ULN2003 board | 1 | Drives the motor |
| E3 | Ultrasonic sensor | HC-SR04 | 1 | Measures the distance to your hand |
| E4 | Arduino | Uno (stays outside the box) | 1 | Control |
| E5 | USB cable | For the Uno | 1 | Upload and 5 V power |
| E6 | Jumper wires | Female-to-male | 10 | Sensor 4, driver signals 4, driver power 2 |
| E7 | 5 V splitter | Mini breadboard or splice connector | 1 | The Uno has one 5 V pin, shared by the sensor and the driver |

## 3. Fasteners

| No. | Part | Spec | Qty | Used for |
|---|---|---|---|---|
| F1 | Bolt | M4 × 6 | 7 | Motor 2, lid hinge 2, base 2, bow 1 |
| F2 | Pin | A 2.5 mm piece of 1.75 mm filament | 1 | Stops the bow from turning |

No nuts. The bolts thread straight into the plastic.

🧲 Magnetic bolts are recommended for the motor. The motor bolts are the fiddly part of the build.

## 4. Tools

- Hex key that fits your M4 bolts
- Hot glue gun (one dab to hold the sensor)
- Flush cutters (to cut the filament pin)

## 5. Wiring

- HC-SR04: VCC → 5V, GND → GND, TRIG → D2, ECHO → D3
- ULN2003: IN1 → D8, IN2 → D9, IN3 → D10, IN4 → D11, + → 5V, − → GND
