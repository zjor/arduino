# LaskaKit ESP32-LPKit WROVER-E

Low-power ESP32 board with a Li-ion charger. The same PCB is also sold with an
ESP32-WROOM-32E module, and most LaskaKit documents describe that version.

## Identity

| | |
|---|---|
| Board | LaskaKit ESP32-LPKit WROVER-E, PCB antenna |
| Product code | DD100057E (discontinued) |
| Module | ESP32-WROVER-E, probably -N16R8 (from the listed memory sizes) |
| PCB revision | **to confirm**: printed on the bottom, e.g. `ver2.3` |

## Specs

| | |
|---|---|
| Flash / PSRAM | 16 MB / 8 MB |
| Logic level | 3.3 V |
| Input voltage | 3.7-8 V (shop listing) |
| Regulator | HT7833, 3.3 V |
| Charger | TP4054; `CH_CURRENT` jumper on the bottom: 0.26 A, 0.4 A or both |
| Deep sleep | about 7 uA (shop figure for the WROOM version) |
| Size | 62 x 25.5 mm (WROOM version) |

## Top view

Antenna up, USB-C down. Labels next to the pins are the ones printed on the board.

```
                 +---------------------+
                 |  ~~~ antenna ~~~    |
             +---+---------------------+---+
        3V3  | o 3V3  +-----------+  GND o |  GND
         EN  | o EN   |           |   23 o |  GPIO23  VSPI MOSI
     GPIO36  | o VP   |   ESP32   |   22 o |  GPIO22  I2C SCL
     GPIO39  | o VN   |  WROVER-E |   TX o |  GPIO1   UART0 TX
     GPIO34  | o 34   |           |   RX o |  GPIO3   UART0 RX
     GPIO35  | o 35   |           |   21 o |  GPIO21  I2C SDA
     GPIO32  | o 32   |           |  GND o |  GND
     GPIO33  | o 33   |           |   19 o |  GPIO19  VSPI MISO
     GPIO25  | o 25   |           |   18 o |  GPIO18  VSPI SCK
     GPIO26  | o 26   +-----------+    5 o |  GPIO5   VSPI CS
     GPIO27  | o 27                   17 o |  not connected (!)
     GPIO14  | o 14  [FLASH] [RESET]  16 o |  not connected (!)
     GPIO12  | o 12                    4 o |  GPIO4
        GND  | o GND                   0 o |  GPIO0
     GPIO13  | o 13                    2 o |  GPIO2
        VCC  | o VCC                  15 o |  GPIO15
             |                             |
             | [uSup I2C]        [BATTERY] |
             |                             |
             | ( )       +-------+     ( ) |
             +-----------| USB-C |---------+
                         +-------+
                     power/charging only
```

## Pinout

Left side, top to bottom:

| Label | GPIO | ADC | Touch | Other | Notes |
|---|---|---|---|---|---|
| 3V3 | - | | | | 3.3 V output of the regulator |
| EN | - | | | | reset, active low |
| VP | 36 | ADC1_0 | | | input only |
| VN | 39 | ADC1_3 | | | input only |
| 34 | 34 | ADC1_6 | | | input only; battery divider if the `ADC` jumper is closed |
| 35 | 35 | ADC1_7 | | | input only |
| 32 | 32 | ADC1_4 | T9 | XTAL_32K_P | |
| 33 | 33 | ADC1_5 | T8 | XTAL_32K_N | |
| 25 | 25 | ADC2_8 | | DAC1 | |
| 26 | 26 | ADC2_9 | | DAC2 | |
| 27 | 27 | ADC2_7 | T7 | | |
| 14 | 14 | ADC2_6 | T6 | HSPI SCK | |
| 12 | 12 | ADC2_5 | T5 | HSPI MISO | boot pin: must be low at reset |
| GND | - | | | | |
| 13 | 13 | ADC2_4 | T4 | HSPI MOSI | |
| VCC | - | | | | power **input** through a diode, not a 5 V output |

Right side, top to bottom:

| Label | GPIO | ADC | Touch | Other | Notes |
|---|---|---|---|---|---|
| GND | - | | | | |
| 23 | 23 | | | VSPI MOSI | |
| 22 | 22 | | | I2C SCL | also on uSup |
| TX | 1 | | | UART0 TX | used by the programmer |
| RX | 3 | | | UART0 RX | used by the programmer |
| 21 | 21 | | | I2C SDA | also on uSup |
| GND | - | | | | |
| 19 | 19 | | | VSPI MISO | |
| 18 | 18 | | | VSPI SCK | |
| 5 | 5 | | | VSPI CS | boot pin |
| 17 | - | | | | **not connected on WROVER-E** |
| 16 | - | | | | **not connected on WROVER-E** |
| 4 | 4 | ADC2_0 | T0 | | |
| 0 | 0 | ADC2_1 | T1 | | boot pin: low at reset = flash mode; FLASH button |
| 2 | 2 | ADC2_2 | T2 | | boot pin: must be low or open to enter flash mode |
| 15 | 15 | ADC2_3 | T3 | HSPI CS | boot pin |

### Warnings

- **GPIO16 and GPIO17:** the module uses them for PSRAM. LaskaKit's pinout picture
  shows them as UART2, but that is only true for the WROOM version.
  Map UART2 to other pins, e.g. `Serial2.begin(9600, SERIAL_8N1, 26, 27)`.
- **GPIO12:** high at reset selects 1.8 V flash supply, so the board may not boot.
- **ADC2 pins:** `analogRead` does not work reliably while WiFi is on. Use ADC1 pins.

## Connectors

| Connector | Signals |
|---|---|
| uSup (Qwiic / Stemma QT pin order) | GND, 3.3 V, SDA (21), SCL (22) |
| BATTERY (JST-PH 2 mm) | one Li-ion cell; check the `+` mark on the board, wire colours differ |
| USB-C | power and charging only |
| PROGRAM (bottom) | 3V3, GND, RX, TX, DTR, RTS |

## Battery voltage

Close the `ADC` jumper to connect the divider to GPIO34. The ratio is the same for
rev 2.2 (100k/130k) and rev 2.3+ (1M/1.3M):

```cpp
float volts = analogReadMilliVolts(34) * 2.3 / 1.3 / 1000;
```

## Flashing

Needs an external 3.3 V USB-UART programmer on the PROGRAM connector, e.g. LaskaKit
CH9102 or CH340. With DTR and RTS connected, the board enters flash mode by itself.
Without them: hold FLASH, press and release RESET, release FLASH.

PlatformIO settings (not tested on this board yet):

```ini
[env:lpkit-wrover]
platform = espressif32
board = esp32dev
framework = arduino
board_upload.flash_size = 16MB
board_build.partitions = default_16MB.csv
build_flags = -DBOARD_HAS_PSRAM
```

## Sources

- [LaskaKit hardware repo](https://github.com/LaskaKit/ESP32-LPKit): schematic rev 2.4, pinout picture, `Version.md`
- [ESP32-WROVER-E datasheet](https://www.laskakit.cz/user/related_files/esp32-wrover-e_esp32-wrover-ie_datasheet_en.pdf)
- [Shop page](https://www.laskakit.cz/laskakit-esp32-lpkit-wrover-e-pcb-antenna): now opens the WROOM version.
  The WROVER-E code and memory sizes come from a search result for the old page.
