# Proximity Alarm — ESP32 + HC-SR04 + ILI9341 TFT

Color-coded proximity alarm built on ESP32. An HC-SR04 ultrasonic sensor measures distance and displays a live bar graph on a 2.8" ILI9341 TFT display. A buzzer triggers at configurable distance thresholds.

## Features

- Live distance readout on TFT (color-coded: green → yellow → red)
- Three zones: CLEAR (>100cm), CAUTION (30–100cm), ALARM (<30cm)
- Non-blocking buzzer — fast beep in alarm zone, slow in caution
- Fully tunable thresholds via `#define` constants

## Hardware

| Component | Details |
|---|---|
| ESP32-WROOM-32D | HiLetgo 38-pin |
| ILI9341 2.8" TFT | 240×320 SPI v1.2 |
| HC-SR04 | Ultrasonic distance sensor |
| Buzzer (TMB12A05) | Via NPN transistor (GPIO 14) |

## Wiring

### HC-SR04 → ESP32
| HC-SR04 | ESP32 |
|---|---|
| VCC | 5V |
| GND | GND |
| TRIG | GPIO 13 |
| ECHO | GPIO 12 |

> Note: ECHO outputs 5V — add a 1kΩ + 2kΩ voltage divider to protect the ESP32 GPIO.

### ILI9341 TFT → ESP32
| TFT Pin | ESP32 |
|---|---|
| VCC | 3.3V |
| GND | GND |
| CS | GPIO 15 |
| DC | GPIO 32 |
| RST | GPIO 4 |
| MOSI | GPIO 23 |
| SCK | GPIO 18 |
| MISO | GPIO 19 |
| LED | 3.3V |

### Buzzer → ESP32
```
GPIO 14 → 1kΩ → NPN Base
NPN Collector → Buzzer(−)
Buzzer(+) → 5V
NPN Emitter → GND
```

## Library

- [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) by Bodmer

**User_Setup.h configuration:**
```cpp
#define ILI9341_DRIVER
#define TFT_CS   15
#define TFT_DC   32
#define TFT_RST   4
#define TFT_MOSI 23
#define TFT_SCLK 18
#define TFT_MISO 19
#define SPI_FREQUENCY 40000000
```

## Arduino IDE Settings

| Setting | Value |
|---|---|
| Board | ESP32 Dev Module |
| Partition | Default |
| Core version | 3.3.5 |

## Tunable Constants

| Constant | Default | Description |
|---|---|---|
| `ALARM_DIST` | 30 | cm — red zone, fast buzzer |
| `CAUTION_DIST` | 100 | cm — yellow zone, slow buzzer |
| `MAX_DIST` | 200 | cm — display cap |
