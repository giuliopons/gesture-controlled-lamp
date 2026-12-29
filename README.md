# Gesture controlled lamp

A bedside reading lamp you switch on, dim and switch off by holding your hand in front of it, without touching anything. It uses an Arduino Nano compatible board and a time-of-flight distance sensor.

<img src="images/lamp.png" alt="Black 3D printed lamp on a bedside table, switched off on the left and on at the right, with the distance sensor between the two uprights" width="700">

The full story of the build is on my blog (in Italian): [Lampada da comodino gesture controlled con Arduino Nano e sensore TOF](https://www.barattalo.it/making/lampada-da-comodino-gesture-controlled-con-arduino-nano-e-sensore-tof/)

## How to use it

Hold your hand still in front of the sensor for half a second. The distance sets the light:

| Hand distance | Light |
|---|---|
| under 15 cm | off |
| 15 to 45 cm | dimmer: the farther the hand, the brighter the light |
| 45 to 60 cm | full |
| over 60 cm | ignored |

When you take your hand away, the light stays as you left it. A hand that just passes by changes nothing.

If the lamp blinks once every two seconds at power-on, the sensor is not responding: check its wiring.

**Known limit:** the sensor can't tell a hand from a book. Any object left still within 60 cm of the sensor sets the light too.

## Parts

- Supermini Nano, or another ATmega328P Arduino Nano
- VL53L0X time-of-flight sensor (VL53LXX-V2 module)
- 12 V LED spotlight, 2.7 W, GU5.3
- IRLZ44N MOSFET (logic level, so 5 V on the gate is enough)
- 220 ohm resistor
- 12 V 2 A power supply
- 12 V to 5 V buck converter
- 3D printed parts, in [3d-files](3d-files)

## Wiring

![Wiring diagram: power supply, buck converter, Supermini Nano, MOSFET, spotlight and distance sensor](images/wiring.png)

Buck converters differ: before connecting yours, check the IN, OUT, + and - markings on the board, and measure 5 V at the output.

| From | To |
|---|---|
| Nano D9 | MOSFET gate, through the 220 ohm resistor |
| MOSFET drain | spotlight, negative side |
| MOSFET source | GND |
| +12 V | spotlight, positive side, and buck converter input |
| Buck converter 5 V output | Nano 5V and sensor VIN |
| Nano A4 | sensor SDA |
| Nano A5 | sensor SCL |

All the grounds are connected together. The light must stay on pin 9, because the code drives Timer1 directly.

## Firmware

The project is built with [PlatformIO](https://platformio.org/), which downloads the sensor library by itself:

```
pio run -t upload
```

The Supermini Nano has the old bootloader. If your Nano has the new one, change `board` to `nanoatmega328new` in `platformio.ini`.

To adjust the lamp, change the constants at the top of [src/main.cpp](src/main.cpp):

| Constant | Meaning |
|---|---|
| `OFF_MAX`, `ON_MIN`, `MAX` | limits of the off, dimmer and full light zones, in mm |
| `STILL_MM`, `STILL_MS` | how still the hand must be, and for how long |
| `STEP_MS` | fade speed: 8 means about 2 seconds from off to full light |
| `PWM_MIN` | lowest light level |

## 3D printed parts

The files are in millimetres and have Italian names. Print one of each, except the foot.

| File | Part |
|---|---|
| `lampada-testa.stl` | head |
| `lampada-coperchio.stl` | head cover |
| `lampada-schermo.stl` | screen (optional) |
| `lampada-staffa.stl` | bracket |
| `lampada-montante-1.stl` | left upright, seen from the front |
| `lampada-montante-2-speculare.stl` | right upright, mirrored, with the cable channel |
| `lampada-distanziale.stl` | spacer |
| `lampada-piede.stl` | foot: **print two** |

The sensor sits between the two uprights, with its pins at the top. Its seat is made for a 25 x 10.8 mm board: measure yours before printing.

## Credits

The 3D parts are based on [this lamp](https://www.thingiverse.com/thing:4179301) by **seabirdhh** on Thingiverse, licensed under [Creative Commons - Attribution](https://creativecommons.org/licenses/by/4.0/). Changes from the original: the head has been modified and the uprights have a seat for the distance sensor.

## License

- **Code:** [MIT license](LICENSE).
- **3D printed parts:** [Creative Commons - Attribution](https://creativecommons.org/licenses/by/4.0/), like the original. If you share them, credit seabirdhh too.
