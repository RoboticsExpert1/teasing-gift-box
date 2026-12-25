# Teasing Gift Box

[English](README.md) | [한국어](README.ko.md)

<p align="center"><a href="https://youtu.be/dF24eWLKjE8"><img src="https://img.youtube.com/vi/dF24eWLKjE8/maxresdefault.jpg" width="720" alt="Watch the video"></a></p>

<p align="center"><img src="media/demo.gif" width="400" alt="A hand reaches for the gift and the lid snaps shut"></p>

> **Assembly guide included.** The video shows the parts, the assembly, the wiring and how the code works. The written step-by-step guide is below: [Printing](#printing) · [Wiring](#wiring) · [Assembly](#assembly) · [Upload](#upload) · [First power-on](#first-power-on)

> **STL files are also on GrabCAD.** The same print files will be posted there (link coming soon). You can also get them from [3D Model](3D%20Model) in this repository.

> **Subtitles in 21 languages.** Turn on CC in the video and pick your language: 한국어 (Korean), Dutch, German, Russian, Vietnamese, Bengali, Spanish, Arabic, English, Ukrainian, Italian, Indonesian, Japanese, Chinese (Traditional), Thai, Turkish, Portuguese, Polish, French, Filipino, Hindi.

A gift box that will not let you take the gift. The lid stays open, and when your hand comes close it shuts. A far hand gets a slow close, a near hand gets a snap. One second later it opens again and waits for the next try.

- 1 stepper motor (28BYJ-48), 1 ultrasonic sensor (HC-SR04), 1 Arduino Uno
- 10 printed parts, about 97 g of filament, no supports
- 7 bolts (M4×6), no nuts
- Box size: 74 × 108 × 70 mm without the lid

## How it works

1. **The eyes are the sensor.** The HC-SR04 sits inside the box on a 45° slope and looks up through the opening. Its two transducers are the eyes.
2. **The motor moves the lid directly.** A crank on the motor shaft has a pin that rides in a fork under the lid. The motor both opens and closes the lid. Nothing relies on gravity or a spring.
3. **Distance sets the speed.** A hand within 30 cm starts the lid closing slowly. The closer the hand, the faster it goes. Under 9 cm it shuts at top speed.
4. **If you pull back, it reopens.** If the hand leaves while the lid is still closing, the lid goes back up. If the hand returns, it closes again.
5. **It reopens in one of four ways**, chosen at random: straight open, a peek first, a slow creep, or a rattle of the lid before opening.

## Files

| File | What it is |
|---|---|
| [English/santa_box/santa_box.ino](English/santa_box/santa_box.ino) | Arduino sketch, English comments. No extra libraries. |
| [English/BOM.md](English/BOM.md) | Full parts list with print weights and times |
| [3D Model](3D%20Model) | 10 STL files and one STEP file |

## Printing

- 0.24 mm layers, 2 walls, 15% infill, PLA, no supports.
- The STL files are already oriented for printing.
- Red about 73 g, white about 20 g, any third colour about 4 g. About 2 h 47 min in total. These are slicer estimates for one printer, so yours will differ.

| File | Part | Colour |
|---|---|---|
| 01_body_red.stl | Body | Red |
| 02_base_red.stl | Base | Red |
| 03_front_panel_red.stl | Front panel with snowflake cut-outs | Red |
| 04_bow_red.stl | Bow | Red |
| 05_plugs_x2_red.stl | 2 plugs for the side holes | Red |
| 06_lid_white.stl | Lid | White |
| 07_crank_white.stl | Crank | White |
| 08_liner_white.stl | Liner behind the front panel | White |
| 09_eyes_white.stl | Eye plate | White |
| 10_bait_gift_pink.stl | The bait gift | Any colour |

## Wiring

| HC-SR04 | Arduino Uno |
|---|---|
| VCC | 5V |
| GND | GND |
| TRIG | D2 |
| ECHO | D3 |

| ULN2003 board | Arduino Uno |
|---|---|
| IN1 | D8 |
| IN2 | D9 |
| IN3 | D10 |
| IN4 | D11 |
| + | 5V |
| − | GND |

The Uno has one 5V pin, and both the sensor and the driver need it. Use a mini breadboard or a splice connector to share it. The Uno and the driver board stay outside the box. The wires leave through the slot at the bottom of the back wall.

## Assembly

1. Push the eye plate into the hole in the slope, then insert the sensor from behind. A dab of hot glue holds the sensor.
2. Hold the crank in place, slide the motor shaft into it from the side, then fix the motor with 2 bolts. The hex key goes in through the two holes in the side wall.
3. Push the 2 plugs into those side holes.
4. Stack the front panel on the liner and slide both in from below.
5. Fix the base with 2 bolts.
6. Fix the bow to the lid with 1 bolt from below. Push the short piece of filament into its hole so the bow cannot turn.
7. Lower the lid from above so its fork catches the crank pin, then fit the 2 hinge bolts. Stop turning when a hinge bolt touches the bottom of its hole. If you tighten further, the lid cannot swing.
8. Drop the bait gift into the box.

🧲 **Tip: use magnetic bolts for the motor.** The motor bolts are the fiddly part of the build, and magnetic bolts make them much easier to place.

If the crank pin and the fork do not line up, open the Serial Monitor and send `j-10` or `j10` to turn the motor a little.

## Upload

1. Open `English/santa_box/santa_box.ino` in the Arduino IDE.
2. Select **Arduino Uno** and your port.
3. Upload. The sketch uses no extra libraries.

## First power-on

1. **Open the lid fully by hand, then power on.** The position at power-on becomes zero (fully open).
2. The box closes once and then opens step by step while it measures its surroundings. Keep your hands away for about 8 seconds.
3. When the Serial Monitor prints `ready`, try to take the gift.

## Setting zero

If the lid opens too little or too much, open the Serial Monitor at 115200 baud and send:

| Send | What it does |
|---|---|
| `+` | Lid up 1° (you can send several at once, like `++++`) |
| `-` | Lid down 1° |
| `z` | Make this position zero (fully open). The box re-measures and runs again. |
| `p` | Print the current angle |
| `b` | Re-measure the surroundings and run again |
| `o` / `c` | Open / close |
| `d` | Turn the distance print on or off |

Zero is not saved. Every time you power on, the position at that moment becomes zero.

## Tunables

All of these are at the top of the sketch.

| Name | Default | Meaning |
|---|---|---|
| `DIR` | 1 | Set to -1 if `+` makes the lid go down |
| `CLOSE_DEG` | 30 | How far the crank turns to close |
| `OPEN_DEG` | 50 | How far the crank turns to open. It is larger than `CLOSE_DEG` to take up the backlash in the motor gears and the fork. |
| `FAR_CM` | 30 | The lid starts closing when a hand is within this distance |
| `NEAR_CM` | 9 | Closer than this, the lid shuts at top speed |
| `W_SLOW` / `W_FAST` | 8 / 200 | Lid speed at `FAR_CM` and at `NEAR_CM`, in degrees per second |
| `WAIT_MIN` / `WAIT_MAX` | 1000 / 1000 | Time the lid stays shut before it reopens, in ms |
| `MERCY_AFTER` | 0 | 0 never lets you win. Set it to 8 and the box lets you take the gift once after 8 teases. |
| `HOLD_OPEN` | false | Set to true if the open lid sags by itself. The motor then stays powered and gets warm. |

## Troubleshooting

| What you see | What to try |
|---|---|
| The lid moves the wrong way | Set `DIR` to -1 |
| The motor hums but does not turn | Raise `SP_MIN_DN` and `SP_MIN_UP` |
| After each cycle the lid opens a little less | Raise `OPEN_DEG` |
| The crank pin slips out of the fork when closing | Lower `CLOSE_DEG` |
| The box does not notice your hand | Send `d` to print the distance, then adjust `FAR_CM` and `NEAR_CM` |
| `! something is right above the box` appears | Remove whatever is above the box and send `b` |

The backlash differs from motor to motor, so expect to adjust `CLOSE_DEG` and `OPEN_DEG` for your own build.

## Video

YouTube: https://youtu.be/dF24eWLKjE8

## License

[LSC Personal Use License v1.1](LICENSE.en.md) (Korean original: [LICENSE](LICENSE)). Free for personal, non-commercial use. Company or institutional use, redistribution, and publishing content made with these files need prior written permission (section 3-1).
