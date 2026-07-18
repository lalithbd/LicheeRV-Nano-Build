# OV5647 Camera on LicheeRV Nano 70418A (CV1812CP) — Complete Knowledge Base

## FINAL WORKING STATUS ✓
- **Camera streaming at 1080p 31fps** (VIDevFPS=31, zero dropped frames)
- **Hardware mod applied:** camera FPC pin 11 soldered to pin 15 (3.3V Power Enable)
- **Image quality:** Color working, ISP tuning in progress
- **Current blocker:** Bayer pattern mismatch — changed to BAYER_BGGR, needs rebuild + test

---

## 0. CURRENT STATE (July 2026)

### What's Working
- Camera streams 1080p @ 31fps ✅
- SSH via USB RNDIS: `ssh root@10.173.174.1` ✅
- WiFi: `192.168.1.8` (sometimes drops, use RNDIS instead) ✅
- sensor_test with ISP tuning: `/tmp/sensor_test_new` ✅
- PQ bin patched for OV5647: `/mnt/cfg/param/cvi_sdr_bin.ov5647_v2` ✅
- Color visible in images ✅

### What's In Progress
- **Bayer pattern fix:** Changed `BAYER_RGGB` → `BAYER_BGGR` in `middleware/v2/sample/common/sample_common_sensor.c` line 27 — needs rebuild and test
- **After rebuild:** sensor_test_new needs redeployment to `/tmp/sensor_test_new`
- **Expected result:** After Bayer fix, WB R=1400 B=1800 should give natural colors

### Files Modified (current build)
| File | Change |
|------|--------|
| `middleware/v2/sample/common/sample_common_sensor.c` line 27 | `BAYER_RGGB` → `BAYER_BGGR` |
| `middleware/v2/sample/sensor_test/sensor_test.c` | Added menu options 8-12 (saturation, WB, ISP info, CCM, NR) |
| `middleware/v2/sample/sensor_test/Makefile` | Added panel include path, sensor defines, fixed COMM_OBJ link |
| `middleware/v2/sample/sample.mk` | Added hardcoded sensor defines |

### Build Command
```bash
cd /home/lichee/LicheeRV-Nano-Build
source build/envsetup_soc.sh
defconfig sg2002_licheervnano_sd
cd middleware/v2/sample/sensor_test
make clean && make
riscv64-unknown-linux-musl-strip sensor_test -o sensor_test_stripped
scp sensor_test_stripped root@10.173.174.1:/tmp/sensor_test_new
```

### Board Setup After Each Boot
```bash
# 1. Set correct PQ bin
cp /mnt/cfg/param/cvi_sdr_bin.ov5647_v2 /mnt/cfg/param/cvi_sdr_bin

# 2. Run sensor_test
cd /tmp
/tmp/sensor_test_new

# 3. Apply ISP settings (type blindly in menu):
# Option 9 - WB: 1400 1800
# Option 8 - Saturation: 160
# Option 2 - Dump YUV frame: 0 then 1
```

### ISP Tuning Notes (Discovered)
- OV5647 Bayer pattern on this board: **BGGR** (not RGGB as defaulted)
- WB channels appear swapped: ISP "R gain" affects blue/green, "B gain" affects red
- With BGGR fix applied, expected natural WB: R=1400, B=1800 for warm indoor LED
- Saturation: 160 works well
- CCM identity (256 0 0 0 256 0 0 0 256) is safest starting point
- NR: 28 25 gives good noise reduction

