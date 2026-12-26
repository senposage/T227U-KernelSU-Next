# T227U runtime test log

This is the durable companion to `BUILD_LEDGER.md`: it records device-side
experiments, their exact temporary settings, raw-capture locations, and the
observed result. A setting is never considered release policy merely because
it was tested here.

## R-20261120-ZRAM-MAP-LOAD

### Basis

- Device kernel: `4.19.191-28847731-abT227USQSCEYE2`.
- Baseline swap: one manual LZ4 ZRAM device, `/dev/block/zram0`, 2 GiB logical
  capacity, priority `-2`, seven compression streams, `page-cluster=0`.
- No disk-backed swap was created or enabled. The vendor automatic RamPlus
  fstab entry was already disabled manually; B-20261120-VR-INSTALLER packages
  the same persistent change in `E:\\T227U-VR.zip`
  (`59f689a28162ed012c1ad87b42f6a525e32aa58016edeefb8d2d62e68457fcd7`).
- All VM settings below are runtime-only. Nothing has been written to a
  ramdisk, vendor fstab beyond the RamPlus disablement, or Kernel Adiutor's
  apply-on-boot state.

### Capture A: aggressive temporary profile

- Temporary values: `swappiness=180`, `vfs_cache_pressure=125`,
  `min_free_kbytes=16384`, `watermark_scale_factor=64`; LZ4 and
  `page-cluster=0` unchanged.
- Duration: 112 samples / 258 seconds through map load and two races.
- Peak ZRAM: 1,499 MiB logical pages using 569 MiB physical ZRAM memory.
- Delta swap traffic: 1,866 MiB in and 1,963 MiB out.
- Peak memory PSI (`avg10`): `some=22.75%`, `full=9.12%`.
- Kernel `oom_kill=0`; Android lowmemorykiller killed background processes to
  protect the foreground game when free swap crossed its 417,788 KiB guard.
- Raw files: `E:\\T227U-race-20261120-live.log` and
  `E:\\T227U-race-post-logcat.txt`.

### Capture B: conservative temporary profile

- Temporary values: `swappiness=100`, `vfs_cache_pressure=100`,
  `min_free_kbytes=6484`, `watermark_scale_factor=10`; LZ4 and
  `page-cluster=0` unchanged.
- Short post-map-load race segment: 41 samples. Peak full PSI fell to 4.54%,
  with 189 MiB in / 446 MiB out. This was encouraging but not a clean full
  map-load comparison.
- Raw files: `E:\\T227U-race-conservative.log` and
  `E:\\T227U-race-conservative-post-logcat.txt`.

### Capture C: conservative profile, marker-separated

- Capture began at the launcher. User markers identify map load, race start,
  race end, and return to menu in the raw log.
- Launcher (136 seconds): peak full PSI `0.58%`.
- Map load (23 seconds): 626 MiB swap-out, 133 MiB swap-in, 58,407 direct
  reclaim pages, peak `some=17.56%` / `full=8.99%` PSI. This is the dominant
  pressure event.
- Race (44 seconds): no direct reclaim, 246 MiB swap-out / 100 MiB swap-in,
  peak full PSI `2.74%`.
- Post-race demo (39 seconds): 139 MiB swap-out / 103 MiB swap-in, peak full
  PSI `4.38%`.
- Kernel `oom_kill=0`. At map load, lowmemorykiller observed a transient
  13,512 KiB free-swap trough and 212% thrashing, then killed lower-priority
  GMS/YouTube/keyboard/background processes. This trough is shorter than the
  two-second sampler interval and must not be inferred from its recovered
  minimum alone.
- Raw files: `E:\\T227U-race-conservative-clean.log` and
  `E:\\T227U-race-conservative-clean-post-logcat.txt`.

### Current conclusion and pending A/B

- Keep the conservative profile for testing; it improves steady-race pressure
  versus the aggressive profile.
- Do **not** add disk-backed swap: it would defer the lowmemorykiller while
  converting the map-load burst into slow-storage stalls.
- A reboot was approved for a 3 GiB *logical* ZRAM capacity A/B. This does
  not reserve 3 GiB of physical RAM; physical use will be judged by
  `/sys/block/zram0/mm_stat`, PSI, and lowmemorykiller records.
- Post-boot setup succeeded on 2026-11-20: `/dev/block/zram0` is 3,145,724
  KiB at priority `-2`; `disksize=3221225472`; LZ4 is selected; and the
  conservative VM profile was restored. The kernel readback clamps
  `max_comp_streams` to `3` (not the requested seven), so three is the actual
  tested value.
- The first reinitialization attempt was rejected safely because this Toybox
  `swapon` rejects an explicit negative `-p` priority. Its rollback left ZRAM
  offline rather than pretending success; the immediate repair used Toybox's
  default `swapon` priority, which read back as the original `-2`.
- Pending: repeat the marker-separated launcher → map-load → race capture on
  this 3 GiB logical-ZRAM configuration before drawing any conclusion.

### R-20261120-ZRAM-3G result and rollback

- Marker-separated 3 GiB run: map load (15 seconds) produced 227 MiB
  swap-out, 46 MiB swap-in, 144,418 direct-reclaim pages, and `full` PSI
  `3.95%`; the 108-second race produced 554 MiB out / 173 MiB in and peak
  full PSI `1.77%`. The larger device reduced full-system stalls but did not
  solve the allocation burst.
- Lowmemorykiller's guard grew with swap capacity from 417,788 KiB to
  629,144 KiB. During the run it still observed 62,840 KiB free swap with
  200% thrashing, then killed background work repeatedly. At 16:52:35 it
  killed `com.gameloft.android.ANMP.GloftA9HM` itself. This is a failed
  configuration for this latency target.
- Raw files: `E:\\T227U-race-zram3g-clean.log`,
  `E:\\T227U-race-zram3g-markers.log`, and
  `E:\\T227U-race-zram3g-post-logcat.txt`.
- Restored state: after a safe reboot, vendor RamPlus correctly left ZRAM
  unconfigured; manual 2 GiB ZRAM was recreated and verified with LZ4,
  priority `-2`, `page-cluster=0`, and the conservative VM profile.
  The active-kernel readback clamps compression streams to `3`.
- Decision: retain 2 GiB logical ZRAM as the tested ceiling. Kernel Adiutor
  follow-up must expose `watermark_scale_factor`, represent ZRAM readback,
  select LZ4 when the kernel advertises it, and keep this profile opt-in;
  it must not expose the failed 3 GiB setting as a default.

## R-20261120-DIRECT-LZ4-MAP-LOAD

- Test kernel: T227U-LZ4 build #19, source `cbddad6a1`.
  Kernel Adiutor applied 2000 MiB LZ4 ZRAM, priority `-2`, without
  disk swap. VM profile was `100/100/6484/10/0` for swappiness, cache
  pressure, min-free KiB, watermark scale and page-cluster respectively.
- Map-load marker: device epoch `1795227754`. LMKD killed game PID
  11539 at `1795227764.825`, its foreground score was `0`, and the
  kill record listed 1,371,760 KiB RSS and 132,280 KiB of swap. LMKD
  cited a breached minimum watermark and 24,568 KiB of usable swap
  against its 409,596 KiB threshold. Device property
  `ro.lmk.swap_free_low_percentage` read back as `20`.
- Samples bracketing the marker and kill show about 139 MiB swap-out,
  7 MiB swap-in, 115,293 direct-scan pages and peak sampled full memory
  PSI of 3.57% through the kill. Kernel OOM kills and first three ZRAM
  I/O error counters remained zero in this window.
