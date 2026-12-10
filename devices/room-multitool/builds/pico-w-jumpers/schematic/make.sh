#!/bin/sh
# Made by Hardcraft wiring from wiring.toml: the schematic, one pcbcraft command at a time.
set -e
rm -f room-multitool-pico-w.kicad_sch
pcbcraft schematic new room-multitool-pico-w.kicad_sch --title 'Room multitool · Pico W on jumper wires'
pcbcraft schematic style room-multitool-pico-w.kicad_sch --set power=labels
pcbcraft schematic add room-multitool-pico-w.kicad_sch 'MCU_Module:RaspberryPi_Pico_W' --at '148,105' --ref U1 --value 'Pico W'
pcbcraft schematic add room-multitool-pico-w.kicad_sch 'Connector:Conn_01x04_Pin' --at '70,88.90' --ref J1 --value BME280 --field Module=gy-bme280 --footprint 'Connector_PinHeader_2.54mm:PinHeader_1x04_P2.54mm_Vertical'
pcbcraft schematic add room-multitool-pico-w.kicad_sch 'Connector:Conn_01x04_Pin' --at '70,106.68' --ref J2 --value BH1750 --field Module=adafruit-bh1750 --footprint 'Connector_PinHeader_2.54mm:PinHeader_1x04_P2.54mm_Vertical'
pcbcraft schematic add room-multitool-pico-w.kicad_sch 'Connector:Conn_01x04_Pin' --at '70,124.46' --ref J3 --value SHT40 --field Module=seeed-grove-sht40 --footprint 'Connector_PinHeader_2.54mm:PinHeader_1x04_P2.54mm_Vertical'
pcbcraft schematic add room-multitool-pico-w.kicad_sch 'Connector:Conn_01x03_Pin' --at '70,142.24' --ref J4 --value 'IR in' --field Module=vishay-tsop38238 --footprint 'Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical'
pcbcraft schematic add room-multitool-pico-w.kicad_sch 'Connector:Conn_01x06_Pin' --at '226,96.52' --ref J5 --value Microphone --field Module=adafruit-ics43434 --footprint 'Connector_PinHeader_2.54mm:PinHeader_1x06_P2.54mm_Vertical' --mirror y
pcbcraft schematic add room-multitool-pico-w.kicad_sch 'Connector:Conn_01x05_Pin' --at '226,119.38' --ref J6 --value Radar --field Module=hilink-ld2410c --footprint 'Connector_PinHeader_2.54mm:PinHeader_1x05_P2.54mm_Vertical' --mirror y
pcbcraft schematic add room-multitool-pico-w.kicad_sch 'Connector:Conn_01x03_Pin' --at '226,139.70' --ref J7 --value 'IR out' --field Module=hardcraft-ir-tx --footprint 'Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical' --mirror y
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.39 J7.1 --net VSYS --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.38 J7.2 --net GND --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.34 J7.3 --net IR_TX --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.40 J6.1 --net VBUS --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.33 J6.2 --net GND --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.32 J6.3 --net RADAR_RX --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.31 J6.4 --net RADAR_TX --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.29 J5.1 --net MIC_PWR --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.28 J5.2 --net GND --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.27 J5.3 --net I2S_BCLK --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.26 J5.4 --net I2S_DATA --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.25 J5.5 --net I2S_LRCL --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.24 J5.6 --net MIC_SEL --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.4 J1.1 --net BME_PWR --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.3 J1.2 --net GND --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.2 J1.3 --net BME_SCL --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.1 J1.4 --net BME_SDA --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.8 J2.1 --net GND --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.7 J2.2 --net BH_PWR --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.6 J2.3 --net BH_SDA --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.5 J2.4 --net BH_SCL --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.16 J3.1 --net SHT_SCL --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.15 J3.2 --net SHT_SDA --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.14 J3.3 --net SHT_PWR --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.13 J3.4 --net GND --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.19 J4.1 --net IR_RX --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.18 J4.2 --net GND --as labels
pcbcraft schematic connect room-multitool-pico-w.kicad_sch U1.17 J4.3 --net IRRX_PWR --as labels
pcbcraft schematic noconnect room-multitool-pico-w.kicad_sch U1.37 U1.36 U1.35 U1.30 U1.22 U1.21 U1.9 U1.10 U1.11 U1.12 U1.20 J6.5
pcbcraft schematic text room-multitool-pico-w.kicad_sch 'Ready-made modules on jumper wires: each J is a module's own connector (see wiring.svg). Made from wiring.toml by Hardcraft wiring.' --at '20,160' --size 2