### PQ Bin Patching
The OV2685 PQ bin was patched to match OV5647 sensor ID:
```bash
# On build machine:
cp /tmp/cvi_sdr_bin.ov2685 /tmp/cvi_sdr_bin.ov5647_v2
printf 'ov5647' | dd of=/tmp/cvi_sdr_bin.ov5647_v2 bs=1 seek=36 conv=notrunc 2>/dev/null
printf '22087\x00' | dd of=/tmp/cvi_sdr_bin.ov5647_v2 bs=1 seek=815 conv=notrunc 2>/dev/null
scp /tmp/cvi_sdr_bin.ov5647_v2 root@10.173.174.1:/mnt/cfg/param/
```
- `sensorName0 = 22087` (OV5647's numeric ID) now matches → no more mismatch warning
- AWB and NR from OV2685 bin now load successfully

### sensor_test Build Issues (Solved)
The main Makefile bug: link rule used `$(COMM_OBJS)` (plural) but variable is `$(COMM_OBJ)` (singular) → common objects not linked → `stSnsOv5647_Obj` symbol missing → `fail to find pstSnsObj` error.

Fixed in `middleware/v2/sample/sensor_test/Makefile`:
```makefile
# Changed COMM_OBJS to COMM_OBJ in link rule:
$(CXX) -o $@ -Wl,--start-group $(OBJS) $(COMM_OBJ) ...
```

Also needed: `-DSENSOR_OV_OV5647` define added to `EXTRA_CFLAGS` in Makefile.

### TPU Status
- TPU working: `nn_runner mobilenet_v2_rgb_224_int8.cvimodel cat_224.jpg` runs in **7.6ms** ✅
- Models in: `/home/lichee/LicheeRV-Nano-Build/buildroot/output/build/tpudemo-sg200x-*/`
- TPU libs on board: `/usr/bin/lib/libcvikernel.so libcviruntime.so libcvimath.so`

---

## 1. HARDWARE DETAILS

### Board
- **Model:** Sipeed LicheeRV Nano, **PCB revision 70418A**
- **Chip:** CV1812CP (QFN88 package) — same die as SG2002, runs RISC-V C906
- **RAM:** 256MB DDR3 (130MB usable after ION/RTOS carveout)
- **WiFi:** AIC8800 SDIO (connects to `LOL70-5G@unifi`, IP `192.168.1.8`)
- **SSH:** OpenSSH sshd on port 22, root login enabled
- **USB:** RNDIS at 10.173.174.1 and 10.174.173.1
- **Hostname:** `licheervnano-adad`
- **Device-tree compatible:** `cvitek,cv181x`
- **CVITEK CHIP ID:** 18
- **Kernel:** Linux 5.10.4, riscv64-unknown-linux-musl-gcc (Xuantie-900)
- **Overheating:** Chip needs heatsink. WiFi drops and system hangs without cooling.

### Camera
- **Sensor:** Raspberry Pi Camera v1 (OmniVision OV5647, 5MP, 2-lane MIPI CSI)
- **Cable:** Raspberry Pi Zero 22-pin to 15-pin adapter ribbon
- **I2C:** Bus 4, address 0x36
- **Chip ID read:** `i2ctransfer -f -y 4 w2@0x36 0x30 0x0a r1` → returns 0x56
- **OV5647 has its own crystal oscillator** — doesn't need external MCLK for clock
- **Hardware mod:** Pin 11 (Power Enable) soldered to Pin 15 (3.3V) on camera FPC connector

### SD Card
- 64GB SDXC, has bad sectors causing I/O errors
- Root filesystem goes read-only due to errors
- **Needs replacement or reflash**

---

## 2. THE HARDWARE PROBLEM & SOLUTION

### Root Cause
On board revision 70418A, **PAD_MIPIRX4N (chip pin 72)** serves dual purpose:
1. MIPI RX data lane 4 (differential pair for camera Data Lane 0)
2. CAM_MCLK0 output via R72 to FPC connector pin 17 → camera Power Enable (pin 11)

The Pi Zero adapter cable routes board pin 17 → camera pin 11 (Power Enable).
The OV5647 needs pin 11 HIGH to stream. When the MIPI PHY claims lane 4 for data, the MCLK signal stops → no power enable → sensor won't stream.

### Solution: Hardware Modification
Solder bridge on the **camera module's 15-pin FPC connector**: pin 11 → pin 15.
This provides permanent 3.3V to the OV5647 Power Enable, freeing PAD_MIPIRX4N for MIPI data.

### Why This Only Affects RPi Camera + Pi Zero Cable
Sipeed's own cameras (GC4653, OS04A10) don't use IO0 for power enable — they work without modification. The conflict is specific to the RPi Camera v1 + Pi Zero adapter cable combo.

---

## 3. BOARD REVISION 70418A LANE MAPPING

From the official LicheeRV Nano 70415/70418 schematic camera table:

| LicheeRV Nano Pin | RPi Camera Signal | Notes |
|---|---|---|
| MIPI RX 4 (FPC 2-3) | Data Lane 0 | PAD_MIPIRX4N/P (chip pins 72-73) |
| MIPI RX 3 (FPC 5-6) | Data Lane 1 | PAD_MIPIRX3N/P (chip pins 74-75) |
| MIPI RX 2 (FPC 8-9) | Clock Lane | PAD_MIPIRX2N/P (chip pins 76-77) |
| IO0 (FPC pin 17) | Power Enable | Via R72 from MIPIRX4N |
| IO1 (FPC pin 18) | LED | Via R6N |
| SCL (FPC pin 20) | I2C SCL | I2C bus 4 |
| SDA (FPC pin 21) | I2C SDA | I2C bus 4 |
| 3.3V (FPC pin 22) | Power | VDD3V3 |

### Difference from Rev 70405
| | 70405 | 70415/70418 |
|---|---|---|
| MIPI CLK lane | Lane 4 | Lane 2 |
| Data lane 0 | Lane 0 | Lane 4 |
| Data lane 1 | Lane 3 | Lane 3 |

---

## 4. TESTED CONFIGURATIONS (2026-06-24)

| Config | lane_id | mclk_en | VIDevFPS | Result |
|--------|---------|---------|----------|--------|
| **WORKING (hw mod)** | 2, 4, 3, -1, -1 | 1 | **31** | ✅ Full 1080p30 |
| 1-lane + MCLK (no hw mod) | 2, 3, -1, -1, -1 | 1 | 1 | Partial frames |
| 2-lane + no MCLK (no hw mod) | 2, 4, 3, -1, -1 | 0 | 0 | No power enable |
| 2-lane + MCLK (no hw mod) | 2, 4, 3, -1, -1 | 1 | 0 | PHY kills MCLK |
| Swapped lanes | 3, 2, -1, -1, -1 | 1 | 0 | Wrong assignment |
| Old lane_id (pre-70418) | 4, 3, 2, -1, -1 | 1 | 0 | Wrong for 70418 |

---

## 5. FINAL WORKING CONFIGURATION

### sensor_cfg.ini (`/mnt/data/sensor_cfg.ini`):
```ini
[source]
dev_num = 1

[sensor]
name = OV_OV5647_MIPI_2M_30FPS_10BIT
bus_id = 4
sns_i2c_addr = 36
mipi_dev = 0
lane_id = 2, 4, 3, -1, -1
pn_swap = 0, 0, 0, 0, 0
mclk_en = 1
mclk = 1
```

### PQ Bin:
```bash
cp /mnt/cfg/param/cvi_sdr_bin.ov2685 /mnt/cfg/param/cvi_sdr_bin
```
- OV2685 bin gives best color (same OmniVision family)
- GC4653 bin makes image too dark
- No bin = purple/magenta cast
- `sensorName mismatch` warning is harmless but `Noise profile get fail` persists

### Sensor Driver:
- Original unmodified `libsns_ov5647.so` (2-lane mode, `0x3018 = 0x44`)
- Located at `/mnt/system/usr/lib/libsns_ov5647.so`
- We also built a version with noise profile data in `cmos_get_isp_default()` but the ISP loads noise profile from PQ bin, not from the driver — so the code change had no effect on the error

---

## 6. SOURCE CODE CHANGES MADE

### File: `middleware/v2/component/isp/sensor/sg200x/ov_ov5647/ov5647_sensor_ctl.c`
- Register `0x3018` is `0x44` (2-lane MIPI mode) — **keep this as-is**
- We tested `0x04` (1-lane mode) but it didn't work without PLL recalculation
- The second `0x3035` write is `0x21` (clock divider for 2-lane) — **keep as-is**

### File: `middleware/v2/component/isp/sensor/sg200x/ov_ov5647/ov5647_cmos.c`
- Added `ISP_CMOS_NOISE_CALIBRATION_S g_stIspNoiseCalibratio` with approximate noise coefficients
- Modified `cmos_get_isp_default()` to copy noise calibration to `pstDef->stNoiseCalibration`
- **This change had no visible effect** — the ISP loads noise profile from PQ bin file, not from driver
- The change is still in the source but doesn't help with the "Noise profile get fail" error

### File: `middleware/v2/component/isp/sensor/sg200x/ov_ov5647/ov5647_cmos_param.h`
- **No changes made** — contains BLC (black level = 60), gain tables, rx_attr
- `ov5647_rx_attr` has `lane_id = {0, 1, 2, -1, -1}` but this gets overridden by `sensor_cfg.ini`

---

## 7. BUILD SYSTEM

### Environment
- Build machine: Ubuntu Linux (`root@Lalith-Tuf`)
- SDK path: `~/rv-nano/LicheeRV-Nano-Build`
- Toolchain: `riscv64-unknown-linux-musl-` (musl_riscv64)
- Defconfig: `sg2002_licheervnano_sd` (correct for CV1812CP running RISC-V)

### Building just the sensor library:
```bash
cd ~/rv-nano/LicheeRV-Nano-Build
source build/envsetup_soc.sh
defconfig sg2002_licheervnano_sd
cd middleware/v2/component/isp/sensor/sg200x/ov_ov5647
make clean && make
# Output: ~/rv-nano/LicheeRV-Nano-Build/middleware/v2/lib/libsns_ov5647.so
```

### Deploying:
```bash
scp ~/rv-nano/LicheeRV-Nano-Build/middleware/v2/lib/libsns_ov5647.so root@192.168.1.8:/mnt/system/usr/lib/
```

### Full build (if needed):
```bash
source build/envsetup_soc.sh
defconfig sg2002_licheervnano_sd
build_all
pack_burn_image
# Output in: install/soc_sg2002_licheervnano_sd/
```

---

## 8. ISP TUNING STATUS

### Current Issues:
- **Desaturated/grey image** — OV2685 PQ bin doesn't fully match OV5647 color response
- **Noise profile get fail** — ISP rejects noise profile from PQ bin due to sensor ID mismatch
- **No proper OV5647 PQ bin exists** — would need to be created with CviPQTool

### PQ Bins Available on Board (`/mnt/cfg/param/`):
| File | Size | Notes |
|------|------|-------|
| cvi_sdr_bin.ov2685 | 219528 | **Best color match** (same OV family) |
| sipeed_gc4653_30fps_202403261356.bin | 222114 | Too dark for OV5647 |
| cvi_sdr_bin.os04a10 | 218922 | OmniVision but different gen |
| cvi_sdr_bin_90fps.os04a10 | 218926 | 90fps variant |

### ISP Tool Daemon (for live tuning):
- Located: `middleware/v2/modules/isp/pq-tools/isp_tool_daemon.tar.gz.musl_riscv64`
- Contains: `isp_tool_daemon` binary, `rtsp_server`, `CviIspTool.sh`
- Needs CviPQTool Windows GUI (Sophgo proprietary, not publicly available)
- Daemon listens on port 5566
- **Not yet deployed** (SD card I/O errors prevented extraction)

### ISP Architecture:
- `cmos_get_isp_default()` provides noise calibration struct — but ISP actually loads from PQ bin
- PQ bin is loaded from `/mnt/cfg/param/cvi_sdr_bin` at ISP init
- Bin contains: noise profile, CCM, AWB calibration, gamma, sharpening, NR params
- Bin has sensor ID check — rejects noise profile for mismatched sensors
- The `ISP_CMOS_DEFAULT_S` struct only has one field: `stNoiseCalibration`

### Runtime ISP API (for future use):
- `CVI_ISP_SetSaturationAttr()` — boost color
- `CVI_ISP_SetWBAttr()` — fix white balance
- `CVI_ISP_SetExposureAttr()` — fix brightness
- `CVI_ISP_SetSharpenAttr()` — increase sharpness
- `CVI_ISP_SetNoiseProfileAttr()` — set noise profile directly
- These require a custom app linked against ISP libraries

---

## 9. GPIO MAPPING (Verified on Board)

| Chip | GPIO Base | Platform Address |
|------|-----------|-----------------|
| gpiochip0 | 480 | 3020000.gpio = **GPIOA** |
| gpiochip1 | 448 | 3021000.gpio = **GPIOB** |
| gpiochip2 | 416 | 3022000.gpio = **GPIOC** |
| gpiochip3 | 384 | 3023000.gpio = **GPIOD** |
| gpiochip4 | 352 | 5021000.gpio = **PWR_GPIO** |

### Key GPIO pins:
- gpio-353 = snsr-rst-gpio (sensor reset, output high)
- gpio-482 = GPIOA[2] (was incorrectly used for GPIO test)
- gpio-418 = GPIOC[2] = PAD_MIPIRX4N func 3 (correct but not needed after hw mod)
- gpio-494 = led-user (GPIOA[14], activity trigger)

---

## 10. PINMUX REGISTERS (CV181xC QFN88)

### PAD_MIPIRX4N (chip pin 72) — the key pin:
- FMUX register: `0x0300_116C`
- IO config register: `0x0300_1C38`
- Power domain: VDD18A_MIPI (1.8V)
- Functions: 0=CR_SCL0, 1=VI0_CLK, 2=VI1_D[13], **3=XGPIOC[2]**, 4=IIC1_SDA, **5=CAM_MCLK0**, 6=KEY_ROW0, 7=MUX_SPI1_SCK

### All MIPI RX FMUX registers:
| Pin | Pad | FMUX Register |
|-----|-----|---------------|
| 72 | PAD_MIPIRX4N | 0x0300_116C |
| 73 | PAD_MIPIRX4P | 0x0300_1170 |
| 74 | PAD_MIPIRX3N | 0x0300_1174 |
| 75 | PAD_MIPIRX3P | 0x0300_1178 |
| 76 | PAD_MIPIRX2N | 0x0300_117C |
| 77 | PAD_MIPIRX2P | 0x0300_1180 |
| 78 | PAD_MIPIRX1N | 0x0300_1184 |
| 79 | PAD_MIPIRX1P | 0x0300_1188 |
| 80 | PAD_MIPIRX0N | 0x0300_118C |
| 81 | PAD_MIPIRX0P | 0x0300_1190 |

---

## 11. REFERENCE DOCUMENTS

### In SDK: `CV181xC_QFN88/` folder
- `CV181xC__PINOUT_V0.1_CN.xlsx` — full chip pinout with mux options
- `CV181xC_CV181xH_VO_VI Interface Scenario Detailed Description.xlsx` — VI lane mapping
- `CV181xC_Hardware Design User_V1.1_20221228.pdf` — HW design guide
- `CV181xC_QFN_38 Board HW Guide_V1.0.pdf`
- `CV181xC_QFN_EVB HW Guide_V1.0.pdf`
- `EVB Board SCH&PCB.zip` — Cvitek EVB schematic (NOT LicheeRV Nano)

### LicheeRV Nano schematics (separate files):
- `LicheeRV_Nano-70418_Schematic.pdf` — **your board revision**
- `LicheeRV_Nano-70415_Schematic.pdf`
- `LicheeRV_Nano-70405_Schematic.pdf` (older, different lane mapping)

### Key difference: EVB vs LicheeRV Nano
- EVB routes CAM_MCLK0 from PAD_MIPI_TXP0 (pin 88) — separate from RX lanes
- LicheeRV Nano routes CAM_MCLK0 from PAD_MIPIRX4N (pin 72) — conflicts with data lane

---

## 12. NETWORK & ACCESS

### WiFi:
- Driver: AIC8800 SDIO
- Config: `/etc/wpa_supplicant.conf`
- SSID: `LOL70-5G@unifi`
- IP: `192.168.1.8` (DHCP)
- Board overheats without heatsink — WiFi drops

### SSH:
- OpenSSH sshd on port 22
- Root login: `ssh root@192.168.1.8`
- Password: likely `cvitek` or blank

### USB RNDIS:
- usb0: 10.173.174.1
- usb1: 10.174.173.1
- DHCP serves .100 to host

### Services running:
- sshd, wpa_supplicant, avahi-daemon (mDNS), ntpd, bluetoothd, udhcpd (USB RNDIS), syslogd

---

## 13. USEFUL COMMANDS

### sensor_test Step-by-Step Guide

```bash
/mnt/system/usr/bin/sensor_test
```

**Menu options:**
- 1 = dump vi raw frame (Bayer RAW)
- 2 = dump vi yuv frame (NV21 YUV)
- 3 = set chn flip/mirror
- 4 = linear wdr switch
- 5 = AE debug (manual exposure control)
- 7 = sensor proc (sub-menu for debug info)
- 255 = exit

**How to dump a YUV frame:**
Prompts are hidden by I2C debug output flooding the terminal. Type BLINDLY:
1. Type `2` [enter] — selects "dump vi yuv frame"
2. Type `0` [enter] — selects channel 0 (hidden prompt: "Get frm from which chn(0~1):")
3. Type `1` [enter] — captures 1 frame (hidden prompt: "how many loops to do:")
4. Wait 10-30 seconds for file to write.
- Filename: `vi_0_w_1920_h_1080_<format>_tv_<timestamp>.yuv`

**How to dump a RAW frame:**
1. Type `1` [enter] — selects "dump vi raw frame"
2. Type `0` [enter] — selects device 0 (hidden prompt: "To get raw dump from dev(0~1):")
3. Type `1` [enter] — captures 1 frame (hidden prompt: "how many loops to do (1~60):")
- Filename: `vi_0_LE_BG_w_1920_h_1080_x_0_y_0_tv_<timestamp>.raw`

**How to check FPS:**
1. Type `7` [enter] — sensor proc sub-menu
2. Type `1` [enter] — shows /proc/cvitek/vi_dbg
- Look for: `VIDevFPS` (should be 30-31 if working)

**How to check MIPI status:**
1. Type `7` [enter] — sensor proc sub-menu
2. Type `3` [enter] — shows /proc/mipi-rx
- Look for: `CK_HS=1` (clock active), D lanes in `hs_hst` (data flowing)
- `EccErr`/`CrcErr` should be 0 for clean signal

**Important:** Dumps save to current working directory — `cd` somewhere writable first!

### Other Commands

```bash

# Check I2C
i2ctransfer -f -y 4 w2@0x36 0x30 0x0a r1  # OV5647 chip ID = 0x56

# Check GPIO
cat /sys/kernel/debug/gpio

# Check MIPI pinmux
devmem 0x0300116C 32

# Mount rootfs read-write (if read-only due to SD errors)
mount -o remount,rw /dev/mmcblk0p2 /

# View YUV on Mac
ffmpeg -f rawvideo -pixel_format nv21 -video_size 1920x1080 -i frame.yuv -frames:v 1 output.png

# View raw Bayer on Mac — use rawpixels.net (width=1920, height=1080, 16-bit, BGGR)
```

---

## 14. WHAT'S NEXT

1. **Test Bayer BGGR fix** — rebuild sensor_test after `BAYER_RGGB→BAYER_BGGR` change, test colors with WB R=1400 B=1800
2. **Fine-tune WB values** — find optimal R/B gains for warm LED and daylight
3. **Create proper OV5647 CCM** — once Bayer is correct, tune CCM matrix for accurate colors
4. **Set up RTSP streaming** — `rtsp_server` from ISP tool package
5. **Bake settings into image** — add startup script that applies WB/saturation/CCM at boot
6. **Replace SD card** — current card has bad sectors, use A2-rated replacement

---

## 15. CHIP IDENTITY CLARIFICATION

CV1812CP and SG2002 are the **same silicon die**. Using `sg2002_licheervnano_sd` defconfig is correct.
- Same CPU cores, TPU, video codec, ISP, MIPI, peripherals
- Same register maps and memory layout
- Only difference: package (QFN88 vs QFN68) and marketing name
- No issues with hardware accelerators (TPU, VENC, VDEC) using sg2002 config on cv1812cp