- Raw `SwapFree` was about 1.5 GiB in the samples around the kill.
  AOSP LMKD caps reported usable ZRAM swap at an estimate based on
  free RAM and inactive file cache. See
  [AOSP LMKD get_free_swap](https://android.googlesource.com/platform/system/memory/lmkd/+/refs/heads/main/lmkd.cpp#1999).
  This explains why LMKD can report much less headroom than raw
  `SwapFree`. Earlier LMKD-reported troughs above should also be read
  as LMKD's estimate rather than proof that ZRAM filled.
- Result: map-load run terminated, so no race measurements exist. The
  earlier run and this run cannot establish a codec regression. Repeat
  against the original path at exactly 2000 MiB, using the same map,
  post-boot settling time and background workload.
- Local logs: `E:\T227U-LZ4-AB-20261120-211926.log` and its
  `-markers.log`, `-lmk.log` and `-kernel.log` companions.

### Worst-case retry on the same boot

- The second map load started at device epoch `1795227941`, followed by
  the user-reported race start at `1795227965`. The game reached the race
  and PID 16181 survived through the capture's last sample at
  `1795228065`. The user confirmed the race finished after the sampler
  ended. The report was marked at `1795228144`, with the same PID alive,
  no ZRAM I/O errors and no kernel OOM kills. This is a finish
  confirmation, so the report timestamp is excluded from the race timings.
- The samples bracketing map load showed 345 MiB of swap-out, 92 MiB
  of swap-in, 165,836 direct-scan pages and a peak memory full PSI
  `avg10` of 9.07%. Sampled I/O full PSI reached 17.43%.
- From the sample just before race start through capture end, the
  system reported 459 MiB of swap-out, 82 MiB of swap-in and 66,149
  additional direct-scan pages. Direct scanning stopped increasing
  late in the run. Peak physical ZRAM use was about 495 MiB.
- LMKD killed background processes. No foreground game kill, kernel
  OOM kill or ZRAM I/O failure was observed during the retry.
  The first attempt and this retry demonstrate variable app survival
  under a worst-case workload. Reusing the same boot after the first
  LMKD cycle changes the starting state and prevents a matched A/B.
- The retry is in the same capture and marker log, with filtered
  LMKD events in `E:\T227U-LZ4-AB-20261120-211926-retry-lmk.log`.

## R-20261120-LZ4M-PAGE-IN

- Modular LZ4 build #20, 2000 MiB LZ4 ZRAM, conservative VM profile.
  Map load marked at device epoch `1795229124`. The race started at
  `1795229175` and the capture stopped there as requested.
- From the last sample before map load to the race-start readback,
  `pswpin` rose by 16,659 pages (65 MiB) and `pswpout` rose by
  135,599 pages (530 MiB). ZRAM was the only active swap device.
  Game PID 11010 survived. ZRAM I/O errors and the kernel OOM count
  stayed at zero.
- Result: the modular backend passed the live page-in check through
  race start. This run did not collect full-race timing.
- Local logs: `E:\T227U-LZ4M-20261120-214256.log` and
  `E:\T227U-LZ4M-20261120-214256-markers.log`.

## R-20261120-LZ4D-ASPHALT

- Kernel #22 with the original 16 KiB Asphalt dictionary loaded by KA
  and 2040 MiB of logical ZRAM. Map load was marked at device epoch
  `1795232047` and race start at `1795232097`. The same game PID
  remained alive through the later training capture. LMKD killed
  background processes. Kernel OOM and ZRAM I/O error counters
  stayed at zero.
- Between the nearest samples before the map and race markers, the
  tablet swapped in about 158 MiB, swapped out 673 MiB and added
  236,305 direct-scan pages. Near race start, 1,031 MiB of logical
  pages occupied about 341 MiB of physical ZRAM. Earlier plain-LZ4
  runs reported about 34 to 38% physical/logical at comparable
  footprints. The runs use different starting states and cannot
  establish a causal speed or memory improvement.
- Fresh training capture at epoch `1795232289`: 32 MiB from the
  same four offsets in the live game Java heap, with 844 nonzero
  pages. Memory capture activity is excluded from performance
  interpretation.
- Cross-check using LZ4 CLI compressed size, relative to plain LZ4:

  | Held-out capture | Pages | Original 16 KiB | Retry 16 KiB |
  | --- | ---: | ---: | ---: |
  | Original | 40 | 30.29% smaller | 22.01% smaller |
  | Retry | 85 | 13.33% smaller | 25.46% smaller |

  The diagonal compares held-out pages from the candidate's own
  session. The off-diagonal compares separate runs of the same
  workload. None of these are kernel throughput measurements.
- Local logs: `E:\T227U-LZ4D-20261120-223204.log`,
  `E:\T227U-LZ4D-20261120-223204-markers.log`, and
  `E:\T227U-LZ4D-20261120-223204-lmk.log`.
  The cross-check JSON and retry dictionary are local under
  `E:\zram-bench-20261120`. The retry dictionary was not applied.

### Retry dictionary after reboot

- The retry candidate was installed later on request. Its SHA-256 was
  verified before and after reboot:
  `7a9dd6d89f4a9f52e69f51877efcf3d57256506cfeb7662ff6e7c03493b9acea`.
  ADB confirmed a new boot ID and 16,384 dictionary bytes active on
  2040 MiB ZRAM at priority `-2`, with zero ZRAM I/O errors.
  The original dictionary remains backed up locally.
- The extended trainer captured two timed samples of a synthetic ARM64
  process over rooted ADB on the tablet. It collected 162 pages each
  time, retained 131 usable unique pages overall, and produced a
  16 KiB dictionary. The original file-input training workflow also
  passed. Synthetic process and dictionary artifacts were temporary.

## 2026-11-21 build #25 boot and FPSGO

- ADB verified kernel stamp `#25 SMP PREEMPT Sat Nov 21 01:43:22 EST 2026`
  and `sys.boot_completed=1`. The WLAN interface had an IPv4 address.
- ADB identified the stock vendor partition as `SM-T227U`,
  incremental build `T227USQSCEYE2`, with Verizon sales code `VZW`
  and bootloader `T227UVLSCFYE2`. These values identify the XGF
  compatibility target independently of the T225-derived source tree.
- ZRAM activated at 2040 MiB and priority `-2` with the existing
  16,235-byte test dictionary. The kernel reported 101 swap-ins and
  4,597 swap-outs with all four ZRAM I/O counters at zero.
- `/sys/kernel/fpsgo/common/fpsgo_enable` returned `1`. The in-tree
  FPSGO v3 and XGF sysfs nodes are present. Frame activity during a
  game and XGF runtime estimation still need verification.
- The stock `fpsgo.ko` SHA-256 matched the archived module. Eight of
  its 16 XGF imports are exported by #25, including the callback
  pointer globals and `notify_xgf_ko_ready`. Boot logs report the eight
  implementation functions as unresolved:
  `xgf_ko_init`, `xgf_est_runtime`, `xgff_est_runtime`,
  `xgff_update_start_prev_index`, `xgf_ema2_init`,
  `xgf_ema2_predict`, `fpsgo_xgf2ko_calculate_target_fps`,
  and `fpsgo_xgf2ko_do_recycle`.
- The module initializer calls `xgf_ko_init`, fills the callback pointer
  globals, and then calls `notify_xgf_ko_ready`. The in-tree
  `init_xgf_ko()` performs tracepoint setup at kernel boot. Restoring
  vendor parity requires a provider for the missing functions with the
  matching ABI and lifecycle.
- The ten archived T227U vendor modules were checked for a definition of
  `xgf_ko_init`. None supplied it.

## 2026-11-21 build #30 ComboA command-history A/B

- ADB confirmed booted build #30 from `T227U-IO.zip`. FreeKiosk
  (`com.freekiosk`) and tinyCam Pro (`com.alexvas.dvr.pro`) were
  force-stopped before testing and remained stopped through the run.
  Kyber was active on `mmcblk0`, and CPUs 0, 5, and 6 remained
  online in the before and after snapshots.
- The harness created and synced a 192 MiB scratch file on F2FS.
  It validated the file's allocated extents with FIEMAP and used
  direct reads of those extents from the userdata block device.
  Each trial used the same 4,096 random 4 KiB reads and 1,024
  sequential 128 KiB reads at queue depth one. Test data was removed.
- One warm-up was followed by eight trials, with history
  on/off/off/on/off/on/on/off. The earlier zero-delta readings were
  traced to disabled block I/O accounting. Both modes then ran with
  accounting enabled, and each completed trial advanced
  `mmcblk0` by 294,912–294,960 read sectors.

| Direct reads | History on, MiB/s | History off, MiB/s | On p95 / p99, µs | Off p95 / p99, µs |
| --- | ---: | ---: | ---: | ---: |
| Random 4 KiB | 25.26 | 25.07 | 189 / 213 | 196 / 221 |
| Sequential 128 KiB | 203.59 | 204.60 | 724 / 759 | 717 / 756 |

- Entries are medians of four trial summaries per mode. Sequential
  throughput was 0.5% higher with logging off. Paired throughput
  and tail-latency differences changed direction across trials.
  This run showed no consistent read performance gain from disabling
  command history.
- All reads completed. The kernel log showed no new MMC or F2FS
  messages during the measured run. The eMMC reported life-time
  estimates `0x01 0x01` and pre-EOL status `0x01` before and after.
  Restored command history to on and block I/O accounting to off.
  The scripts, trial data, and health snapshots are archived locally at
  `/home/legit-su/t227u-io-ab-20261121.0RMvoZ`.

## 2026-11-21 CPU hotplug and MicroG install on build #30

- The initial online mask was `0,5-6`. CPUFreq listed the performance
  policy as CPUs 0–3 and the efficiency policy as CPUs 4–7. Both
  online little cores ran an affinity-pinned workload at full load.
  An unpinned six-worker run saturated the three available cores.
- The final PPM policy requested four cores per cluster and its thermal
  limit was inactive. The KA settings contained 18 legacy per-core
  online or chmod records. Those records offlined CPUs 1–4 and 7
  and set the node permissions to 0444. The user settings were backed
  up locally before removing those records. All other records were
  preserved. The affected node permissions were restored and the
  tablet reported `0-7`.
- A three-second unpinned eight-worker run advanced the busy
  counters for little CPUs 4–7 by 300, 302, 301, and 299 ticks.
  The mask remained `0-7` after the load. Both CPUFreq policies
  retained their governor and frequency limits.
- The ReVanced MicroG install used ART's `speed` compiler filter
  for ARM64 and ARM. The two passes completed successfully in 70.6
  and 71.7 seconds. A live sample showed the compiler using about
  4.5 cores with low I/O wait. Android reported the app installed.
- Settings backup and the list of removed entries are private at
  `/home/legit-su/t227u-hotplug-20261121.caON3A`. The updated KA
  APK was installed. Android returned the expected APK checksum
  and CPU online mask `0-7`.

### Internal eMMC speed with all eight CPUs online

- After the CPU recovery and MicroG installation, #30 reported
  CPUs 0–7 online and the `mq-deadline` scheduler. The benchmark
  used three queue-depth-one direct read trials on the physical
  userdata extents of a 192 MiB scratch file.
- Median sequential 128 KiB read was 214.20 MiB/s. The three runs
  reported 217.56, 214.20, and 203.89 MiB/s. Median random 4 KiB
  read was 29.78 MiB/s (about 7,623 IOPS). The three runs reported
  29.90, 29.78, and 21.42 MiB/s. Median run p99 was 777 µs
  sequential and 199 µs random.
- The 192 MiB F2FS scratch-file write including fsync was 103.19
  MiB/s. The raw partition was opened read-only and the scratch file
  was removed. Each read trial advanced the eMMC sector counter
  by at least the expected 425,984 sectors.
- Command history was on during the measurement. It was turned off
  afterward per the user's preference. The original block I/O
  accounting state was restored. Local log and harness
  `/home/legit-su/t227u-raw-io-20261121.UwKFSV`.

## 2026-11-21 eMMC scheduler and writeback tuning

- The SM-T227U ran build #30 with all eight CPUs online and ComboA
  command history off. The starting queue settings were
  `mq-deadline`, a writeback throttling target of 2,000 µs,
  128 requests, and 128 KiB readahead.
- Nine interleaved scheduler trials used a 192 MiB F2FS scratch
  file. Each ran 4,096 direct 4 KiB random reads and 1,024 direct
  128 KiB sequential reads through allocated userdata extents.
  The mixed test repeated the random reads while a background
  scratch-file writer flushed each 1 MiB of data. eMMC sector
  counters confirmed the I/O, and the raw partition was read-only.

| Scheduler | Random 4 KiB alone, MiB/s | Sequential alone, MiB/s | Mixed random p99, ms |
| --- | ---: | ---: | ---: |
| mq-deadline | 29.30 | 196.70 | 7.66 |
| Kyber | 28.19 | 204.17 | 7.69 |
| none | 31.20 | 215.43 | 12.02 |

- The latency-focused comparison brought `mq-deadline` forward
  into nine interleaved writeback-target trials.

| Writeback target | Mixed read throughput, MiB/s | Read p95, ms | Read p99, ms | Writer, MiB/s |
| --- | ---: | ---: | ---: | ---: |
| 1,000 µs | 3.67 | 7.14 | 7.35 | 61.99 |
| 2,000 µs | 3.42 | 6.67 | 8.16 | 63.23 |
| 4,000 µs | 3.46 | 8.06 | 8.29 | 61.30 |

- Values are medians of per-trial summaries. Setup, reads, and
  write contention used disposable files. Local harness and
  per-trial data are at `/home/legit-su/t227u-io-tune.qJYDWZ`.
- A repeated 2,000/1,000/1,000/2,000 µs comparison did not
  reproduce the first-pass p99 gain. The two-trial median
  p99 was 8.82 ms at 2,000 µs and 11.97 ms at 1,000 µs.
  The 2,000 µs setting also had higher read and write throughput
  on the repeat, so it remained the writeback target.
- Tested `mq-deadline` batch sizes 0 and 4 in six interleaved
  mixed trials using 2,048 direct reads each. At batch 4, reads
  reached 3.84 MiB/s and p99 was 7.63 ms. At batch 0, reads
  reached 3.06 MiB/s and p99 was 8.31 ms. The three batch-4
  p99 values were 7.63, 7.66, and 7.63 ms, below all three
  batch-0 results. Writer throughput rose from 59.81 to 64.19
  MiB/s.
- Applied `mq-deadline` with `fifo_batch=4` and
  `wbt_lat_usec=2000` for the current boot. ADB readback after
  a dwell confirmed both values. The tablet kept 128 requests,
  128 KiB readahead, eMMC command history off, and CPUs 0–7
  online. The kernel log showed no matching MMC or F2FS errors.

### Buffered readahead and the tablet's saved I/O profile

- The earlier scheduler trials used direct reads. The readahead
  follow-up held `mq-deadline`, `fifo_batch=4`, and
  `wbt_lat_usec=2000` fixed. Each setting ran three trials of
  a 96 MiB buffered sequential read and a 16 MiB buffered read
  made up of shuffled groups of four adjacent 4 KiB pages.
  The test evicted only its scratch file's cache between runs
  and verified eMMC sector counts.
- The Samsung queue accepts only the `temporary N` form of a
  write to `read_ahead_kb`. The former KA entry used a plain
  numeric write, and the active value had remained 128 KiB.
  Every measured setting was read back before the trial.

| Readahead | Sequential, MiB/s | Sequential p99, µs | Clustered, MiB/s | Clustered p99, µs | Clustered physical reads, MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| 32 KiB | 158.49 | 264.6 | 22.68 | 351.1 | 60.00 |
| 64 KiB | 207.11 | 326.0 | 22.59 | 340.2 | 60.00 |
| 128 KiB, small-window pass | 250.88 | 461.5 | 24.86 | 393.5 | 52.00 |
| 128 KiB, large-window pass | 255.46 | 411.4 | 24.15 | 407.5 | 52.00 |
| 256 KiB | 283.00 | 678.1 | 24.35 | 402.5 | 51.95 |
| 512 KiB | 298.64 | 1220.8 | 19.91 | 549.7 | 84.00 |
| 1024 KiB | 296.99 | 2363.4 | 19.89 | 551.5 | 84.00 |

- Kept 128 KiB as the balanced setting. Against 64 KiB in the same
  pass, it read about 21% faster sequentially and 10% faster in
  clusters, with 8 MiB less physical cluster traffic. The 64 KiB
  setting reduced clustered p99 by about 53 µs. The larger windows
  traded away tail latency or clustered throughput.
- Applied the chosen settings live and stored the four commands in
  the device's enabled KA I/O Apply on Boot category. The sequence
  selects `mq-deadline`, writes `fifo_batch=4`, writes
  `wbt_lat_usec=2000`, then writes `temporary 128` to
  `read_ahead_kb`. Verified the live values and read back the
  persisted settings after reopening KA. A reboot replay is pending.
- Local benchmark harness and results
  `/home/legit-su/t227u-readahead.bFIMn7`. Private backup of
  the tablet's KA settings
  `/home/legit-su/t227u-io-default.3VOF6d`.

## 2026-11-21 T227U VCORE gear audit

- Asked the running T227USQSCEYE2 build #30 for
  /sys/devices/platform/10012000.dvfsrc/10012000.dvfsrc:dvfsrc-up/dvfsrc_opp_table.
  It reported firmware type 2, four VCORE gears, three DDR rates,
  and sixteen combined levels. Matching the MT6765 firmware table
  indices, VCORE OPPs 0 through 3 are 800, 700, 675, and 650 mV.
  The independent dvfsrc_dump read the idle PMIC rail at 650 mV.
  The OC voltage printed by the GPU OPP table is nominal. All GPU
  requests above 700 mV select VCORE OPP 0, whose firmware target
  on this tablet is 800 mV, including the 825 mV nominal request
  in GPU test build #33.
- The active MT6765 driver in kernel/drivers/soc/mediatek/mtk-dvfsrc.c
  uses the mt6761_set_vcore_level handler. Its two-bit request field
  already encodes all four gears. The kernel reads their voltages
  through the secure VCOREFS service. Extending the GPU or Linux
  DVFSRC table alone cannot address a fifth gear.
- The linked spm_dvfs_pwrap_cmd helper submits a secure PMIC-wrapper
  command. The MT6768 driver uses it to change an existing gear, but
  its driver and slot mapping are separate from the MT6765 build.
  T227U firmware support and the command slot for its top gear have
  not been confirmed. If supported, reprogramming an existing gear
  changes shared VCORE for every requester of that gear. The legacy
  GPU fixed-voltage path writes the shared regulator directly and
  does not check the regulator return code.
- Read-only audit. There was no firmware, voltage or clock write,
  and no reading of the top gear under a sustained workload.

### Build #33 at 825 MHz

- The user reported that the tablet held the 825 MHz setting. An
  ADB read showed build #33 on Segment 3 with the ceiling and
  operating point at 825 MHz and measured clock at 824.992 MHz.
  VCORE OPP 0 read back as 800 mV in both GPU and DVFSRC dumps,
  versus the nominal GPU table entry of 825 mV. The GPU driver
  reported VSRAM at 875 mV. No limit was active. This was a
  point-in-time read with zero instantaneous GPU utilization.

## 2026-11-22 GPU 1 GHz and VCORE command identification

- On build #34 the user observed immediate visual corruption at
  1,000 MHz and reported that the tablet remained responsive.
  Later ADB reads showed the ceiling back at 900 MHz with a
  399.952 MHz idle clock. The GED log counted 29,055 ms at its
  nominal 1 GHz OPP and 328 ms at 975 MHz. These are software
  residency counters. The sample did not confirm an exact 1 GHz
  hardware clock or sustained rendering stability.
- The filtered post-event kernel and logcat snapshots contained
  no matching GPU faults, hangs, resets, or timeouts. Clock and
  rail were read only. The observation does not isolate voltage
  margin from the experimental divider or other clock behavior.
- Confirmed the live SPM command words on this firmware were
  0x152a002d, 0x152a0025, 0x152a001d, 0x152a0019, 0x152a0015.
  MT6357 register 0x152a is the VCORE voltage selector. Using the
  regulator driver's 518,750 µV base and 6,250 µV step, these
  commands decode to 800, 750, 700, 675, and 650 mV. The stock
  DVFSRC table exposes four requestable gears. The existing
  800 mV top gear matched command slot zero and regulator readback.

### Build #36 first device test

- Build #36 booted. The user tried the 806250 µV write and saw
  a zero GPU voltage reading. ADB confirmed the new sysfs file
  returned EOPNOTSUPP on read, the same preflight that guards
  writes. The SPM command still read 0x152a002d (800 mV).
  Independent DVFSRC readback showed 700 mV at active gear 1
  while the GPU-specific sample showed zero. No evidence of a
  successful SPM write appeared in this run.
- Build #37 validates the top gear through the power driver's
  normalized table, which numbers the highest voltage as OPP 0.
  Its readout keeps showing the independent rail voltage and
  active gear even when the command layout cannot be verified.

### Build #37 VCORE write confirmed under load

- Build #37 booted and the user applied 812500 µV. The first
  host check read programmed_uv=812500, live_uv=700000 and
  active_gear=1. A later check with Asphalt in the foreground
  read programmed_uv=812500, live_uv=812500 and active_gear=0.
  This confirms both the firmware slot write and the PMIC
  readback at top gear. No frequency stability claim follows
  from this voltage sample.

### MT6357 SRAM rail readback

- On running build #37, the MT6357 regulator sysfs reported
  vsram_others at 900000 µV while VCORE was in gear 1 at
  700000 µV. The GPU's separate 875 mV VSRAM readout comes from a
  constant in __mt_gpufreq_get_cur_vsram_volt. The MT6765 GPU
  header defines a nominal 100 mV buck variation minimum, but this
  driver does not use it to check the GPU VCORE transition or the
  shared-rail SPM command. The tested 812.5 mV VCORE value was
  read in an earlier, separate sample. A simultaneous high-load
  VCORE/SRAM margin and the board's actual minimum differential
  have not been established. If vsram_others stays at 900 mV and
  is the rail used by GPU SRAM, 900 mV VCORE would leave zero
  nominal headroom.

### Build #37 at a 950 MHz ceiling

- The user reported near stability at a 950 MHz ceiling and an
  825 mV top VCORE target. Two of five paired regulator samples
  measured 825 mV VCORE in gear 0 and 900 mV on vsram_others.
  The other three measured 700 mV VCORE in gear 1 while
  vsram_others stayed at 900 mV. The gear 0 samples establish a
  75 mV measured difference between these two rails at that
  operating point. They do not establish the GPU SRAM's minimum
  required difference or verify that 950 MHz was active at the
  instant of either voltage read.

### SM-T227U GPU logic and SRAM rail trace

- The live build #37 device tree maps /gpufreq/vcore-supply to
  phandle 0x37, the MT6357 buck_vcore. The modem driver's
  _vcore-supply also points at 0x37. GPU OPPs request a gear on
  this shared buck through MTK PM QoS. The experimental control
  changes SPM slot zero for the MT6357 VCORE selector at 0x152a.
  The GPU node has no software SRAM regulator binding and the
  override does not write an SRAM selector.
- The distinct MT6357 ldo_vsram_others uses phandle 0x90.
  The MT6765 reference drawing and an FCC-filed MT6765 phone
  schematic route VSRAM_OTHERS_PMU to the DVDD_MFG_SRAM pin.
  This is strong corroboration of the GPU SRAM rail. The
  T227U FCC exhibit lists its board schematic as confidential
  and exposes metadata only. The tablet-specific physical
  connection remains inferred.
- The PMIC driver reads each live voltage selector from its
  DA_VOSEL register. The sysfs number is the selected setting
  in microvolts. It is not an analog waveform or a measurement
  of droop or transient overshoot. The 875 mV GPU debug VSRAM
  value is hard-coded. The regulator readings for vsram_others
  stayed at 900 mV in the sampled VCORE gears, including the
  earlier 825 mV gear 0 test.
- The GPU source defines a 100 mV minimum variation but never
  uses that constant to check a transition. The springboard
  helper references only the 250 mV maximum, and the override
  does not enforce a VCORE-to-SRAM differential. With a 900 mV
  SRAM setting, 800 mV VCORE gives a nominal 100 mV gap, 825 mV
  gives 75 mV, and 900 mV gives zero. The #38 software maximum
  is not a qualified operating point. Hold the upper end of
  that experiment pending validation of SRAM headroom. No
  voltage or clock change was made during this trace.
- References: [MT6765 reference schematic, sheet 4](https://raw.githubusercontent.com/bizoonydb/digital-board/main/RDM6-Schematic.pdf#page=4),
  [FCC-filed MT6765 power schematic](https://fccid.io/m/0e8258fe1a39385ee4d997f156589bd8e3373a6579d5f0d2d233125ce3231059.pdf#page=1),
  and [SM-T227U FCC exhibit list](https://fccid.io/ZCASMT227U).

### VSRAM_OTHERS adjustment feasibility

- The MT6357 regulator driver exposes a voltage selector for
  ldo_vsram_others with 6.25 mV increments. Active and sleep
  selector fields are distinct. The source also names a
  tracking-status field. The presence of that field does not
  demonstrate an active VCORE-to-VSRAM tracking mode on the T227U.
  The established PMIC measurements showed 900 mV on this rail
  while VCORE changed across gears. VSRAM_PROC is a separate LDO.
- With VCORE at 875 mV, an SRAM rail of 975 mV would give a 100 mV
  gap. At the lowest published awake VCORE gear of 650 mV, the
  same fixed SRAM setting yields a 325 mV gap. That is below
  the proposed 350 mV comparison limit but above the 250 mV
  spread listed in this GPU driver. Voltage during suspend has
  not been established. Any coupled implementation needs to
  verify ordering, both rail readbacks, and every gear and
  suspend transition. No VSRAM change was made.

### Build #41 first boot

- ADB confirmed build #41 reached Android boot completion.
  The top VCORE ceiling reported 875000 µV. Before any
  test write, the DVS readback reported programmed and live
  VCORE at 800000 µV in gear 0, and the new SRAM control
  independently reported vsram_uv=900000, vcore_uv=800000
  and floor_active=0.

### Build #41 first live VSRAM write

- The user requested 925000 µV via the rail-test control. It
  reported vsram_uv=925000, vcore_uv=700000, active_gear=1
  and floor_active=1. The PMIC regulator class independently
  read 925000 µV. Top VCORE remained programmed at 800000 µV
  and the limit file advertised 825000 µV while the test was
  active. The sampled gap was 225 mV. No matching rail-test
  failure or VCORE checker line appeared in the kernel log.

### GPU voltage readout returning zero on build #41

- A 36-sample capture at the user's 843.75 mV top VCORE and
  950 mV VSRAM settings found 19 zero values in the legacy
  GPU dump. The independently read MT6357 VCORE selectors
  were 700 or 843.75 mV and VSRAM remained 950 mV. Neither
  regulator read zero. The GPU routine returns zero when its
  GPU power flag is clear, independent of shared VCORE.
  The flag printed later in the dump can change between
  those two reads during GPU gating.
- The legacy GPU dump also kept reporting a fixed 875 mV
  VSRAM during the capture. Logs are at
  /home/legit-su/t227u-20261122-rail-zero-samples.log.
  No voltage or clock change was made during capture.

### Build #44 gear-held VCORE readback

- With 962.5 mV VSRAM and gear 0 held, OPP0 had been written
  to 875 mV while the live rail initially stayed at 850 mV.
  A subsequent read measured 875 mV VCORE and 962.5 mV VSRAM,
  with the floor active. The planned gear cycle was skipped
  because the live rail had already reached the requested target.

### Build #47 elevated VSRAM with stale live VCORE

- On the SM-T227U running public r9, VSRAM read 1,000 mV,
  and the SRAM guard was holding gear 0. The SPM top VCORE
  slot read 900 mV while the regulator read 800 mV. This
  reproduced the difference between programmed and live
  voltage while the gear was held.
- The GPU stress-test node reported `g_opp_stress_test_state = 0`.
  KA's rail-test status referred to the elevated-VSRAM
  guard, which holds a minimum VCORE and blocks suspend
  while elevated. The inspection performed no rail writes.
- Build #48 addresses this case. Hardware confirmation of
  the live-voltage refresh is pending.

### KA 267 to 268 on build #48

- The SM-T227U was running #48 on November 27, 2026. KA 267
  had saved a legacy per-bin voltage write and an 800 MHz
  clock ceiling, but its boot settings contained no shared SRAM
  or VCORE targets. CMD4 in the kernel dump encoded 650 mV.
- KA 268 installed in place. The immediate reading showed
  900 mV VSRAM, 800 mV programmed VCORE, and no SRAM vote.
  Ordered boot restore with elevated SRAM and #49 remain
  pending hardware validation.

### Build #49 boot restore and screen-off observation

- On 2026-11-27 at 15:59 EST, KA 268 boot replay on the
  SM-T227U wrote 1,000 mV Shared VSRAM, 900 mV top VCORE,
  then the 1,000 MHz GPU ceiling. The kernel acknowledged
  both writes and read 900 mV live in gear 0. The SRAM floor
  flag was clear.
- After the user turned off the display, Android reported
  Dozing. DVFS reached gear 3 at 650 mV live VCORE while
  VSRAM was still 1,000 mV, the top slot stayed programmed at
  900 mV, and the clock ceiling stayed at 1,000 MHz. This
  confirms low-gear switching without a persistent SRAM vote.
- The suspend service and kernel both reported zero attempts
  and no failure. The screen-off observation did not exercise
  the DVFSRC system-suspend callback. Captured logs are at
  /home/legit-su/t227u-20261127-dvfs-rails-device.log.

### Forced deep suspend on build #49

- At 16:02 EST an ADB request for deep suspend with 1,000 mV
  VSRAM and a 900 mV programmed VCORE reached device suspend.
  10012000.dvfsrc:dvfsrc-debug returned -EBUSY (errno -16).
  The kernel recorded one failed suspend and zero successes.
- At 16:03 EST the stock control reduced the GPU ceiling to
  680 MHz, reset top VCORE to 800 mV and then reset VSRAM to
  900 mV. The deep-suspend write then succeeded. SPM reported
  the modem CCIF0 wake source and the success count rose to one.
  The cycle was brief. This run did not test elevated rails
  inside deep suspend.
- After wake the test restored 1,000 mV VSRAM, 900 mV programmed
  VCORE and the 1,000 MHz ceiling. The KA settings database was
  left intact. Capture is in
  /home/legit-su/t227u-20261127-dvfs-rails-suspend.log.

### Build #52 Asphalt load test with and without ZRAM

- On November 27, 2026, KA 270 and build #52 ran both tests at
  1,000 mV VSRAM, a 900 mV programmed VCORE slot and a
  1,000 MHz GPU ceiling. Both traces reached the 1,000 MHz
  OPP, with measured clocks near 1 GHz and 900 mV live VCORE
  in gear 0. Other samples read 700 mV live in gear 1.
  VSRAM was constant in the sampled data.
- The first boot replay had been canceled. ZRAM disksize was
  zero and no swap was active. Android lowmemorykiller killed
  the foreground Asphalt process, PID 13003, at 16:31:40 EST
  when the low watermark was breached and memory was thrashing.
  The kill reported 1,375,924 KiB RSS and zero swap for the process.
  Activity Manager recorded LOW_MEMORY.
- The retry ran with 2,040 MiB configured ZRAM, LZ4, and a
  16,384-byte loaded dictionary. Observed peak swap use was
  680,448 KiB (about 664 MiB). The game process, PID 16792,
  exited at 16:34:34 EST with EXIT_SELF and status 0.
- Local traces in the Windows workspace are
  t227u-asphalt-rails-20261127-162931.log (early first run),
  t227u-asphalt-live-20261127-163018.log (first load),
  and t227u-asphalt-zram-20261127-163343.log (retry).

## 2026-11-27 Reflex and SSPM CPU policy floors on build #54

- Live SM-T227U identified itself as build #54. KA's little-cluster
  driver floor read 400 MHz. The big cluster has no separate procfs
  user-floor setter. Linux reported 2550 MHz and 1900 MHz as the
  effective policy minimums for the big and little clusters.
- An isolated `power/cpu_frequency_limits` trace caught
  `ipi_cpu_dvfs_rt` writing both raised floors about every 20 ms.
  PPM simultaneously reported final base indexes 17 and 20
  (900 MHz and 400 MHz). The vendor IPI log format has a four-bit
  base field, so those values arrive as indexes 1 and 4, which
  exactly match the raised floors in the expanded tables. The
  receiver copies those indexes into both the DVFS state and
  Linux cpufreq policy. This code was already in the source
  before the Reflex port.
- Scoped sysfs bounds writes were accepted and overwritten. Restored
  the original sysfs modes, Reflex governor, rate limits and weight.
  The little-cluster driver floor remained 400 MHz.
- In a schedutil/Reflex/Reflex/schedutil run with the broken bounds
  held constant, the hardware PLL read 2382 MHz on the big cluster
  in all 288 samples. The little-cluster PLL averaged 1418 MHz on
  schedutil and 1650 MHz on Reflex during 48 idle samples per governor.
  During paired 80 ms bursts it averaged 1418 MHz and 1617 MHz
  respectively (96 samples per governor). The governor comparison
  still includes the faulty shared policy and is not a clean
  characterization of Reflex at the stock bounds.
- Any code fix needs to keep full-width policy bounds in the
  application processor, preserve the firmware packet layout and
  thermal limits, and validate the actual PLL against both ends of
  the table. Kernel code and build outputs were not changed.
  Raw captures are `reflex-pll-ab-20261127.log` and
  `reflex-sspm-floor-trace-20261127.log` in the Windows workspace.

## 2026-11-27 CPU peak verification on SM-T227U build #56

- Build #56 booted. Both CPU policy minimums matched the genuine
  idle bins at 900 and 400 MHz. The requested proc caps were
  2600 and 2300 MHz, but the effective Linux caps initially read
  2501 and 1800 MHz.
- A short paired, CPU-pinned load with temporarily raised Linux
  caps showed Linux reporting both peaks while direct PLL reads
  showed 1300 MHz big and 1799 MHz little.
- A separate test pinned each policy briefly to its requested peak
  using the driver endpoints. The SSPM limit and WFI requests and
  current-index fields all reported slot zero on both clusters.
  This produced the same PLL readbacks, corroborated by hardware
  performance counters at 1299 and 1799 million cycles per second.
  Both advertised peaks therefore failed the hardware clock test.
- Restored the requested 900 and 400 MHz floors and the original
  effective caps. Raw runs are in the Windows workspace under
  `reflex-peaks*56-*.log`. The SSPM result needs review before
  another kernel build.

## 2026-11-27 SM-T227U build #60 CPU and power baseline

- Android booted build #60 (`bc5a6454c`, `E:/T227U-PPM.zip`).
  With schedutil at boot, Linux reported 900–2501 MHz big and
  400–1800 MHz little. Reflex and the user's 2600/2300 MHz ceiling
  requests were present after KA applied. Both policy floors returned
  to 900/400 MHz after load. PPM can still temporarily raise an
  effective minimum during load.
- A pinned workload tested both governors with PPM allowing slot
  zero, the full requested 2600/2300 MHz ceilings, and both thermal
  and power-throttle policies inactive. Battery-current policy
  (DLPT) was active and allowed slot zero on both clusters.
- With Linux reporting 2600/2300 MHz under schedutil, the PLL read
  1250/1799 MHz, and performance counters measured 1249/1797
  million cycles per second. With Reflex, the PLL read 2382/1799
  MHz, and counters measured 2393/1796 million cycles per second.
  Firmware reported slot zero during the unrestricted run. Both
  advertised peaks still fail physical clock verification.
- Thermal subsequently set a 2000 mW CPU PPM limit at
  a sampled Linux thermal-zone temperature of 64.2 °C. PPM imposed
  maximum index 2 on both clusters, corresponding to Linux caps
  of 2501/2100 MHz. The forced test ran inside those limits and
  measured 2279/1578 MHz at the PLL and 2269/1578 million cycles
  per second. It verifies active thermal arbitration and cannot
  independently validate an unrestricted slot-zero transition.
- The test restored Reflex, the 900/400 MHz driver floors and
  2600/2300 MHz requests. Effective ceilings still showed the
  active thermal cap at exit. Runtime adaptive profile 0
  configured a 2000 mW initial combined budget and maximum
  CPU/GPU model budgets of 2000/1416 mW. Runtime GPU maximum
  is derived from the power table. The test made no power-budget
  or voltage writes.
- Windows workspace captures are `ppm60-baseline-20261127.log`
  and `ppm60-peaks-20261127.log`.

### Build #60 Asphalt race and post-race thermal soak

- Read-only capture began at 22:20:00 EST. The user reported the
  menu at 22:21:46, map loading at 22:22:07, the race underway at
  22:22:58, and completion at 22:24:03. The game stayed running
  for a post-race demo soak. Both governors remained Reflex.
- In 24 samples between the confirmed race and completion, the
  direct CPU PLL reported 2279 MHz big and 1401.5–1578 MHz little.
  Linux effective ceilings were 2501/2100 MHz with the thermal
  PPM policy active at 2000 mW. The live CPU trip table binds
  `cpu_adaptive_0` at 65 °C. Its 75 °C control target is separate.
  The race samples were 69.7–75.0 °C (72.0 °C mean). DLPT
  allowed both CPU top slots and power throttling was inactive
  in the PPM snapshots.
- The GPU sampled at the user ceiling of 1000 MHz in 22/24
  race samples. Independent ABIST samples corroborated the clock
  at roughly 1000 MHz. GED reported up to 100% utilization.
  The GPU driver reported no tightened limit index. A loaded
  snapshot read 887.5 mV VCORE and 987.5 mV VSRAM in gear 0.
  ZRAM had approximately 1.33 GiB used just after the race.
- All readings were taken with the existing device settings.
  No rail, thermal, frequency, swap or app settings were changed
  during the game capture. The Windows workspace retains
  `ppm60-game-20261127.log`, `ppm60-game-ppm-20261127.log`,
  `ppm60-game-events-20261127.log`,
  `ppm60-game-settings-20261127.log`, and
  `ppm60-game-soak-20261127.log`.
- The user closed the demo at 22:25:47. The post-race high-rate
  capture reached 77.0 °C at the CPU sensor. The supplemental
  soak trace reached 50 °C at the AP sensor and 31 °C at the
  battery sensor. The GPU continued to reach 1000 MHz at up to
  100% GED utilization. The GPU limit index stayed at zero.
  CPU thermal PPM stayed at 2000 mW and maximum index 2 on both
  clusters throughout the supplemental trace up to demo close.
  No additional cap step was observed in this short soak. The
  run does not establish a long-duration thermal equilibrium.

### Build #60 Asphalt at 85% render scale

- Android 14 Game Mode custom scaling applied to
  `com.gameloft.android.ANMP.GloftA9HM` using
  `cmd game set --downscale 0.85`. Initial state was Standard
  mode with no intervention. No FPS override was installed.
  After app restart, SurfaceFlinger showed a 1139 x 680
  game buffer, composed by HWC to 1340 x 800. The backbuffer
  contained 27.75% fewer pixels.
- Using the game SurfaceView's present timestamps and dropping
  duplicate entries from overlapping history windows, the
  22:30:04–22:31:25 active gameplay window contained 2669
  presented frames over 82.46 seconds (32.36 FPS). Median,
  p95 and p99 intervals were 33.23, 49.88 and 99.73 ms.
- In the same active window, 24 samples showed mean GED GPU
  utilization of 84.7%, with the GPU at 975–1000 MHz. CPU
  temperature peaked at 74.8 °C, and ZRAM used up to 1018 MiB
  in that window. The user reported a visibly better experience.
  The earlier native test logged clocks and temperatures but did
  not log frame times or continuous GED utilization. A quantified
  FPS gain still needs a paired run on the same map with matched
  start temperature and app state.
- Windows workspace logs are `ppm60-game-scale85-20261127.log`,
  `ppm60-game-scale85-frames-20261127.log` and
  `ppm60-game-scale85-events-20261127.log`. KA 274 exposes the
  same platform control on the GPU page. No kernel changes were
  needed for app render scaling.

### PowerVR mobile FSR standalone test on build #60

- The live renderer is Imagination PowerVR Rogue GE8320, GLES
  3.2 driver 1.13@5776728. The standalone launcher APK tests
  atyuwen's fused EASU/RCAS shader and hardware-texture bilinear
  with the same 1139 × 680 input and 1340 × 800 RGBA8 output.
- The source is Windows workspace `fsr-powerbench`,
  `codex/fsr-powerbench` commit `623e87b`. The signed standalone
  APK is `E:/FSR-Bench.apk` with SHA-256
  `1d39da7dd7540a98d1a9f5e6780e3e70a80fc820ac2e8502967a05ff8e7daef0`.
  Both shaders compiled on device and the independent framebuffer
  readbacks differed and repeated exactly on the built-in chart.
- The test used synchronized GLES draw and GPU completion, since
  valid timer query data were unavailable. The launch test had
  2.13 ms bilinear and 10.65 ms FSR medians. The button retest
  had 2.48 ms bilinear and 11.08 ms FSR medians. The respective
  median penalties were 8.52 and 8.60 ms. See the standalone
  README for p95 values and reproducible build instructions.
- This was an isolated draw comparison. No Android compositor
  code, Asphalt render scale, KA setting, or kernel changed.
- v1.1 (`2b5c46e`) supersedes that initial APK. It uploads the
  source in the draw callback, where the EGL context is current.
  The first build could retain the old texture after returning
  from the system image picker. The live picker test in v1.1
  changed both framebuffer CRCs from the default chart values.
  The final APK SHA-256 is
  `2f356482ca5397f6f7004919d1822458e5d3d13d518982a21763a302b58e8935`.
  Chart medians were 2.20 ms bilinear and 10.72 ms fused FSR.
  Imported-image medians were 2.42 ms and 7.80 ms respectively.

### PowerVR FSR optimization and GSR comparison

- Standalone v1.2 source `bdbf647` tested a twelve-tap RGB-fetch
  implementation, a four-tap edge-adaptive filter and sharpening
  with bilinear upscale. On the chart the RGB variant differed
  from mobile FSR by at most one 8-bit channel level. Four-tap
  saved roughly 2.5 ms with mean absolute channel error 2.84 and
  maximum 152 levels. A distance-polynomial refactor added
  rounding differences without a repeatable gain and was reverted.
- The gist discussion suggested Qualcomm GSR 1. Standalone v1.3
  source `59a0004` uses its portable GLES fragment shader from
  upstream `d926f074bcb9d714e179f1ce0fcb9ee2eeb5074e`. On
  PowerVR GE8320 at 1139 × 680 to 1340 × 800, launch and button
  repeats gave 5.47–5.58 ms synchronized-draw medians for GSR 1,
  compared with 10.79–10.93 ms for the original fused FSR and
  2.22–2.39 ms for GPU bilinear. GSR output CRC was 8e6235b0 in
  both runs. These are offscreen draw times without HWC or Asphalt.
- v1.3 was installed and checked through the UI. Local artifact
  `E:/FSR-Opt.apk` SHA-256
  `b9088b9e40d8087a9a1f2785d8bc6487fe01acc3dcf8e8444c8b822dffbac259`.

## 2026-11-29 · Build #60 Reflex and schedutil low-frequency residency

- Running SM-T227U kernel `4.19.191-28847731-abT227USQSCEYE2 #60`
  from `bc5a6454c`. Both policies exposed normal 900/400 MHz minima
  and opt-in 2600/2300 MHz maxima. PPM traced the same bounds
  throughout the governor A/B. The hard-user and UT frequency limit
  controls had no forced indexes.
- Both governors requested the 900/400 MHz minima. The five-second
  Reflex window reported 79.6% big and 86.9% little idle time. Linux
  frequency residency remained at 2550 MHz and above on big and
  1900 MHz and above on little. The schedutil window reported
  97.5% big and 98.0% little idle time with the same high residency
  ranges. This is an idle-path diagnosis. The windows differed in
  system activity, so they do not rank the governors.
- The shared `mt_cpufreq_set_by_wfi_load_cluster()` clamps requests
  to index 15 of the expanded Linux table (1085/846 MHz), then
  `cpuhvfs_set_dvfs()` writes a four-bit firmware slot index.
  `cpuhvfs_pvt_tbl_create()` loads a separate sixteen-row PVT table
  into SRAM. Live SRAM showed 2501 to 900 MHz big and 1800 to 400 MHz
  little, alongside the 18-row and 21-row Linux tables. WFI and PPM
  need a consistent translation at that boundary.
- A temporary limit through the supported KA proc interface pinned
  both clusters to slot 15. Firmware returned slot 15 for both.
  Linux displayed 1085/846 MHz, while PLL readback stayed at
  899500/399875 kHz. Pinning the published 900/400 MHz rows put
  indexes 17/20 in the PPM mailbox. Firmware returned 1/4, Linux
  displayed 2550/1900 MHz, and PLL readback settled at
  2382000/1401500 kHz. The #60 guard kept the Linux limits intact
  while the firmware still wrapped the requests. The direct sysfs
  ceiling write was blocked by the tablet's read-only file mode.
- Restored and read back Reflex on both clusters, the 900/400 MHz
  floors, and the 2600/2300 MHz ceilings. No kernel build or code
  change was made.
- Raw captures in the Windows workspace:
  `reflex-downclock-20261129-201946.log`,
  `gov-idle-ab-20261129-202029.log`,
  `gov-sspm-lowbins-proc-20261129-202316.log`, and
  `gov-sspm-table-20261129.log`.

## 2026-11-29 · Build #61 hardware validation

- TWRP installed `T227-61.zip` with updater `RC=0`. Android completed
  boot on `#61`, source `e4e4fc3d0`. The running Linux and SSPM PVT
  table entries matched across all 16 slots per cluster. The raw
  PVT contains 2600/2300 MHz in slot 0 with both dividers set to 1,
  2501/1800 MHz in slot 1, and 900/400 MHz in slot 15.
- Reflex and schedutil both reached 899500/399875 kHz by PLL when
  Linux and SSPM selected idle slot 15. Intermediate requests
  of 1617000/1138000 kHz held PLL reads of 1616000/1137500 kHz.
  PMU independently measured approximately 1.61/1.14 GHz at those
  intermediate requests. These verify representative lower slots
  and the shared floor mapping.
- Explicit opt-in selected slot 0 for both clusters, and the PPM
  mailbox was `0:0` for both under a pinned peak. The thermal budget
  reported zero and inactive. Linux reported 2600/2300 MHz during
  the test. The pinned schedutil workloads measured approximately
  1.61/0.59 GHz by PMU. Reflex measured approximately 1.61/1.80 GHz.
  Those runs did not reach the requested physical peaks.
- A temporary PPM hard cap held Linux at 1944/1226 MHz and returned
  PLL 1943000/1225500 kHz, confirmed by PMU. Clearing the cap returned
  software peak requests and firmware slot 0. Original governor
  settings and requested limits were restored.
- A stock-to-peak test on one cluster at a time also showed firmware
  slot 0 while a PLL could retain an earlier operating point. A
  separate capture under the user's live Reflex settings observed
  Linux 2600/2300 MHz and repeated PLL results of 1300000/574750 kHz.
  The ratios are consistent with dividing the peak VCO values by
  2 and 4 respectively, despite the divide-by-one PVT entries.
  SSPM's PLL transition and divider application remain unverified.
  Preserve this build as a test candidate. It verifies the lower
  slot and PPM fix. Physical peak validation failed.
- Evidence in the Windows workspace directory
  `sspm61-live-20261129-203547`: `recovery.log`,
  `clock-test.log`, `adjacent-peak.log`, `user-peak-readback.log`.

### User game test

The user reported the game test passed and requested a kernel release.
Kernel Adiutor's overlay showed 2600/2300 MHz. Its CPU readout uses the
kernel's `cpuinfo_cur_freq`, which the MediaTek driver resolves through
the reported OPP index. One paired read showed 2600/2300 MHz from the
overlay's source and 2279/1799 MHz from the PLL. The game-test result
and the separate physical OC peak limitation both apply to the release.

### Build #61 natural idle and Reflex latency floor

- Measured four short idle windows with the readout process pinned
  to the little cluster. The big cluster was 97.8–98.6% idle in all
  four windows. Linux kept the 900/400 MHz minimums and
  2600/2300 MHz maximums. PPM reported zero thermal budget and inactive.
- Default Reflex (`latency_weight=1000`) recorded 23.3% and 15.2%
  big-cluster residency at 900 MHz on two runs. Median of the eight
  physical PLL samples per run was 1300 MHz in both.
- Reflex with `latency_weight=0` recorded 88.9% big residency at
  900 MHz, and schedutil on the big cluster recorded 87.5%. Both had
  a physical median of 899.5 MHz. The readout task also loaded the
  little cluster slightly, so the little-cluster figures were
  collected for context.
- The switch in residency tracks the Reflex speed floor. In the
  backport, `sugov_reflex_util()` skips a remote idle CPU but can
  still contribute a speed floor from the local idle CPU. The
  floor can also rise on short wakeups or samples with no idle
  time. This A/B isolates the floor but does not distinguish those
  individual triggers. Trace the active CPU and floor selection
  before changing the governor.
- Restored Reflex on both clusters and `latency_weight=1000`.
  No build or source change. Raw capture is
  `reflex-big-idle-20261129-211403.log` in the Windows workspace.

### Reflex latency-weight sweep

On T227U #61, a short idle sweep interleaved the default weight
with 125, 50 and 25. The reader was pinned to the little cluster.
Big utilization stayed at 1–3% during the sweep.

| Reflex weight | Time at 900 MHz big | Median big PLL |
| --- | ---: | ---: |
| 1000, first and last | 12.7% / 7.8% | 1300 MHz |
| 125 | 21.3% | 1058.5 MHz |
| 50 | 9.4%, with 80.2% at 979 MHz | 978.5 MHz |
| 25 | 92.7% | 899.5 MHz |

Weight 25 is a test point for big idle. It still put the little
cluster mostly at a reported 745 MHz rather than its 400 MHz floor.
Interactive latency and game performance were not tested in this
sweep. The tunable is shared across both clusters on this build.
Restored weight 1000. No code, build or stored KA settings changed.
Raw log: `reflex-latency-sweep-20261129-211611.log` in the Windows
workspace.

## 2026-11-29 · T227U build #62 live video-feed charging budget

- The tablet was running `#62` with the live-view app in front and
  the battery at 39% and 29 °C. Android reported USB powered,
  500 mA at 5 V. MT6370 detected SDP / Standard USB Host.
- MT6370 register logs showed 500 mA AICR and ICHG, 4200 mV MIVR,
  150 mA IEOC, and 4380 mV charge voltage. The master charger
  exposed 500 mA for both input current limit and charge current
  limit. Measured VBUS was 4.815–4.853 V, giving a theoretical
  2.41–2.43 W limit before conversion losses.
- All 12 battery-current readings were negative. Average net
  current was -133.1 mA at about 3.81 V. Range was -402.3 to
  -56.5 mA. The video-feed load was drawing supplemental power
  from the battery while Android displayed Charging.
- Battery-current cooling was inactive (65535 sentinel, all states
  zero). The adaptive charge current input and battery caps were
  zero, and PPM thermal budget was zero and inactive. High-voltage
  charging was enabled as a capability but inactive on the SDP link.
- Live DT values were 500 mA SDP, 1550 mA input and 2000 mA
  battery charge target for the normal dedicated charger profile,
  and 1500 mA for a charging downstream port. The dedicated
  profile was inactive during measurement. No settings were changed.
- Raw capture: `t227u-charge-feed-20261129-213251.log` in the
  Windows workspace.

## 2026-11-30 · T227U #62 wall charger and ACC

- Goal: check whether the 20 W USB-C wall adapter gives the tablet
  more charging headroom for the live video feed.
- On 2026-11-29, the wall adapter registered AC / USB DCP.
  MT6370 measured 4925 mV VBUS and 450 mA IBUS (about 2.2 W).
  Both effective current limits were 500 mA. Android Settings
  was open for pairing during this capture, so the result is
  separate from the earlier matched video-feed USB-host sample.
- Reconnected via Wi-Fi ADB on 2026-11-30 and verified SM-T227U,
  build #62 (kernel source bc0c75dae, test ZIP T227-62.zip). DCP
  remained online at approximately 5.0 V, with input and charge
  current sysfs limits both reading 500 mA. The video app was
  underneath the notification shade when window focus was sampled.
- Battery level was 60% at 25 °C, with status Not charging. The
  installed ACC profile pauses at 60% and resumes at 55%.
  Kernel traces showed accd.sh writing cmd_discharging=1 through
  /proc/mtk_battery_cmd/current_cmd, which read back 0 1.
- ACC has no explicit maxChargingCurrent set. Its current
  discovery cache on this boot lists 1500 mA charge and 2200 mA
  input defaults for the master charger, plus 500 mA for the
  separate USB current node. The installed restore function
  uses those cached entries. This session did not reproduce
  the origin of the 500 mA master-charger values while ACC was
  actively holding the charge switch off. Retest actual input
  power with the video feed visible when charging resumes.
- Read-only on the tablet. No code, firmware or charging policy
  changes. Windows workspace captures are
  t227u-20w-feed-20261129-213713.log,
  t227u-charge-continuation-20261130-012452.log,
  t227u-charge-acc-20261130-012527.log and
  t227u-charge-policy-20261130-012544.log.

The 2026-11-20 capture provides a historical example of the 500
mA override. In runtime-audit-20261120-1430/dmesg-root.txt
(Windows workspace), lines 5397 and 5404 show accd.sh writing
500000 to both master-charger current properties. At line 5450
the charging algorithm reports both overrides and both effective
limits as 500 mA. The #62 recheck at 60% found only the ACC
charge-disable writes in the live ring buffer. The historical
writer is confirmed. Recurrence on #62 after charging resumes
remains unverified.

### ACC current control returned to the vendor driver

- User requested removing the ACC current cap and letting the vendor
  driver choose current. On T227U build #62 (kernel source bc0c75dae,
  T227-62.zip), ACC v2023.10.16 (202310160) was reloaded with a
  one-line change in /data/adb/modules/acc/misc-functions.sh, line 44.
  /data/adb/vr25/acc resolves to that module directory. In
  apply_on_plug(), the current-entry expansion changed from a fallback
  to the auto-discovered cache to only explicitly configured entries.
  The exact diff is below. The user profile has maxChargingCurrent=().
  This lets the vendor manage both currents without writing a fixed
  override on ACC's active charging loop or on daemon exit.

~~~diff
-    ${maxChargingCurrent[@]:-$([ .$arg != .default ] || cat $TMPDIR/ch-curr-ctrl-files 2>/dev/null || :)}
+    ${maxChargingCurrent[@]-}
~~~

- Validated the installed file with Android sh -n and reloaded ACC
  through its own daemon controller and service entry point. Original
  backup on the tablet:
  /data/adb/vr25/acc-data/misc-functions.sh.before-vendor-current-20261130-012948.
  Original SHA-256 9b610729c04a855c83fda8b0e8e437d1ca4d5098dbf5e7ecdbb164c377a3baca.
  Installed SHA-256 496675bf276e35a6d26889f2435726ec259a778cdbe92f897cb6d302f98845c4.
- Cleared the two stale current overrides with the driver's native -1
  sentinel on mtk-master-charger. The input sysfs write reported EINVAL
  despite applying. The charge-current write returned success. The
  kernel logged both setters with -1 and then repeatedly reported
  chg1:-1,-1,1550,2000, confirming both manual slots were cleared.
- Used a disposable copy of the ACC profile with 61% pause and 60%
  resume for six active charging samples under the same adapter.
  ACC's trace exercised set_ch_curr - and apply_on_plug default.
  No ACC current override was written during the active window.
  MT6370 measured 1.85–1.90 A IBUS at 4.475–4.675 V, about 8.3–8.9 W.
  Battery gauge net current was +1.65 to +1.78 A. The sysfs programmed
  currents read 3.0 A input and 2.7 A charge in the snapshots and
  are separate from the physical current measurements.
- Restored the original 60% pause and 55% resume by restarting ACC
  with the unchanged production config. Config SHA-256
  becbede103967489a2c8add771085e2d6fbb4afb17abb2dfb5fd539cd0575182.
  Verified the daemon running, current_cmd 0 1 and Not charging at
  60%. No kernel, charger safety limits, or APK changes. The ACC
  module file is persistent across a reboot. No reboot was done and
  reinstalling ACC can replace this file. Raw capture in the Windows
  workspace: t227u-acc-vendor-current-20261130.log.

### Live video feed and 20 W USB-C adapter after ACC change

- T227U #62, LiveViewActivity foreground with display awake. The
  existing ACC patch was active. At 60% and 25 °C, the normal
  ACC pause was enabled. Eight samples showed 66.7 mA average
  battery discharge (0.27 W net battery draw).
- Repeated with the same loads and adapter, using a disposable
  ACC profile to allow charging at 60% briefly. No current limits
  were written. The charger logged chg1:-1,-1,1550,2000, so both
  userspace current overrides were still clear. The readback of
  500 mA while paused did not carry into active charging.
- At the initial voltage, MT6370 measured 4.425 V and 2.05 A
  at the input (9.07 W). The eight paired gauge samples averaged
  +1.396 A and 5.88 W net charge to the battery. The approximately
  3 W difference is an estimate for the running tablet plus
  conversion losses, using the PMIC input snapshot and the
  gauge average. It does not isolate the video app.
- Near the end, the PD controller negotiated 9 V at 2.22 A
  (about 20 W contract). PMIC measured 8.575 V, 1.85 A input
  (15.86 W) and 4.305 V, 2.70 A battery charge in that snapshot.
  Sustained draw at the 9 V operating point was not measured.
- Restored and verified the original ACC 60% pause and 55% resume.
  The tablet was Not charging at 60%. No permanent settings or
  code changes. Windows workspace captures:
  t227u-video-power-20261130-014201.log,
  t227u-video-power-active-20261130-014229.log and
  t227u-video-power-pd-20261130-014229.log.

## 2026-12-01 · Rogue dump/power audit and intermittent GPU voltage apply

- Reviewed the supplied MT8173 Suez RGX patch against the selected
  GrabBag PowerVR source. The ZIP was inspected as an archive.
  It contains a Suez kernel payload and installer. No installer
  ran. T227U #62 (source bc0c75dae, T227-62.zip) reported
  Rogue DDK and firmware 1.13@5776728 in /proc/pvr/version.
  The doma Kbuild selection and linked rgxdebug.o agree.
  T225 branch HEAD 6391a920e selects the same source and has
  identical dump, power, notifier and FW dispatch source blobs.
  T225 hardware was not connected for the review.
- The older verbosity-zero power-lock bypass does not exist in
  this DDK. Firmware requests a watchdog dump, with a fallback
  through the normal debug dispatcher. RGXDebugRequestProcess()
  checks ownership and otherwise locks before reading power state.
  It gates register reads on the powered-on state and routes the
  state-query error through the common unlock. The APM worker
  takes the same mutex before rechecking firmware idle and
  powering RGX down. There is no port of the Suez verbosity fix
  to apply here.
- Source review found a related lock ownership flaw. The driver
  records OSGetCurrentClientProcessIDKM() at each power-lock
  acquisition and compares it in PVRSRVPwrLockIsLockedByMe().
  That helper returns task_tgid_nr(current) on Linux.
  OSLockIsLocked() only confirms the mutex is held. A sibling
  thread can therefore be mistaken for the thread holding the
  lock. Per-thread ownership is the appropriate hardening target,
  covering regular, try and forced acquisition plus unlock.
  The problematic overlap has not been observed on hardware.
- For intermittent GPU voltage apply, KA v279 (0.9.10.3) uses
  the v61 DVFSRC rail sysfs interface in both the GPU card and
  boot restore. VCORE verifies the programmed slot. VSRAM uses
  live regulator readback. KA reports a failed write and an
  accepted write with failed verification using the same
  card message. DVFSRC can reject a write during a gear change,
  when rail headroom is outside the guard window, or during
  suspend restore. The available logs lacked a matching failure.
- Sixteen read-only samples on #62 held a programmed VCORE of
  800 mV and measured VSRAM of 900 mV as live VCORE moved
  between 650, 700 and 800 mV on gears 3, 1 and 0. These
  snapshots confirm gear changes during diagnosis. They did not
  reproduce a failed voltage apply. Capture the next failure's
  requested rail and value, write error, active gear, programmed
  slot, and physical rail readback before modifying this path.
  No voltage settings, driver code, or kernel builds changed.

### T227U #62 · Intermittent VCORE apply isolated

- User reports that Kernel Adiutor's manual offset or absolute
  voltage apply works about nine times out of ten. Reliable
  transitions are a prerequisite for future per-app OC profiles.
  Tested on T227U #62 (bc0c75dae, T227-62.zip), KA v279, and its
  normal VSRAM-before-VCORE increase and reverse reset ordering.
  The device's 750 MHz GPU ceiling stayed in place.
- All six trials at 906.25/806.25 mV and their resets passed.
  At the previously measured 987.5/887.5 mV pair, the fourth
  VCORE reset returned EIO and rolled slot 0 back to 887.5 mV.
  The next pass traced the fifth reset failing at the same point.
  No test voltages or tracing events remained after validation.
- The trace showed the SPM write to selector 45 (800 mV) succeeded.
  Gear 0 was active and VSRAM measured 987.5 mV. The live regulator
  write to 800 mV returned success. Seven microseconds later the
  physical readback was 806.25 mV, exactly one 6.25 mV selector
  above the target. The driver treated that sample as failure,
  restored the previous live voltage, rolled back slot 0, and
  returned -EIO. A separate retry restored 900/800 mV stock rails.
- The corrective change in dvfsrc-debug-v61.c adds an exact
  regulator readback poll to dvfsrc_refresh_top_vcore(), with a
  1 ms deadline and 25 µs polling sleep bound. It uses the same
  bounded verification when restoring the previous live voltage.
  The step size, rails ordering, voltage range, headroom guards,
  suspend lock, temporary gear vote, and SPM rollback remain
  as before. A timeout still fails with EIO and logs the last
  sample. This fixes the traced kernel path. KA and T225 were
  not modified in this pass.
- Host regression extracted the exact sysfs store and regulator
  refresh functions and the kernel polling macro. The baseline
  failed on the one-step delayed read. The candidate passed
  delayed and immediate settlement, timeout and live/slot rollback,
  regulator rejection, inactive gear, and suspend-in-progress.
  Fixture and transcript are in /home/legit-su/t227u-vcore-settle-qa.kvN6bx.
  Candidate rail apply and suspend tests still require a flash.
- Raw device logs in the Windows workspace use the prefixes
  t227u-rail-apply-stock-step-, t227u-rail-apply-887mV- and
  t227u-rail-apply-ftrace- dated 20261201.

### T227U #64 · Repeated KA rail apply and reset

- User requested repeated apply/reset using the same paths as KA.
  Verified live build #64 from E:/T227-64.zip (source 12c91c6f0)
  and installed KA version code 279. Drove the same sysfs nodes as
  T227GPU.writeRail() with the same echo payload, readback checks and
  four-attempt/100 ms retry behavior. The test ran over ADB through
  the sysfs handlers. It did not edit the app's saved settings.
- Applied the offset-mode pair of 987.5 mV VSRAM and 887.5 mV VCORE,
  then reset VCORE to 800 mV before returning VSRAM to 900 mV.
  All 40 cycles and all 160 writes passed on the first attempt.
  No rejected writes and no readback retries were observed.
- The trace captured all 80 VCORE sysfs stores and 23 active-gear
  physical refreshes (13 applies and 10 resets). Three resets
  read 806.25 mV first and then 800 mV. All three returned success
  with the exact second sample, directly exercising the path that
  failed on #62. Other stores followed DVFS normally, with live
  readback also observed in gears 1 and 3.
- Restored and verified the original 900/800 mV rail targets and
  the 750 MHz GPU ceiling. Battery temperature was 28 °C before and
  after. Removed the temporary testing probes and trace instance.
  Suspend/resume and KA UI persistence were outside this run.
  Raw capture: t227u-rail64-repeat-20261201-200017.log in the
  Windows workspace.

## 2026-12-26 · T227U native LZ4 codec check before build #66 flash

The tablet booted #64 throughout this pass. The candidate #66 runtime
codec was linked into a standalone ARM64 fixture with the actual ZRAM
backend object. It passed page round trips and truncated block rejection
with dictionaries of 0, 16 and 64 KiB. The installed ZRAM used LZ4 with a
2,139,095,040 byte disk and a 16,235 byte dictionary. No swap settings were
changed during this check.

The timing fixture used a repeatable 32-page synthetic corpus and
alternated the baseline and candidate on CPU 7. The first pair was
excluded from the five reported pairs. Median per-page times were:

| Dictionary | Baseline encode | v1.12 encode | Baseline decode | v1.12 decode |
| --- | ---: | ---: | ---: | ---: |
| Off | 101.3 µs | 48.0 µs | 9.2 µs | 5.1 µs |
| 16 KiB | 164.8 µs | 88.4 µs | 28.3 µs | 10.5 µs |
| 64 KiB | 179.8 µs | 102.6 µs | 13.1 µs | 5.2 µs |

The 16 KiB dictionary output was 43,741 bytes over 32 pages for both.
The other modes changed by less than 0.04% in size. Run times varied
substantially under the active frequency policy and tablet load. These
figures are for synthetic userspace page loops. An in-kernel workload
comparison requires the flash and equivalent conditions on each build.
Raw output is in
`/home/legit-su/t227u-lz4-v112-qa/native-bench.log`.

## 2026-12-26 · T227U build #66 live validation

- The user flashed `E:/T227-66.zip` (source `8ca1c9040`) and reported
  boot success. ADB confirmed `#66` and `sys.boot_completed=1`. The user
  shelved the `up_param` artwork change.
- The existing KA-managed `zram0` activated as 2040 MiB LZ4 swap with a
  16,235-byte dictionary. Over the observation window, counters increased
  from 2248 to 3099 swap-ins and 30368 to 37465 swap-outs. Failed read,
  failed write and invalid I/O counters were zero.
- A temporary 8 MiB ZRAM block device processed the same 1024 synthetic
  4 KiB pages twice, with the dictionary disabled and with a separate
  16 KiB synthetic dictionary. Buffered writes were flushed before
  reading back through the block device. Both readbacks matched the
  input SHA-256 `87da0eb4806e40b0060cf7a3dd77ca26828b57cdf47f6c1e4d55ed8f5c540b52`
  and both device I/O counters were all zero. The block stats recorded
  8192 sectors written and 8672 read in each trial, including read-ahead.
  Both temporary instances were removed and the KA dictionary and swap
  settings remained active. Transcript is
  `/home/legit-su/t227u-lz4-v112-qa/live-zram-roundtrip.log`.
- Wi-Fi was associated and all seven expected connectivity and FM
  modules were loaded. Bluetooth connection testing was outside this
  run. The eight unresolved stock `fpsgo.ko` XGF functions match the
  previously documented #25 observation. In-tree FPSGO reported enabled.
- This verifies boot and ZRAM data integrity. The synthetic dictionary
  test checks correctness only. A matched #64 and #66 workload comparison
  remains necessary to quantify swap performance.

### Build #66 in-kernel LZ4 compression benchmark

The user requested a compression benchmark and a check that it works.
A native AArch64 fixture wrote a reproducible 32 MiB synthetic corpus
through the temporary ZRAM block device using O_DIRECT, followed by fsync.
It then read the complete data directly and compared every byte. The
corpus contained random pages, dictionary slices, and repeating pages.
Three runs per mode alternated across fresh devices. The dictionary
was a separate synthetic 16 KiB file.

| Mode | Median write | Median read | Compressed payload | Allocated |
| --- | ---: | ---: | ---: | ---: |
| LZ4 without dictionary | 212.2 MiB/s | 429.2 MiB/s | 21.59 MiB | 21.63 MiB |
| LZ4 with dictionary | 188.8 MiB/s | 465.9 MiB/s | 10.99 MiB | 11.09 MiB |

All six comparisons passed with zero failed reads, writes, invalid I/O
or notifications on the temporary devices. The dictionary improved size
on this dictionary-friendly corpus. One plain read was substantially
slower than the other two. This is a build #66 functional benchmark and
does not compare against #64. The temporary devices were removed. KA's
active swap device and 16,235-byte dictionary remained in place.
Raw results and fixture source are in `/home/legit-su/t227u-lz4-v112-qa/`
under `live-zram-bench.log`, `zram_io_bench.c` and `zram_io_bench.sh`.

### Build #64 repeat of the #66 compression benchmark

At the user's request, reran the same AArch64 binary, synthetic 32 MiB
corpus, dictionary and alternating run order after the user returned
the same T227U to #64. ADB confirmed #64 and completed boot before
starting. The existing ZRAM swap had the same 2040 MiB size, LZ4
selection and 16,235-byte dictionary during both builds' tests.

| Mode | #64 median write | #66 median write | #64 median read | #66 median read |
| --- | ---: | ---: | ---: | ---: |
| No dictionary | 193.8 MiB/s | 212.2 MiB/s | 409.2 MiB/s | 429.2 MiB/s |
| 16 KiB dictionary | 191.0 MiB/s | 188.8 MiB/s | 445.7 MiB/s | 465.9 MiB/s |

All six #64 trials passed byte-for-byte readback with zero I/O errors,
matching #66. Compressed and allocated byte counts matched exactly per
mode across builds. Three runs per mode on each build had some timing
outliers. The deltas describe this synthetic benchmark. The temporary
device was removed after each run. Raw baseline is
`/home/legit-su/t227u-lz4-v112-qa/live-zram-bench-64.log`.

### Build #66 ZRAM dictionary with zero coverage

After the user booted back to #66, measured the cost of keeping a
dictionary loaded when it cannot match the workload. The synthetic
32 MiB corpus uses bytes with the high bit set. Every byte in the
16 KiB dictionary has the high bit clear. A dictionary match is
therefore impossible. The data is identical between the two modes.

The first pass used elapsed time shortly after boot and varied widely.
A second pass pinned the benchmark to logical CPU 7 and used thread
CPU time, including time spent in the kernel, for O_DIRECT writes and
reads. Four trials per mode used fresh temporary ZRAM devices. CPU
frequency was left under the device's normal policy.

| Dictionary | Median write per CPU second | Median read per CPU second | Compressed |
| --- | ---: | ---: | ---: |
| Off | 102.6 MiB/s | 240.2 MiB/s | 21.59 MiB |
| On (zero coverage) | 66.4 MiB/s | 243.6 MiB/s | 21.59 MiB |

All eight rerun trials passed byte-for-byte readback with zero I/O errors.
Compressed and allocated bytes matched exactly. With no matches, median
write throughput per CPU second fell about 35% on this test. Read rates
were similar. This fixture shows the cost of a loaded dictionary with
zero matches and does not predict results for a trained dictionary on
an actual workload. The temporary devices were removed. The benchmark
did not change KA's active swap configuration. Log and fixture are in
`/home/legit-su/t227u-lz4-v112-qa/` under
`live-zram-no-coverage-cpu-66.log` and `zram_no_coverage_cpu.c`.

### Build #70 candidate codec comparison on the tablet

On the still-running #66 tablet, tested the linked ARM64 ZRAM backend and
codec objects in standalone userspace pinned to logical CPU 7. The fixture
reused the synthetic 32 MiB corpus with byte alphabets that prevent any
dictionary matches. Each timing included two passes through the corpus and
each binary verified readback from fresh compressed blocks. Allocation
was supplied by the harness. This did not measure the kernel block path.

The shared-table-only experiment still spent time doing dictionary
lookups. The sampled path raised the standalone median on the zero-coverage
corpus from 92.4 to 120.6 MiB per CPU second, with bit-identical stored size.
With deliberate coverage on one third of the input pages, stored size
changed from 11,519,261 to 11,527,403 bytes, about 0.07% larger, and all
readbacks passed. Clock variation shifted the absolute rates. The
source and logs `codec-coverage-bench.log` and
`codec-coverage-sampled.log` are in
`/home/legit-su/t227u-lz4-dict-nocopy-qa/`.

### T227U #70 in-kernel zero-coverage repeat against #66

The user flashed `E:/T227-70.zip` and confirmed boot. ADB verified #70.
Repeated the same direct I/O harness, synthetic 32 MiB input with disjoint
byte alphabets, 16 KiB dictionary, trial order and CPU 7 affinity used on
#66. The fixture reports throughput per thread CPU second, including
kernel processing. CPU frequency policy remained active.

The initial #70 run started before KA had set up swap and its timings
varied. The comparison below uses the second #70 run, after KA had
restored the same 2040 MiB LZ4 swap and 16,235-byte dictionary used on #66.
Each displayed mode is the median of four runs.

| Build | Dictionary | Write per CPU second | Read per CPU second | Compressed payload |
| --- | --- | ---: | ---: | ---: |
| #66 | Off | 102.6 MiB/s | 240.2 MiB/s | 21.59 MiB |
| #66 | On, zero coverage | 66.4 MiB/s | 243.6 MiB/s | 21.59 MiB |
| #70 | Off | 102.8 MiB/s | 243.5 MiB/s | 21.59 MiB |
| #70 | On, zero coverage | 89.7 MiB/s | 243.8 MiB/s | 21.59 MiB |

Dictionary-enabled writes improved 35% in this synthetic case. Relative
to dictionary-off, the write throughput penalty fell from 35% to 13%.
Compressed and allocated byte counts matched exactly in every run.
All sixteen #70 trials, including the early run, passed byte-for-byte
readback with zero temporary-device I/O errors. All temporary devices
were removed and KA's live swap remained configured.

Raw results are `live-zram-no-coverage-cpu-70-steady.log` and
`live-zram-no-coverage-cpu-70.log` in
`/home/legit-su/t227u-lz4-v112-qa/`. Covered real workload performance
remains open. This comparison isolates a synthetic zero-coverage input.

### T227U #70 covered dictionary repeat against #66

At the user's request, reran the original #66 direct block benchmark
binary and script on the same device booting #70. The 32 MiB corpus
uses dictionary slices in one third of its pages, with random and
repeating data in the other pages. The 16 KiB synthetic dictionary,
six-trial order, block size and elapsed-time measurement are identical
to the earlier covered benchmark. Each mode's size repeated exactly
across its three trials.

| Build | Dictionary | Payload bytes | Allocated bytes |
| --- | --- | ---: | ---: |
| #66 | Off | 22,637,162 | 22,683,648 |
| #70 | Off | 22,637,162 | 22,683,648 |
| #66 | On | 11,519,261 | 11,632,640 |
| #70 | On | 11,584,397 | 11,698,176 |

#70 added 65,136 compressed bytes (0.57%) and 64 KiB allocated with
the dictionary on. Dictionary-off sizes matched exactly. All six
readbacks passed byte-for-byte with zero I/O errors. The temporary
device was removed and KA's 2040 MiB swap and 16,235-byte active
dictionary remained configured.

Raw median write/read results in MiB/s were 212.2/429.2 on #66 without
a dictionary versus 321.1/538.3 on #70. Dictionary-on rates were
188.8/465.9 versus 227.5/496.5. The plain path did not change. Its
timing shift shows the two elapsed-time runs had different performance
conditions, so the observed throughput delta cannot be assigned to the
codec. The exact byte counts are directly comparable.

Baseline `live-zram-bench.log` and candidate
`live-zram-covered-bench-70.log` are in
`/home/legit-su/t227u-lz4-v112-qa/`.

### Build #70 held-out Asphalt dictionary size A/B

The user requested a 16 versus 32 KiB comparison on untrained pages.
Both dictionaries were trained by `tools/t227u/train_lz4_dictionary.py`
with the same 391 non-same-fill unique pages from the original Asphalt
heap capture. The separate retry capture supplied 844 held-out pages
(3,457,024 bytes) after filtering same-fill and duplicate pages. No
byte-identical page appeared in both sets. Training used seed 22714
with all eligible pages retained.

On the live #70 tablet, used a temporary 4 MiB ZRAM device for each
trial, loading the dictionary before setting disksize. The fixture
wrote and read the complete held-out corpus through O_DIRECT, measured
thread CPU time including fsync, and checked every byte on readback.
It pinned the test to CPU 7 without changing the frequency policy.
Ran one discarded warm-up and six measured trials per size in
alternating paired order.

| Dictionary | Compressed payload | ZRAM pool allocation | Write CPU time, median |
| --- | ---: | ---: | ---: |
| 16 KiB | 1,330,772 bytes | 1,664 KiB | 117.638 ms |
| 32 KiB | 1,289,338 bytes | 1,680 KiB | 119.534 ms |

Pool allocation is `mm_stat.mem_used_total`, derived from zsmalloc's
allocated pages. The dictionary buffer is separate. The 32 KiB version
cut compressed payload by 3.11%, but used 16 KiB more pool RAM and
another 16 KiB for the dictionary itself. The approximately 1.6%
write CPU time difference is small relative to clock variability.
Pool allocation and payload size were identical across all trials of
each mode. All fourteen trials passed byte-for-byte with zero I/O errors.
KA's live swap and 16,235-byte dictionary remained active, and all
temporary devices were removed.

This is one independent capture of the same game, so retain 16 KiB as
the default and judge other sizes by actual pool use on their workload.
The kernel did not report cache geometry for CPU 7. Aggregates, corpus
hashes and fixture source are under
`/home/legit-su/t227u-lz4-dict-nocopy-qa/size-ab/`, including
`live-heldout-results.log` and `manifest.json`. Raw pages and trained
dictionary contents stay local.
