# Room multitool · Pico W on jumper wires: connections

Made from [wiring.toml](wiring.toml) with Hardcraft wiring 1, 2026-12-10. Do not edit: change wiring.toml and run the tool again.

| Net | Wire | Controller | Modules |
|---|---|---|---|
| IRTX_5V | red | 39 VSYS | IR out 5V |
| IRTX_GND | black | 38 GND | IR out GND |
| IR_TX | purple | 34 GP28 | IR out SIG |
| RADAR_5V | red | 40 VBUS | Radar VCC |
| RADAR_GND | black | 33 AGND | Radar GND |
| RADAR_RX | white | 32 GP27 | Radar TX |
| RADAR_TX | green | 31 GP26 | Radar RX |
| MIC_PWR | orange | 29 GP22 | Microphone 3V |
| MIC_GND | black | 28 GND | Microphone GND |
| I2S_BCLK | yellow | 27 GP21 | Microphone BCLK |
| I2S_DATA | white | 26 GP20 | Microphone DOUT |
| I2S_LRCL | brown | 25 GP19 | Microphone LRCL |
| MIC_SEL | purple | 24 GP18 | Microphone SEL |
| BME_PWR | orange | 4 GP2 | BME280 VIN |
| BME_GND | black | 3 GND | BME280 GND |
| BME_SCL | yellow | 2 GP1 | BME280 SCL |
| BME_SDA | blue | 1 GP0 | BME280 SDA |
| BH_GND | black (qwiic cable) | 8 GND | BH1750 GND (black in its Qwiic cable) |
| BH_PWR | red (qwiic cable) | 7 GP5 | BH1750 V+ (red in its Qwiic cable) |
| BH_SDA | blue (qwiic cable) | 6 GP4 | BH1750 SDA (blue in its Qwiic cable) |
| BH_SCL | yellow (qwiic cable) | 5 GP3 | BH1750 SCL (yellow in its Qwiic cable) |
| SHT_SCL | yellow (grove cable) | 16 GP12 | SHT40 SCL (yellow in its Grove cable) |
| SHT_SDA | white (grove cable) | 15 GP11 | SHT40 SDA (white in its Grove cable) |
| SHT_PWR | red (grove cable) | 14 GP10 | SHT40 VCC (red in its Grove cable) |
| SHT_GND | black (grove cable) | 13 GND | SHT40 GND (black in its Grove cable) |
| IR_RX | grey | 19 GP14 | IR in OUT |
| IRRX_GND | black | 18 GND | IR in GND |
| IRRX_PWR | orange | 17 GP13 | IR in VS |

## Parts

| Part | Module | Pin order |
|---|---|---|
| Pico W | Pico W (Raspberry Pi SC0918) | maker's documentation |
| IR out | IR transmitter | checked on a module |
| Radar | LD2410C (Hi-Link HLK-LD2410C) | **not checked** |
| Microphone | ICS-43434 I2S mic (Adafruit 6049) | **not checked** |
| BME280 | GY-BME280 (unbranded) | **not checked** |
| BH1750 | BH1750 STEMMA QT (Adafruit 4681) | maker's documentation |
| SHT40 | Grove SHT40 (Seeed Studio 101021032) | checked on a module |
| IR in | TSOP38238 (Vishay TSOP38238) | maker's documentation |

## Checks

- **Check:** Radar: pin order not checked against a real module (pin order from memory of the maker's manual; check the header's print). Check the print, then set verified
- **Check:** Microphone: pin order not checked against a real module (header order not yet read from the maker's pinout page; check the print). Check the print, then set verified
- **Check:** BME280: pin order not checked against a real module (pin order as printed on the usual 4-pin version; check yours). Check the print, then set verified
- Female-to-female jumpers; the Grove and Qwiic modules need a cable with loose female ends.
- Keep the SHT40 below or beside the Pico, never above it: the Pico on Wi-Fi and the radar warm the air around them.
- Keep wires off the Pico W's antenna end (the end away from the USB connector).
- LD2410C OUT is left open
