# Active T227U CPU DVFS handoff

## Latest finding on build #60

Both Reflex and schedutil request the low bins. The live SSPM PVT
table has sixteen slots per cluster, while Linux exposes 18 big and
21 little rows. A forced Linux slot 15 read as 1085/846 MHz in Linux
and measured 899.5/399.875 MHz by PLL. Forcing Linux's first idle
bins sent indexes 17/20 via PPM and wrapped them to 1/4 in firmware.
The #60 feedback fix preserves Linux policy bounds across that wrap.
The shared request, active table and readback still need a consistent
slot mapping. Preserve the user's requested boot behavior, opt-in
ceilings and PPM protection when validating the next change. See the
November 29 entry in `RUNTIME_TEST_LOG.md` for the trace and test bounds.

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

T227U build #61 is `E:/T227-61.zip` and is staged in Downloads.
Its shared C65 slot map reserves slot 0 for the opt-in peak and
preserves the lower firmware slots 2–15. The device booted. PLL and
PMU confirmed the idle and intermediate mappings under both governors,
and a PPM cap held and released as requested. Under an unrestricted
budget and SSPM slot 0, Linux reports 2600/2300 MHz, but the physical
PLL and PMU checks still fail the peaks. Trace firmware divider and
PLL application before making a release claim. Runtime captures are
recorded in `RUNTIME_TEST_LOG.md`.

### Previous #60 candidate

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

### Build #60 runtime result

SM-T227U booted #60. The 900/400 MHz policy floors returned after
load and the 2600/2300 MHz ceiling requests reached Linux and the
SSPM slot-zero readback with full PPM limits. PLL and hardware cycle
counters still measured below both peaks with each governor. A later
2000 mW adaptive thermal cap correctly lowered both effective
ceilings. See `RUNTIME_TEST_LOG.md` for the distinct unrestricted and
thermally limited captures.

Keep the physical clock discrepancy open. Trace the legacy SSPM
slot-to-PLL programming and independent AP readbacks with PPM and
thermal policy captured alongside. The discrepancy was already
present before thermal engaged. Runtime profile 0 reports a
1416 mW GPU maximum after power-table initialization, replacing
the 700 mW compiled initial value listed above. No power-budget
or voltage changes were made. #60 remains a T227U test build.

The Asphalt race and brief demo soak confirmed sustained CPU
thermal capping at a 2000 mW PPM request. The measured CPU
temperature reached 77 °C. The GPU reached its configured
1 GHz ceiling with the GPU power-limit index clear. The live
CPU cooler trip is 65 °C, separate from the profile's 75 °C
control target. Source exposes runtime profile budget controls
in `/proc/driver/thermal/clatm_setting`. A controlled repeat
from the same initial temperatures would be needed to measure
the effect of a budget change. The CPU peak clock mismatch
also occurs before the thermal cap, so retain that diagnosis
as a separate investigation.

Android Game Mode per-app scaling was verified on the T227U GSI
at 85% on Asphalt. KA 274 adds an adjustable per-app percentage.
The native run did not record FPS. See the runtime ledger for
the scaled present-timestamp capture. The user also supplied an
MIT-licensed mobile FSR 1 variant that fuses the spatial upscale
and sharpening. If evaluated, benchmark its shader cost and
image quality against the existing hardware-composer resize on
this PowerVR GE8320 before deciding on a compositor integration. The
existing render scale path uses HWC composition.

The user requested a test build of the mobile FSR shader. Standalone
FSR Bench source is in the Windows workspace under `fsr-powerbench`,
branch `codex/fsr-powerbench`, validated v1.1 source `2b5c46e`. The packaged
artifact is `E:/FSR-Bench.apk`. It was installed and tested on the
PowerVR Rogue GE8320 confirmed by the live GLES renderer. The
synchronized shader comparison added 8.52 ms per draw over GPU bilinear at 1139 × 680 to
1340 × 800 on the test chart and 5.38 ms on an imported fixture. This does
not measure Asphalt FPS or the cost of the existing HWC resize.

The optimized comparison build is `E:/FSR-Opt.apk` (v1.3,
`59a0004`). GSR 1 is the lowest-cost shader with reconstruction
in the chart runs. User wants scaler, sharpening, and tap
controls where supported by KA. The live TrebleDroid Android 14
Game Mode service supports resolution scale and FPS, and no
shader selection. Asphalt's scaled SurfaceView was composed as
HWC DEVICE. A compositor backend must select the layer and route
it through a filter before KA can apply these shader controls.
The MediaTek vendor PictureQuality HAL 2.11 is running and
exports sharpening-related symbols. Its effect on Asphalt and
a valid control/readback range are unverified. It is a separate
potential hardware route for sharpening, independent of GSR/FSR
tap selection. No vendor PQ settings, KA code or system image
were changed in this benchmark pass.

The user prefers a global selectable upscaler delivered as a
removable systemless module on the current GSI, with no complete ROM
build. See `GSI_UPSCALER.md` for the live stock binary fingerprint,
candidate source revisions, target-only build, and planned KA
capability contract. No patched compositor has been built or mounted.

