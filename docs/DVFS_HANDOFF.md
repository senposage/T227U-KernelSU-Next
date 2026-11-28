# Active T227U CPU DVFS handoff

## User expectations

Keep the pre-#56 SSPM table layout and actual clock request path. Fix the
driver that promotes wrapped firmware log indexes into Linux policy bounds.
Keep opt-in peaks of 2600 MHz big and 2300 MHz little, stock boot ceilings,
PPM thermal and power protection, and an independent minimum and maximum
for each cluster in Kernel Adiutor. The requested minimums default to
900 MHz big and 400 MHz little. User requested source-only work after
#58. Physical measurements await the user's next device test.

## Relevant history

- **#54** (`4cc8d5a27` with diagnosis at `040e38529`) introduced Reflex.
  On build #54, the four-bit SSPM feedback exposed expanded PPM base
  indexes 17 and 20 as 1 and 4. The feedback thread overwrote Linux
  minima with 2550 and 1900 MHz about every 20 ms. This affected
  schedutil and Reflex. The user reports the older clock path reached
  the peaks. The captured #54 run established the floor bug.
- **#56** (`8e3022177`) combined a feedback fix with a reordering of
  all sixteen physical SSPM rows and a change to EEM's row mapping.
  Both requests reached slot zero in a forced-peak test. The hardware
  measured 1300 MHz big and 1799 MHz little. PPM allowed slot zero
  in the recorded run. The old and new SSPM tables had the same row
  count. The layout change was the suspected regression.
- **#58** (`a5b9dc48b`) tried AP-controlled PLL transitions with the
  compacted table. The user reported the peaks still failed. The
  open issue is to restore SSPM and fix the original feedback path.
- **Current correction** restores the #54 OPP layout, EEM mapping,
  scheduler dispatch, and SSPM clock programming. It preserves the
  full-width PPM limits on the AP side and keeps log fields as
  telemetry. The KA proc controls update both the driver request
  and CPUFreq core's remembered user policy, so a stale stock
  ceiling cannot survive an explicit opt-in. Thermal and PPM
  constraints are applied to the effective bounds after opt-in.
- The restored index layout includes the prior 2550 MHz entry.
  The user asked to remove it when fitting the compact SSPM table.
  Keep it during this comparison to preserve the exact old ordering.
  If removal is still wanted, revisit it once the baseline behavior
  is verified. KA build 273 supports the new controls without
  another APK build.

## Current locations and verification

- T227U branch `codex/t227u-kernel-bringup`, worktree
  `/home/legit-su/t227u-public-source`, build output
  `/home/legit-su/t227u-public-repro-build`. Keep the existing
  Reflex-enabled .config and Clang 11.0.1.
- T225 branch `codex/t225-kernel-bringup`, separate worktree and
  output. The T227U test precedes any port to that branch.
- Kernel Adiutor branch `codex/t227u-dvfs-policy` in
  `G:/Projects/KernelAdiutor`. Build 273 is `E:/KA-CPU.apk`.
- Known #54 baseline is `E:/T227U-RFX.zip`. See the newest
  `BUILD_LEDGER.md` entry for the correction ZIP and build hash.
- The next hardware check is to read both effective CPUFreq
  ranges, set the peaks through KA, and measure the actual PLL and
  hardware cycle counters under pinned load for both governors.
  A table entry or SSPM acknowledgement alone does not establish
  actual peak frequency. Earlier logs are in the Windows workspace
  under `reflex-sspm-floor-trace-20261127.log`,
  `reflex-peaks-pmu-forced-56-181322.log`, and
  `sspm-sweep-56-181616.log`.

## Latest test candidate

T227U build #60 is `E:/T227U-PPM.zip` from `bc5a6454c`. The host
bounds, linked call path, vendor CRC, and recovery repack checks passed.
Both SoC peak transitions and vendor/PPM behavior need live verification
before the correction can be described as working on hardware.

Build #60 was copied to `/sdcard/Download/T227U-PPM.zip` on the
SM-T227U. The tablet and host SHA-256 matched. ADB confirmed TWRP
recovery. Flashing and Android runtime checks are pending.

The compiled MT6765 adaptive thermal profiles target 75, 70 and
75 °C respectively. Profile 0 initializes the cooler at 75 °C.
The CPU/GPU power-budget ceilings for the three profiles are
2000/700, 3000/2000 and 3960/2000 mW. The active Android PPM budget
depends on runtime policy and conditions. The CPU driver defines
1120 mV for both VPROC and CPU VSRAM. The GPU VCORE/VSRAM override
ceilings are 925/1025 mV with 100 mV headroom above 900 mV VCORE
and a 350 mV maximum spread.
