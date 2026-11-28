# SM-T225 active test handoff

Use SM-T225-only build #3 from `E:/T225-FIX.zip` and install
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

The first tester run of T225-3 aborted before writing boot when the
installer treated a Magisk backup marker as proof of active Magisk
and assumed the original was an XZ file. T225-FIX keeps kernel
build #3 and replaces the recovery logic. It also fixes the USB
folder quoting issue shown in the same log. Retry this ZIP before
requesting a raw boot dump. If it fails, the new recovery log
will show whether it found stock init, an active Magisk init, or
an unusable backup.