Build #60 can be tested with installer revision `E:/T227-FIX.zip`.
It carries the same #60 image as `E:/T227U-PPM.zip` with the
shared Magisk init-detection and USB path fix. See the latest
build ledger entry for QA and checksums.

The submitted SurfaceFlinger plan was checked on the live GSI.
Use a selective dependency checkout and the `surfaceflinger`
target only. The proposed `libsurfaceflinger.so` is absent on this
build. The attached SkSL compiled on Android's hardware renderer,
and a flat-field probe reproduced and isolated a zero-denominator
case in mode 3. See the latest section of `GSI_UPSCALER.md` for
the corrected component build and runtime design.

### Build #62 Reflex idle guard

A #61 live probe confirmed the local idle CPU could supply a
2600 MHz floor to the cluster with zero utilization and demand.
`E:/T227-62.zip` adds the idle guard to the local case and keeps
the current latency tunable. Validate local-idle suppression at
weight 1000 on #62, check runnable work still boosts, and restore
the user's weight. See the build ledger for hashes and QA paths.

### Build #64 intermittent GPU voltage apply

The #62 failure trace isolates a VCORE refresh sampling a transient
806.25 mV while the accepted target is 800 mV. Test E:/T227-64.zip on
T227U with repeated KA offset apply and reset, including an active
gear 0 and a transition to lower gears. Check the programmed slot,
physical readback, VSRAM, and suspend/resume. Keep the stock rail
limits and the 6.25 mV step. Per-app OC profiles depend on a verified
apply and restore path. The T225 rail implementation was unchanged.
See the runtime log and build ledger before packaging a release.

#64 passed 40 live apply/reset cycles using KA's sysfs sequence.
The trace verified three formerly failing one-step readbacks
settled to the exact target. Stock rails and the original clock
ceiling were restored. Suspend/resume and KA UI persistence are
still open. See the 2026-12-01 runtime log.

### T227U LZ4 v1.12.0 build #66

Local candidate `E:/T227-66.zip` uses source `8ca1c9040`.
The linked kernel, codec compatibility, vendor gate, module imports and
host repack passed. Confirm the tablet boots, then verify swap reads and
writes at the user's existing ZRAM settings with dictionary off and with
the same trained dictionary used on #64. Use matching workloads and watch
ZRAM I/O errors and compressed size before carrying the port to T225.
See the build ledger for hashes.

#66 booted and passed the live ZRAM round trip with and without a
dictionary. KA's 16,235-byte live dictionary remained active. The stock
FPSGO module's XGF warnings match prior boots. The user shelved the
`up_param` artwork change. Matched #64/#66 workload measurements remain
open. See the runtime log.

### GrabBag LZ4 device release builds

T227U #66 rebuilt to the exact tested raw image. SM-T225 #5 uses
the separate T225 branch and CRC gate. SM-T220 #1 uses the Wi-Fi
configuration and preserves the boot DTB. The T225 and T220 completed
host verification and still need their first device boot on these
ZIPs. See both branches' build ledgers for artifacts and checks.

### T227U #70 LZ4 dictionary sampling

`E:/T227-70.zip` carries the sampled, shared-table compressor in
`b3089bb6a`. The CRC gate, recovery repack, round trips and
standalone tablet codec test passed. After the user flashes #70,
rerun the #66 `zram_no_coverage_cpu` fixture through the temporary
ZRAM block device. Compare both modes with #66 and check a covered
corpus as well before promoting this to a release.

#70 booted and passed zero-coverage tests. The matched comparison
reduced the dictionary-on write throughput penalty from 35% to 13%.
The next live check is a covered workload to measure compression
ratio and performance with a trained dictionary.

The original covered synthetic workload passed on #70. The compressed
payload with a dictionary grew by 0.57%, or 65,136 bytes from 32 MiB of
input. Dictionary-off sizes matched. Actual workload data remains
outside this benchmark.

## 2026-12-26 · Shared dictionary build checkpoint

Retained the 16 KiB trainer default after the held-out live test and
built the same #70 codec for all three targets in their existing configs
and output trees. T227U #70 is device-tested. T225 #6 and T220 #2 passed
their host codec, vendor CRC and installer gates. After testers flash
their model ZIP, confirm boot and connectivity, then check isolated ZRAM
readback with a dictionary loaded before setting disksize. Build IDs,
source commits, checksums and evidence paths are in the build ledger.

The user requires one release tag and one GitHub release per rollout.
The shared `grabbag-22x-20261226` release carries all three ZIPs.

## Integration branch

Start ongoing GrabBag work on `main`. The branch was fast-forwarded
from `41764aea9` to the shared release tree `3b5d0cafd` before this
documentation update. The released T225 #6 source remains pinned at
`c92a0c402c4f18b5509ff309ee31a832741fc98a`. Its separate build tree
preserves the released CPU policy and vendor ABI. The verified images
and release tag remain unchanged.

## Shelved experiment: reusable CPU OC test bin

The user requested a pause after the firmware investigation. The
[findings and implementation plan](TODO.md#shelved-reusable-cpu-oc-test-bin)
record the proposed boot-time slot 0 override, captured-boot header
replay, and device checks. Resume only when requested.
