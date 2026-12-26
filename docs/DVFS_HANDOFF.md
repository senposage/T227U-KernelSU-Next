# SM-T225 active test handoff

Use SM-T225-only build #4 from `E:/T225-4.zip` and install
`E:/KA-T225.apk` separately. The flashable includes one matching
KernelSU Next Manager 33457. Source is the dedicated
`codex/t225-kernel-bringup` branch. Keep the existing build
output and config. The source and artifact hashes plus host
verification are recorded in the latest entry in `BUILD_LEDGER.md`.

The first hardware checkpoint is boot, Wi-Fi, Bluetooth, LTE
radio availability and KernelSU root on an SM-T225. Then verify
the 900/400 MHz CPU floors, stock ceilings, and opt-in
2600/2300 MHz ceilings with both schedutil and Reflex. Check
the effective CPUFreq and PPM bounds alongside direct PLL reads
or CPU cycle counts. A related T227U compact-SSPM test previously
reported its requested bins without reaching those physical
clocks, so record the hardware measurements before claiming the
T225 bins work. No SM-T225 device was connected during packaging.

The reporter confirmed that the T225 retry cleared the original
`cpio: .: File exists` failure. The installer pins the bundled
BusyBox for ramdisk unpack and repack because AnyKernel's ROM
environment import can replace the original tool PATH. The exact
kernel, DTB, and Manager APK match the previously distributed ZIP.
Boot and radio checks beyond the installer report remain open.

Build #4 is the companion SSPM alignment prerelease. The captured-ramdisk
installer replay and T225 vendor CRC gate passed. Live boot, radio and
physical OPP checks are pending. See the latest build ledger entry.

### LZ4 v1.12.0 build #5

Use `E:/T225-5.zip` on SM-T225 with base `T225XXSBEYE4`.
The separate configuration, CRC gate, and installer replay passed.
First device test should confirm boot, Wi-Fi, Bluetooth, and ZRAM
read/write with the existing KA configuration. See the build ledger.
