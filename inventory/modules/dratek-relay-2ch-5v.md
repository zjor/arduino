# 2-channel 5 V relay module (dratek.cz)

Two relays with optocoupler inputs. Active low: input LOW = relay on.

## Identity

| | |
|---|---|
| Shop | dratek.cz, product code 1500636006 (page 834) |
| Relays | 2 x Songle SRD-05VDC-SL-C |
| Optocouplers | 817C |

## Specs

| | |
|---|---|
| Supply | 5 V. With 3.3 V the relay does not click (bench test, 2026-12-28) |
| Input current | 15-20 mA (shop); not measured |
| Coil current | about 70 mA per relay (typical value, not measured) |
| Contact rating, shop | 5 A at 49 V AC or 30 V DC |
| Contact rating, printed on the relay | 10 A at 250 V AC or 30 V DC |

The two ratings conflict. Use the lower one, and do not switch mains voltage.

## Top view

Pin headers down, screw terminals up.

```
      +-------------------------------------+
      | ( )   +---+---+---+---+---+---+ ( ) |
      |       | o | o | o | o | o | o |     |
      |       +---+---+---+---+---+---+     |
      |       \_ relay 1 _/\_ relay 2 _/    |  middle screw = COM (usual)
      |      +-----------+ +-----------+    |
      |      | SRD-05VDC | | SRD-05VDC |    |
      |      |  relay 1  | |  relay 2  |    |
      |      +-----------+ +-----------+    |
      | [LED IN1]   [817C] [817C]  [LED IN2]|
      |                                     |
      |  [o===o]  o         o   o   o   o   |
      |   |   |   |         |   |   |   |   |
      +---|---|---|---------|---|---|---|---+
         JD- VCC GND       GND IN1 IN2 VCC
         VCC

      [o===o] = jumper between JD-VCC and VCC
      ( )     = mounting hole
```

## Pinout

| Pin | Meaning |
|---|---|
| IN1, IN2 | Control inputs. LOW = relay on. HIGH or open = relay off |
| VCC (both headers) | 5 V for the control side (optocoupler LEDs) |
| JD-VCC | 5 V for the relay coils |
| GND (both headers) | Ground |

Screw terminals, per relay:

| Contact | Relay off | Relay on |
|---|---|---|
| COM-NO | open | closed |
| COM-NC | closed | open |

The shop photo shows no NO/NC labels. Find them with a multimeter while the module has
no power and no load: COM-NC beeps.

## Jumper

| Jumper | Effect |
|---|---|
| On | Coils and control side share one 5 V supply |
| Off | Coils can have their own 5 V supply on JD-VCC |

## Wiring to an ESP32 (tested 2026-12-29 with a 12 V LED strip)

Jumper off, two isolated 5 V supplies, separate grounds:

```
Supply A 5V (+) --+--> ESP32 board 5 V input
                  +--> VCC     (4-pin header)
Supply A (-) --------> ESP32 GND
ESP32 GPIO ----------> IN1

Supply B 5V (+) -----> JD-VCC
Supply B (-) --------> GND     (3-pin header)
```

- **VCC needs 5 V.** With VCC on the ESP32 3V3 pin and 5 V on JD-VCC, the LED blinks
  but the relay does not click.
- **Do not connect the ESP32 3V3 pin to VCC.** 5 V would reach the 3.3 V rail.
- **The relay releases** with GPIO HIGH at 3.3 V, and the LED goes fully dark.
- **Small margin on the GPIO:** open IN1 measures 3.3 V. For a permanent device, use an
  NPN or logic-level MOSFET between the GPIO and IN1. This inverts the logic.
- **[ESP32-LPKit](../boards/laskakit-esp32-lpkit-wrover-e.md):** its VCC pin is an input,
  so it cannot supply this module.
- **At boot:** set the GPIO HIGH before you make it an output, so the relay does not click.
- **Mains loads:** use this module only to switch the coil of a certified relay or contactor.

## Sources

- [Shop page](https://dratek.cz/arduino-platforma/834-arduino-rele-2-kanaly.html): code, ratings, photo. No schematic.
- Bench test by hand, 2026-12-28: `IN1` with 3.3 V and 5 V supply. Jumper position not recorded.
- [Envistia guide](https://envistiamall.com/blogs/learn/2-channel-5v-spdt-relay-module-with-optocoupler-user-guide): similar module, jumper and active-low input
