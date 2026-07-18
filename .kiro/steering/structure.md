# Project Structure

```
.
├── build/                  # Build orchestration (start here)
│   ├── envsetup_soc.sh     #   Source this first — defines all build functions
│   ├── Makefile             #   Top-level Make targets (kernel, u-boot, rootfs, etc.)
│   ├── Kconfig              #   Kconfig menu for SDK-wide options
│   ├── boards/              #   Per-chip and per-board configs
│   │   ├── cv180x/          #     CV180x board definitions
│   │   ├── cv181x/          #     CV181x board definitions
│   │   ├── sg200x/          #     SG200x board definitions
│   │   └── default/         #     Shared defaults (DTS, rootfs scripts, partitions)
│   ├── scripts/             #   Python/shell helpers (board scan, mmap, FIP, RTOS)
│   ├── tools/               #   Image tools, partition tools, bootlogo
│   ├── sensors/             #   Sensor Kconfig fragments
│   └── panels/              #   Display panel Kconfig fragments
│
├── fsbl/                   # First Stage Boot Loader (acts as ATF BL2)
│   ├── plat/               #   Platform-specific code (cv180x, cv181x)
│   ├── lib/                #   Crypto, compression, printf, stdlib
│   ├── include/            #   Common headers
│   └── test/               #   Test binaries
│
├── opensbi/                # OpenSBI (RISC-V Supervisor Binary Interface)
│
├── u-boot-2021.10/         # U-Boot bootloader
│
├── linux_5.10/             # Linux kernel 5.10
│
├── freertos/               # FreeRTOS for the co-processor (C906 small core)
│   ├── Source/             #   FreeRTOS kernel source
│   └── cvitek/             #   Cvitek HAL, drivers, tasks, build scripts
│
├── osdrv/                  # Out-of-tree Linux kernel drivers
│   ├── interdrv/v2/        #   Internal drivers (vi, vpss, vo, vcodec, sys, etc.)
│   └── extdrv/             #   External drivers (wireless, touchscreen, gyro, wiegand)
│
├── middleware/v2/          # Multimedia middleware (userspace)
│   ├── modules/            #   Core modules (sys, vpu, venc, vdec, isp, ive, etc.)
│   ├── component/          #   ISP sensor drivers, display panels
│   ├── sample/             #   Sample applications (vio, venc, audio, overlay, etc.)
│   ├── include/            #   Public API headers (cvi_vi.h, cvi_vpss.h, etc.)
│   └── lib/                #   Pre-built shared/static libraries
│
├── isp_tuning/             # ISP tuning parameter binaries per chip
│
├── ramdisk/                # Initramfs and rootfs skeleton
│
├── buildroot/              # Buildroot-based root filesystem (optional)
│
├── oss/                    # Third-party open-source libraries
│
├── host/                   # Host utilities (fuse2fs, Docker build envs)
│
├── install/                # Build output — final images land here
│
└── host-tools/             # Cross-compile toolchains (cloned separately)
```

## Key Conventions

- **Board configs** live under `build/boards/<chip_arch_lowercase>/<chip>_<board>/`. Each contains U-Boot defconfig, Linux defconfig, DTS files, partition XML, and rootfs overlay scripts.
- **Chip architecture names** are used in uppercase (`CV181X`, `SG200X`) in Kconfig/Make variables and lowercase (`cv181x`, `sg200x`) in directory paths.
- **Middleware version**: CV183x/CV182x use `v1`; CV181x/CV180x/SG200x use `v2`. The `MW_VER` variable controls this.
- **Driver modules** (`osdrv/interdrv/v2/`) produce `.ko` files installed to `<output>/rootfs/mnt/system/ko/`.
- **Middleware libraries** are installed to `<output>/rootfs/mnt/system/usr/lib/`.
- **Flash partition layout** is defined in XML files under `build/boards/<arch>/<board>/partition/`.
- **FreeRTOS firmware** is built per-chip via shell scripts in `freertos/cvitek/` (e.g., `build_cv181x.sh`). Output is `cvirtos.bin`.
- **The `install/` directory** is the final output root. Each board gets `install/soc_<chip>_<board>/` containing the flashable image and raw partitions.
