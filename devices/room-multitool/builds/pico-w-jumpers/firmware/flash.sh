#!/bin/sh
# Reflash a running IoTCraft room multitool without pressing BOOTSEL: opening its serial port at 1200 baud reboots it into the
# USB bootloader, then the image is copied to the RPI-RP2 drive (macOS: /Volumes, Linux: set RP2=/media/.../RPI-RP2).
#   sh flash.sh PORT [image]        PORT: the Pico's serial port (ls /dev/cu.usbmodem*); image: build/room-multitool-full.uf2
#                                   (bootloader + application). No default port: on a bench with several boards the
#                                   first one found is often the wrong one.
set -eu
cd "$(dirname "$0")"
IMG=${2:-build/room-multitool-full.uf2}
RP2=${RP2:-/Volumes/RPI-RP2}
if [ ! -d "$RP2" ]; then
  PORT=${1:?name the Pico's serial port: sh flash.sh /dev/cu.usbmodemXXXX}
  python3 -I -c "import os, sys, termios
fd = os.open(sys.argv[1], os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
a = termios.tcgetattr(fd); a[4] = a[5] = termios.B1200; termios.tcsetattr(fd, termios.TCSANOW, a); os.close(fd)" "$PORT"
  for i in 1 2 3 4 5 6 7 8 9 10; do [ -d "$RP2" ] && break; sleep 1; done
fi
cp "$IMG" "$RP2/"
echo "flashed $IMG"
