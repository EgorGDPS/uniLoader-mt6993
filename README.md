# uniLoader (MT6993 / Dimensity 9500)

**uniLoader** is a minimalistic loader, capable of booting Linux kernels.
It can be used as an intermediate bootloader, providing a clean booting
environment in case of a forced and buggy bootloader.

This fork adds **MediaTek MT6993 (Dimensity 9500)** support, including PIE relocation,
cache-clean kernel/FDT handoff, DBGC early RAM console logging, and two built-in profiles:

- **`pd2502_defconfig`** — **vivo X300 Pro (`PD2502`)** *(tested on hardware)*:
  includes the PD2502 SimpleFB framebuffer (`1260x2800`, pitch `5120`, base `0xfd470000`),
  `dcache_clean_poc` late-init flush, MT6993 TOPRGU watchdog (`0x1c010000`), DBGC early console,
  PIE (`TEXT_BASE=0xb0000000`), FDT relocation (`0x86000000`), kernel (`0x80200000`), and ramdisk (`0xa3000000`).
- **`mt6993_generic_defconfig`** — **Generic MediaTek MT6993 (Dimensity 9500)**:
  portable MT6993 profile with the same PIE / memory layout, TOPRGU watchdog (`0x1c010000`),
  and DBGC early console, with SimpleFB disabled by default so it does not write to
  OEM-specific framebuffer addresses on other MT6993 devices.

---

## Building for MT6993

```bash
cp /path/to/Image blob/Image
cp /path/to/device.dtb blob/dtb
cp /path/to/ramdisk.gz blob/ramdisk

# Vivo X300 Pro (PD2502) — tested profile:
make ARCH=aarch64 CROSS_COMPILE=aarch64-linux-gnu- pd2502_defconfig
make ARCH=aarch64 CROSS_COMPILE=aarch64-linux-gnu-

# Generic MT6993 (Dimensity 9500) profile:
make ARCH=aarch64 CROSS_COMPILE=aarch64-linux-gnu- mt6993_generic_defconfig
make ARCH=aarch64 CROSS_COMPILE=aarch64-linux-gnu-
```

---

## Supported Architectures
- ARMv7
- ARMv8

---

## Make Syntax
```bash
make ARCH=$(arch) CROSS_COMPILE=$(toolchain)
```
---

## Building Example
```bash
sudo apt install aarch64-linux-gnu
git clone https://github.com/ivoszbg/uniLoader
cd uniLoader
cp /home/user/linux/arch/arm64/boot/Image blob/Image
cp /home/user/linux/arch/arm64/boot/dts/exynos/exynos8895-dreamlte.dtb blob/dtb
cp /home/user/ramdisk.gz blob/ramdisk
make ARCH=aarch64 CROSS_COMPILE=aarch64-linux-gnu- dreamlte_defconfig
make ARCH=aarch64 CROSS_COMPILE=aarch64-linux-gnu-
```

### Build with Clang and LLVM toolchain
```bash
make ARCH=aarch64 LLVM=1 dreamlte_defconfig
make ARCH=aarch64 LLVM=1
```

```bash
make ARCH=aarch64 CROSS_COMPILE=aarch64-linux-gnu- LLVM=/bin dreamlte_defconfig
make ARCH=aarch64 CROSS_COMPILE=aarch64-linux-gnu- LLVM=/bin
```

---

## License
This project is licensed under GPLv2.
