# SM-T225 active test handoff

Use SM-T225-only build #3 from `E:/T225-RETRY.zip` and install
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

The latest tester attempt stopped at `cpio: .: File exists` before
touching vendor RamPlus or writing boot. Toybox 0.8.6 reproduced the
error with the tester's captured archive. The retry ZIP pins the known
working bundled BusyBox for unpack and repack. The exact kernel, DTB and
Manager APK match the previously distributed ZIP. File-backed installer
and native BusyBox validation passed. The next checkpoint is a flash
and boot on the affected T225.
