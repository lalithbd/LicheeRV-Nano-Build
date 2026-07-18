# OV5647 Camera Setup on LicheeRV Nano (SG2002)

## Current Status
- OV5647 sensor **initializes successfully** over I2C (`===OV5647 1080P 30fps 10bit LINE Init OK!===`)
- **No MIPI frames received** (VIDevFPS = 0)
- Root cause: **CAM_IO0 (pin 17) on the board drives MCLK signal to camera's Power Enable pin (pin 11)** — the OV5647 needs a steady HIGH on this pin to start streaming, but receives a 24MHz clock instead
- The OV5647 LED does NOT light up, confirming the sensor isn't streaming

## Hardware Setup
- Board: Sipeed LicheeRV Nano (SG2002, RISC-V C906B, 256MB DDR3)
- Camera: Raspberry Pi Camera v1 (OV5647, 5MP, 2-lane MIPI CSI)
- Cable: Raspberry Pi Zero 22-pin to 15-pin adapter ribbon (from Shopee)
- The OV5647 module has its own crystal oscillator (doesn't need external MCLK)

## Pinout Analysis

### LicheeRV Nano 22-pin CSI (from schematic, FPC3 connector):
| Pin | Signal |
|-----|--------|
| 1 | GND |
| 2-3 | MIPI_RX4 (N/P) |
| 4 | GND |
| 5-6 | MIPI_RX3 (N/P) |
| 7 | GND |
| 8-9 | MIPI_RX2 (N/P) |
| 10 | GND |
| 11-12 | MIPI_RX1 (N/P) |
| 13 | GND |
| 14-15 | MIPI_RX0 (N/P) |
| 16 | GND |
| 17 | CAM_IO0 (MCLK output, connected via R72 0R to MIPI4N) |
| 18 | CAM_IO1 (RESET) |
| 19 | GND |
| 20 | CAM_SCL |
| 21 | CAM_SDA |
| 22 | VDD3V3 |

### RPi Camera v1 (OV5647) 15-pin connector:
| Pin | Signal |
|-----|--------|
| 1 | GND |
| 2-3 | Data Lane 0 (N/P) |
| 4 | GND |
| 5-6 | Data Lane 1 (N/P) |
| 7 | GND |
| 8-9 | Clock Lane (N/P) |
| 10 | GND |
| 11 | Power Enable (needs HIGH to stream) |
| 12 | LED |
| 13 | SCL |
| 14 | SDA |
| 15 | 3.3V |

### Cable Mapping (Pi Zero 22→15 adapter):
- Board pin 2-3 (RX4) → Camera pin 2-3 (Data0)
- Board pin 5-6 (RX3) → Camera pin 5-6 (Data1)
- Board pin 8-9 (RX2) → Camera pin 8-9 (Clock)
- Board pin 17 (CAM_IO0/MCLK) → Camera pin 11 (Power Enable) ← **PROBLEM**
- Board pin 18 (CAM_IO1/RESET) → Camera pin 12 (LED)
- Board pin 20 (SCL) → Camera pin 13 (SCL) ✓
- Board pin 21 (SDA) → Camera pin 14 (SDA) ✓
- Board pin 22 (3.3V) → Camera pin 15 (3.3V) ✓

### Key Issue
- R73 on the board is **NC (Not Connected)** — CAM_IO0 is not connected to a general GPIO
- CAM_IO0 outputs MCLK (24MHz clock) via R72 to MIPI_RX4_N
- The OV5647 needs pin 11 to be steady HIGH, not a clock signal
- The GC4653 (Sipeed's camera) doesn't need this pin — it has internal power management

## Working sensor_cfg.ini for OV5647
```ini
[source]
dev_num = 1

[sensor]
name = OV_OV5647_MIPI_2M_30FPS_10BIT
bus_id = 4
sns_i2c_addr = 36
mipi_dev = 0
lane_id = 4, 3, 2, -1, -1
pn_swap = 0, 0, 0, 0, 0
mclk_en = 1
mclk = 1
```

## What's Left to Try
1. **Check if MCLK signal is enough** — the 24MHz square wave on pin 11 might register as HIGH on some OV5647 modules. Check if LED turns on during sensor_test.
2. **Hardware fix** — bridge pin 11 to pin 15 on the camera module (but must set `mclk_en = 0` first to avoid driving 3.3V back into the board's MCLK output, OR cut the trace to pin 11 on the camera PCB first)
3. **Try driving CAM_IO0 as GPIO HIGH** — find the pinmux register for CAM_IO0 and switch it from MCLK function to GPIO output HIGH
4. **Buy Sipeed GC4653 module** (~$14) — proven working, includes correct cable

## Build Configuration Changes Made

### Board defconfig (`build/boards/sg200x/sg2002_licheervnano_sd/sg2002_licheervnano_sd_defconfig`):
- Added `CONFIG_SENSOR_OV_OV5647=y` — enables OV5647 sensor driver in middleware
- Added `CONFIG_TARGET_PACKAGE_DROPBEAR=y` — enables SSH server (dropbear)
- Fixed duplicate `CONFIG_FLASH_SIZE_SHRINK` entries

### SSH Configuration:
- Dropbear SSH server auto-starts at boot via `S50dropbear` init script
- Root password set to same hash as `cvitek` user in `ramdisk/rootfs/overlay/musl_riscv64/etc/shadow`
- Dropbear flags `-R -B -G` added to allow root login (`ramdisk/rootfs/public/dropbear/musl_riscv64/etc/init.d/S50dropbear`)
- Login: `ssh root@<board-ip>` (password: try `cvitek`)

### WiFi:
- WiFi config goes in `/etc/wpa_supplicant.conf` on the board or boot partition
- Board has overheating issues — WiFi drops after extended use without heatsink
- USB RNDIS not enabled in this build

### ISP Tuning:
- No ISP tuning bin exists for OV5647 — renamed `/mnt/cfg/param/cvi_sdr_bin` to avoid GC4653 PQ bin mismatch
- Image quality will be basic until OV5647-specific tuning is created

## Useful Commands on the Board
```bash
# Test camera sensor
/mnt/system/usr/bin/sensor_test

# Check VI frame stats (in sensor_test, press 7 then 1)
# VIDevFPS should be > 0 if frames are flowing

# Check I2C for sensor
i2ctransfer -f -y 4 w2@0x36 0x30 0x0a r1  # Should return 0x56 (OV5647 chip ID)

# Check GPIO state
cat /sys/kernel/debug/gpio

# Check kernel camera logs
dmesg | grep -i "cif\|mipi\|snsr\|sensor"
```
