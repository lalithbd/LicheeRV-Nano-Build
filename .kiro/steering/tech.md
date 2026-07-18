# Tech Stack and Build System

## Languages
- **C** — kernel, bootloaders (FSBL, U-Boot, OpenSBI), drivers, middleware, FreeRTOS firmware
- **Makefile / Kconfig** — primary build orchestration (GNU Make + Linux-style Kconfig menus)
- **CMake + Ninja** — FreeRTOS firmware builds
- **Shell (Bash)** — build scripts, environment setup, packaging
- **Python 3** — image tooling, partition generation, board scanning
- **Device Tree (DTS/DTSI)** — hardware description for Linux and U-Boot

## Architectures
- **AArch64 (ARM Cortex-A53)** — primary Linux CPU on CV181x/CV182x/CV183x
- **RISC-V 64 (C906)** — primary Linux CPU on CV180x/SG200x; also the FreeRTOS co-processor

## Cross-Compile Toolchains
Toolchains live in `host-tools/gcc/`. The active toolchain is selected by Kconfig (`menuconfig`):
- `aarch64-linux-gnu-` — glibc ARM64
- `arm-linux-gnueabihf-` — glibc ARM32
- `riscv64-unknown-linux-gnu-` — glibc RISC-V 64
- `riscv64-unknown-linux-musl-` — musl RISC-V 64
- `riscv64-unknown-elf-` / `aarch64-elf-` — bare-metal (FreeRTOS, FSBL)

## Key Components
| Component | Source dir | Build system |
|---|---|---|
| FSBL (BL2) | `fsbl/` | GNU Make |
| OpenSBI | `opensbi/` | GNU Make |
| U-Boot 2021.10 | `u-boot-2021.10/` | Kbuild (Make) |
| Linux 5.10 | `linux_5.10/` | Kbuild (Make) |
| FreeRTOS | `freertos/` | CMake + Ninja |
| Kernel drivers | `osdrv/` | Kbuild (out-of-tree modules) |
| Multimedia middleware | `middleware/v2/` | GNU Make |
| ISP tuning bins | `isp_tuning/` | Shell scripts |
| Buildroot rootfs | `buildroot/` | Buildroot |
| 3rd-party / OSS | `oss/` | Custom scripts |

## Common Build Commands

All commands assume you are in the SDK root and have sourced the environment:

```bash
# 1. Source the environment (required before any build command)
source build/envsetup_soc.sh

# 2. Select a board configuration
defconfig sg200x              # list available SG200X boards
defconfig sg2002_duo_sd       # select a specific board

# 3. Full build
build_all                     # builds everything: u-boot, kernel, drivers, middleware, rootfs, images

# 4. Clean + full rebuild
clean_all && build_all

# 5. Pack the final SD card image
pack_burn_image

# 6. Individual component builds
build_uboot
build_kernel
build_osdrv
build_middleware
build_fsbl
build_rtos                    # FreeRTOS co-processor firmware

# 7. Individual component cleans
clean_uboot
clean_kernel
clean_osdrv
clean_middleware

# 8. Menuconfig (interactive configuration)
menuconfig                    # top-level SDK config
menuconfig_kernel             # Linux kernel config
menuconfig_uboot              # U-Boot config
```

## Build Prerequisites (Ubuntu 22.04 LTS)
```bash
sudo apt install pkg-config build-essential ninja-build automake autoconf libtool \
  wget curl git gcc libssl-dev bc slib squashfs-tools android-sdk-libsparse-utils \
  android-sdk-ext4-utils jq cmake python3-distutils tclsh scons parallel ssh-client \
  tree python3-dev python3-pip device-tree-compiler ssh cpio fakeroot libncurses5 \
  flex bison
```
CMake >= 3.16.5 is required.

## Build Outputs
Final images are placed in `install/soc_<CHIP>_<BOARD>/`. The SD card `.img` file can be flashed with `dd`, balenaEtcher, or similar tools.
