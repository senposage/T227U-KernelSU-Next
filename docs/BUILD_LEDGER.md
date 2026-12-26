# T227U build ledger

This file is the authoritative record for every test and release artifact.
It is committed with the source so the code, its exact change set, the build
inputs, and the resulting ZIP can always be tied together.

## Rules

Before a ZIP is handed to the device, add a record containing all of:

1. A unique build ID and timestamp (America/New_York).
2. The Git branch and exact `HEAD` commit.
3. Every source or ramdisk hunk introduced since the prior tested artifact.
   Record `git show --format= --unified=0 <commit>` hunk ranges, never only a
   prose summary.
4. The exact build command, output directory, config, and CRC-gate result.
5. Artifact pathname, SHA-256, ramdisk basis, and observed device result.

No artifact is a release merely because it builds.  A test ZIP must be marked
`untested`, `booted`, `failed`, or `reverted` here after its device result is
known.

## Functional-trace gate

Compilation is not evidence that a change functions correctly. Before code is
committed or packaged, run a proportional functional preflight and record its
result in the commit body. The normal preflight is deliberately short: verify
the triggering call path, the actual type/ownership/lifetime, execution
context, and a concrete test path. Go deeper only when that check finds a
mismatch or the change crosses a high-risk boundary (boot, Binder, memory
management, ABI, concurrency, power, or storage).

For high-risk changes, explicitly check:

1. The entry point and concrete call path used on this device.
2. The real type, allocation/ownership, and lifetime of every changed object.
3. Execution context and lock/sleeping constraints for every added primitive.
4. ABI assumptions against the vendor modules and the post-link CRC result.
5. A runtime test that exercises the path. Until it exists, label the result
   **not yet tested**, never functional or releasable.

The local Git configuration uses `.gitmessage-t227u` plus verbose staged diffs
at commit time so this trace is visible while each commit is written.

## Common build inputs

- Branch: `codex/t227u-kernel-bringup`
- Source: `/home/legit-su/t227u-public-source`
- Output: `/home/legit-su/t227u-public-repro-build`
- Config: `gta7lite_00_defconfig`; FPSGO V3 enabled by commit `9c1e50771`.
- Toolchain: `/home/legit-su/kernel_src.oc.tar/toolchain_611/bin`
- Required post-link gate:

  ```sh
  OBJCOPY=/home/legit-su/kernel_src.oc.tar/toolchain_611/bin/llvm-objcopy \
    tools/t227u/vendor_crc_gate.sh apply \
    /home/legit-su/t227u-public-repro-build/vmlinux \
    /home/legit-su/t227u-public-repro-build/arch/arm64/boot/Image.gz
  ```

## Code-change provenance

| Commit | Exact touched hunks | Intent / disposition |
| --- | --- | --- |
| `7d5fc0d69` | `kernel/drivers/cpufreq/cpufreq.c`: `+1663..1664`, `+1684`; `kernel/fs/f2fs/xattr.c`: `577`, `+591` | Restored CPUFreq hotplug locking and F2FS xattr correctness. Retained. |
| `9c1e50771` | `kernel/arch/arm64/configs/gta7lite_defconfig:1944` | Enables in-tree FPSGO V3. Known booting. |
| `a0c343bad` | `kernel/drivers/android/binder.c`: `+69`, `+77`, `1067`, `+2156..2160`, `3066` | Restored Binder work. The `3066` context-name copy was later proven invalid for this tree and corrected by `ab5b59df0`. |
| `f4d2a7519` | `anykernel/anykernel.sh:35..46`; removed all lines of `init.sunflower-performance.rc`, `sbin/sunflower-performance.sh`, and `sbin/t225-perf-extra.sh`; added `init.t227u-ramplus.rc:1..12`, `sbin/t227u-ramplus-off.sh:1..9`; `kernel/mm/zsmalloc.c:49,2465,2470..2471,2476,2505,2507,2513,2626,2629,2653..2663` | Removes forced frequency/I/O tuning; adds the ZRAM lifetime protection. The RamPlus init hook was unsafe and removed in `04eb10ecc`. |
| `04eb10ecc` | Removed `anykernel/anykernel.sh:42..47`, all lines of `init.t227u-ramplus.rc`, and all lines of `sbin/t227u-ramplus-off.sh` | Removes the unsafe RamPlus init hook. Retained. |
| `ab5b59df0` | `kernel/drivers/android/binder.c:68`, `75`, `3064` | Restores `e->context_name = proc->context->name;`. This tree defines `context_name` as `const char *`; the previous `strscpy()` wrote through a null pointer on early Binder traffic. Retained. |
| `dc5718e2a` | `kernel/drivers/block/zram/zcomp.c:+42..210`; `kernel/drivers/block/zram/zcomp.h:+13..40`; `kernel/drivers/block/zram/zram_drv.c:2240..2258,2917,3011,3039,3054,3068` | Replaces pointer-per-CPU, preemption-disabled zcomp streams with embedded mutex-protected streams. The writeback decompression path now locks before `kmap_atomic()`. Direct compile of both touched objects passed; no linked image or runtime test exists yet. |

Reproduce an exact change set with, for example:

```sh
git show --format= --unified=0 ab5b59df0
```

## Build records

### B-20261120-FPSGO-GOOD

- Source state: includes `7d5fc0d69` and `9c1e50771`; Binder backports were
  still reverted.
- Artifact: `E:\T227U-KernelSU-Next-gta7lite-test-no-binder-fpsgo-v3.zip`
- SHA-256: `dde5326bca1df1f0f881e57e38c840270ee314a9dc9a154bb6d71da1d2032e60`
- Ramdisk basis: original FPSGO test ramdisk, including the old performance
  scripts.
- Device result: **booted**. This is the emergency known-good rollback.

### B-20261120-ZSFIX-RAMDISK-CLEAN

- Source state: `04eb10ecc` (before the Binder pointer correction).
- Artifact: `E:\T227U-KernelSU-Next-gta7lite-test-zsfix-no-ramplus-hook.zip`
- SHA-256: `48bb7e5de710b049a238093c6922a3f04796d02771137f4fea99dbc748540aac`
- Kernel-image SHA-256: `90b6e1158b89878bc871409a379d4d92329f3331454b905bef4e3488747d8f1e`
- Ramdisk basis: forced performance scripts and the unsafe RamPlus hook
  removed.
- Device result: **failed / not releasable**. It contained the invalid Binder
  context-name write identified in `ab5b59df0`.

### B-20261120-ZSFIX-AB-OLD-BINDER

- Source state: kernel image from `04eb10ecc`; exact installer and ramdisk
  copied from B-20261120-FPSGO-GOOD.
- Artifact: `E:\T227U-KernelSU-Next-gta7lite-test-zsfix-good-ramdisk-ab.zip`
- SHA-256: `2f684093b4b05761df55582a3aa64bd747e45c23f0f98529487a54ede30e1d6b`
- Device result: **failed before LOS splash**. This isolates the failure to
  the changed kernel image, not the AnyKernel ramdisk repack.

### B-20261120-ZSFIX-BINDERPTR-AB

- Timestamp: 2026-11-20 14:24 EST.
- Source state: `ab5b59df0`.
- Changed code relative to B-20261120-ZSFIX-AB-OLD-BINDER: only the Binder
  context-name correction listed above; ZRAM lifetime protection remains.
- Build: canonical LLVM build into
  `/home/legit-su/t227u-public-repro-build`; only `drivers/android/binder.o`
  was recompiled before relinking.
- CRC gate: **PASS** — 197 vendor exports verified, 0 remaining mismatches.
- Kernel-image SHA-256: `7bf365d82af4f5373fad10bad29353388c97e6643586f7b941e1c6a251c5aa2e`
- Artifact: `E:\T227U-ZS.zip`
- Artifact SHA-256: `bc248b870013a4baf6f41b0ca88acdf8effa63cab4d516e6696f8878cc8b1096`
- Ramdisk basis: byte-for-byte B-20261120-FPSGO-GOOD installer/ramdisk;
  therefore it still contains the old performance scripts for A/B isolation.
- Device result: **untested — booting at time of record**. Not releasable.

### B-20261120-VR-INSTALLER

- Timestamp: 2026-11-20 16:15 EST.
- Source state: `c498a526a` on `codex/t227u-f2fs-bringup`.
- Changed installer hunk: `anykernel/anykernel.sh:+13..51,+81,+95`.
  Before `write_boot`, it detects `/vendor/etc/fstab.ramplus`, retains a
  one-time `fstab.ramplus.t227u.bak`, comments only the active
  `/dev/block/zram0 ... zramsize=...,auto_configure` entry, verifies the
  marker, and remounts vendor read-only. An already-marked file is a no-write
  success path. Any failure aborts before boot write.
- Build: repack only; `Image.gz` and DTB were copied byte-for-byte from
  `E:\\T227U-ZS.zip`. No kernel objects or configuration were rebuilt.
- Installer preflight: `bash -n`; fixture proved the exact zram line changes,
  an unrelated vendor fstab line remains unchanged, and a marked entry remains
  single-commented. ZIP integrity test and installer/Image byte comparisons:
  **PASS**.
- CRC gate: inherited **PASS** from B-20261120-ZSFIX-BINDERPTR-AB (197 vendor
  exports verified, 0 mismatches); no linked kernel image changed.
- Artifact: `E:\\T227U-VR.zip`.
- SHA-256: `59f689a28162ed012c1ad87b42f6a525e32aa58016edeefb8d2d62e68457fcd7`.
- Kernel-image SHA-256: `7bf365d82af4f5373fad10bad29353388c97e6643586f7b941e1c6a251c5aa2e`.
- Device result: **untested**. In TWRP, confirm the installer reports either
  `Disabling vendor automatic RamPlus...` or `already disabled`; after boot,
  confirm the marker in vendor fstab and no automatic `/proc/swaps` entry.

### B-20261120-LZ4

- Timestamp: 2026-11-20 21:11 EST.
- Branch and source: `codex/t227u-f2fs-bringup`,
  `cbddad6a1644c9157d8ccd8408d4126a89b05fea`. This includes the preceding
  F2FS and vendor changes on the branch.
- Exact hunk record: run
  `git show --format= --unified=0 cbddad6a1 -- kernel/drivers/block/zram`.
  The new-side hunk starts and lengths (`start,length`) are:
  - `Makefile`: `2,1`.
  - `backend_lz4.c`: `1,36` and `backend_lz4.h`: `1,11`.
  - `zcomp.c`: `20,1; 41,2; 45,1; 50,1; 53,5; 59,10; 75,2; 78,1; 80,1;
    133,1; 136,1; 138,1; 160,4; 174,3; 187,1; 190,2; 195,0; 204,4; 213,1;
    215,1; 218,0`.
  - `zcomp.h`: `12,0; 13,0; 17,1; 23,1; 37,1`.
  - `zram_drv.c`: `2240,0; 2242,1; 2258,1; 2917,1; 3011,1; 3039,1;
    3054,1; 3068,1`. The file is byte-identical to the version before
    `dc5718e2a`.
- Functional trace: compressed ZRAM reads hold the slot bit spinlock
  and a zsmalloc mapping. The vendor writeback reader already holds a
  `kmap_atomic()` source mapping when it borrows a stream. Both require
  non-sleeping acquisition. The restored per-CPU borrow still covers
  compression, decompression and the compressed output buffer. CPU
  hotplug callbacks own workspace allocation and teardown. Direct LZ4
  uses the in-tree codec and the same block format as the Crypto API
  wrapper. The compressed decoder validates the resulting page length.
- Config: extracted from the kernel in the known-booting
  `E:\T227U-ZS.zip` and persisted locally as
  `/home/legit-su/t227u-zs-tested.config`. The linked image and output
  `.config` match that config byte-for-byte, including FPSGO V3.
  Config SHA-256:
  `ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99`.
  The generic `build_t227u.sh` loads the older r7 config, which disables
  FPSGO V3. Use the established output and the extracted config for this
  branch's A/B test.
- Build command from the source root:

  ```sh
  out=/home/legit-su/t227u-public-repro-build
  export PATH=/home/legit-su/kernel_src.oc.tar/toolchain_611/bin:$PATH
  cp /home/legit-su/t227u-zs-tested.config "$out/.config"
  make -C kernel O="$out" ARCH=arm64 LLVM=1 LLVM_IAS=1 \
    CLANG_TRIPLE=aarch64-linux-gnu- CROSS_COMPILE=aarch64-linux-gnu- \
    KCFLAGS=-w CONFIG_SECTION_MISMATCH_WARN_ONLY=y KSU_VERSION_OVERRIDE=33355 \
    KSU_VERSION_TAG_OVERRIDE=legacy-susfs-manual@465490a2 -j8
  ```

- Full link and module build passed. The linker reported 14 section
  mismatches and modpost reported three duplicate vendor exports.
  The linked kernel contains both direct LZ4 entry points. Local build
  log: `/home/legit-su/t227u-lz4-build.log`.
- Vendor CRC gate: **PASS**. All 197 mapped symbols were present. The
  patch corrected 28 mismatches and verification found zero remaining.
  Local gate log: `/home/legit-su/t227u-lz4-crc.log`.
- Kernel-image SHA-256:
  `40f9c17c298e9963cc67724ea452ce2adbd7d4e548b882d2b4798aebb65895ab`.
- Artifact: `E:\T227U-LZ4.zip`.
  SHA-256:
  `a3df3ff8ff722da36e8688469d1024aeddf51818c85f844220f49dbd966d1d0c`.
- Installer basis: `T227U-VR.zip`, with the same installer, DTB and single
  KernelSU Manager package `33457`. Removed the bundled
  `ramdisk/init.sunflower-performance.rc`,
  `ramdisk/sbin/sunflower-performance.sh` and
  `ramdisk/sbin/t225-perf-extra.sh` overlays. Installer syntax, ZIP integrity,
  embedded image identity, DTB identity and manager identity checks passed.
- Device result: **booted**. ADB reported `sys.boot_completed=1` and the
  expected build stamp `#19 SMP PREEMPT Fri Nov 20 21:10:56 EST 2026`.
  Wi-Fi associated successfully and `wlan_drv_gen4m` and
  `bt_drv_connac1x` were loaded. Bluetooth was off during the check.
  The initial read at Android boot completion preceded Kernel Adiutor's
  setup. After its apply completed, ADB verified 2000 MiB of active LZ4
  ZRAM at priority `-2`, with 34,048 KiB in use and no disk-backed swap.
  VM readback was `swappiness=100`, `vfs_cache_pressure=100`,
  `min_free_kbytes=6484`, `watermark_scale_factor=10` and `page-cluster=0`.
  The boot log search found no unknown symbols, version mismatches,
  sleep-in-atomic warnings or ZRAM errors. Bluetooth operation and an
  LZ4 ZRAM map-load A/B on the conservative profile remain to be tested.

### B-20261120-LZ4M

- Timestamp: 2026-11-20 21:32 EST. Source
  `2cd005a722f03aa28945ab78497cfde289f57475` on
  `codex/t227u-f2fs-bringup`.
- Exact preflight diff: `git show --format= --unified=0 2cd005a72`.
  It covers `backend_lz4.c/.h`, `zcomp.c/.h`, `lz4_compress.c`,
  `lz4_decompress.c`, `lz4defs.h`, `lz4hc_compress.c` and
  `tools/t227u/lz4_roundtrip.c`. Codec reference is Linux
  `5f22fb20497f4983094131f00a734362300d22d2`.
- Functional trace: device creation selects LZ4 or the Crypto API ops.
  CPU prepare allocates the private backend context and stream buffers,
  with cleanup on failure. CPU teardown frees the context through the same
  ops. The existing driver borrow and release paths still pin execution to
  one CPU. Compression and decompression callbacks allocate nothing.
  Plain LZ4 still uses the kernel block format. The codec uses compiler
  builtins for fixed-size copies and handles overlapping final literals.
- Build: the same source root, toolchain, output, config and `make`
  invocation as B-20261120-LZ4. The existing output config and image-embedded
  config both matched `t227u-zs-tested.config` byte-for-byte. Full link and
  module build passed with the recorded section-mismatch and duplicate
  vendor-export warnings. Build log `/home/legit-su/t227u-lz4-modern-build.log`.
- Verification: linked the prior and current ARM64 codec objects against
  the round-trip test, ran both binaries as the tablet ADB shell user and
  removed them. Both passed 1,024 full-page decodes, 1,024 partial decodes
  and 650 in-place decodes. Compressed output digest matched (`7e426a55`).
  This validates tested codec blocks. Backend lifecycle requires a kernel
  boot and live swap I/O check.
- Vendor CRC gate: **PASS**, 197 present, 28 corrected, zero remaining
  mismatches. Gate log `/home/legit-su/t227u-lz4-modern-crc.log`.
- Kernel image SHA-256:
  `aef2942fe7c206eab1c3f518f1fbdebc91774784f97f1665572baec64bef2bd0`.
- Artifact: `E:\T227U-LZ4M.zip`. SHA-256:
  `5a12f1be69558e980731106380275f4a6910b9c37d7161dea5f725cbb0c35108`.
  Installer, DTB and sole manager APK match `T227U-LZ4.zip`.
  ZIP integrity and embedded image comparison passed.
- Device result: **booted**. ADB confirmed build `#20`, Android boot
  completion, Wi-Fi association and loaded Wi-Fi/Bluetooth modules.
  After Kernel Adiutor's apply completed, ADB confirmed 2000 MiB LZ4
  ZRAM at priority `-2`, the conservative VM settings and zero
  ZRAM I/O errors. Swap-out was active. Sustained page-in and workload
  timing remain untested on this image.
- The boot log still shows unresolved vendor FPSGO symbols and CRC
  mismatches in FM radio and GPS modules. The same errors are present
  in the pre-LZ4 `E:\T227U-test-after-crash-dmesg.txt` capture. The
  vendor CRC gate covers the mapped symbols and the Wi-Fi/Bluetooth
  drivers loaded in this boot. No dictionary or stream-ownership change
  is included in this image.

### B-20261120-LZ4-READ

- Source `d0bd91a4c157580f508cdf4de0700e2c3ffba3ff` on
  `codex/t227u-f2fs-bringup`. Exact touched hunks:
  `git show --format= --unified=0 d0bd91a4c`.
- Normal ZRAM LZ4 reads dispatch directly to stateless decompression while
  retaining the slot lock and zsmalloc mapping. Non-spanning compressed
  vendor writeback reads follow the same dispatch. A read spanning pages
  uses a separate preallocated one-page per-CPU buffer. Huge span reads
  copy straight to the destination. The source mapping is released before
  mapping the destination on spanning reads, and the bounce buffer stays
  valid through error diagnostics. Stateful Crypto API backends retain
  the existing non-sleeping stream borrow. CPU hotplug still owns
  allocation, rollback and teardown. The codec and block format match #20.
- Build: same source root, toolchain, output and make flags as
  B-20261120-LZ4M. The output and embedded configs matched the tested
  T227U-ZS config. Full link succeeded. Build stamp:
  `#21 SMP PREEMPT Fri Nov 20 21:49:42 EST 2026`.
- Vendor CRC: **PASS**, 197 mapped symbols present, 28 corrected,
  zero remaining. Logs: `/home/legit-su/t227u-lz4-read-build.log`
  and `/home/legit-su/t227u-lz4-read-crc.log`.
- Local image: `/home/legit-su/t227u-public-repro-build/arch/arm64/boot/Image.gz`.
  SHA-256: `156b9c9996f2d8b86234a5c713802be66e9b94426f628e3d19ac434479584824`.
- Local test artifact: `E:\T227U-LZ4R.zip`, SHA-256
  `4f9d42101272884dfb18f1351d7461597810260de982a241b597661ef33b9588`.
  Reused the verified #20 installer, DTB and sole KernelSU manager APK.
  ZIP CRC, embedded kernel identity and unchanged payload checks passed.
- Device result: **booted**. ADB confirmed build #21, Android boot
  completion, Wi-Fi association and loaded Wi-Fi/Bluetooth modules.
  After Kernel Adiutor applied, ADB verified 2000 MiB of active LZ4
  ZRAM at priority `-2`. The initial readback showed three swap-ins,
  201 swap-outs, zero ZRAM I/O errors and zero kernel OOM kills.
  Sustained page-in remains untested. The archive is local. The active
  swap has no disk backing, so it did not exercise the new writeback
  bounce buffer.

### B-20261120-LZ4-DICT

- Source: `e952c890224f81755de77f6f9db13f7e6ab43e90` on
  `codex/t227u-f2fs-bringup`. Exact hunks:
  `git show --format= --unified=0 e952c8902`.
- Added opt-in, per-device raw dictionary upload via
  `comp_dictionary_size` and `comp_dictionary`. Writes are serialized
  under the initialization lock, offsets must be sequential and disk
  initialization requires a complete upload. The dictionary buffer
  transfers to the compressor only after successful setup and CPU stream
  creation. Reset clears staged data, then frees the live parameters
  after stream teardown. LZ4 copies the prepared template into the
  compression workspace and decodes using immutable dictionary bytes.
  The default path starts with an empty dictionary.
- ARM64 codec check on the tablet passed 1,024 plain round trips and
  192 dictionary page round trips at 16 KiB and 64 KiB. The template
  and per-page dictionary reload produced identical blocks. The tablet
  was running #21 for this codec-object test. Live #22 sysfs and
  block-device round trips remain to be verified.
- Build: same source, toolchain, output and flags as B-20261120-LZ4-READ.
  Full link passed and embedded config matched the tested T227U-ZS
  config. Build stamp: `#22 SMP PREEMPT Fri Nov 20 22:05:08 EST 2026`.
  Build log: `/home/legit-su/t227u-lz4-dict-build.log`.
- CRC gate: **PASS**, 197 mapped symbols present, 28 corrected, zero
  remaining. Gate log: `/home/legit-su/t227u-lz4-dict-crc.log`.
- Kernel image SHA-256:
  `9d1533c9e02726e34f7c5f6ab41cf365011277eaea0e60e2fbb208c63543fa4a`.
- Local test ZIP: `E:\T227U-LZ4D.zip`. SHA-256:
  `f6f36c9be674c8d1c41dd7380f81ac49d983689e73253bd9c2debec3e73f341e`.
  Installer, DTB, single KernelSU manager APK, embedded image identity,
  and ZIP integrity checked. No dictionary data is bundled.
- Device result: **booted**. Android completed boot on #22 and Wi-Fi
  associated. Initial automatic and manual KA setup both hit
  `EINVAL` on the reset attribute because Android's `printf` issued
  the trailing newline as a separate sysfs write. Verified on-device
  that a value-only write succeeds. The corrected transaction run as
  KA's app UID loaded 16,384 bytes, initialized 2040 MiB LZ4 ZRAM,
  and activated swap at priority `-2`. ZRAM errors stayed at zero
  through 241 swap-outs. After a second reboot with the corrected APK,
  KA's ApplyOnBoot log confirmed automatic activation with
  `disk=2139095040 bytes, dictionary=16384 bytes`. ADB readback matched:
  2040 MiB of swap at priority `-2`, three swap-ins, 243 swap-outs,
  zero ZRAM I/O errors and zero kernel OOM kills. Sustained dictionary
  page-in and workload performance are pending.
- Fixed companion KA test build: `E:\KA-LZ4D.apk` from
  `senposage/KernelAdiutor` commit `7932d0da50034f2a8ec195794e2dd8368eb3137c`.
  SHA-256:
  `261e80fbd0e6aa06566e92e795502d279efb8dacebc6356bc3ab2717e6e390bb`.
  The fixture passed dictionary staging, missing or failed upload fallback,
  preservation of active swap during boot, and safe abort on swapoff
  failure. ADB verified the installed replacement APK. The root
  transaction was verified separately on #22.
- Test dictionary: reproduced the original 16 KiB Asphalt candidate
  from the same local capture and training split. Held-out compressed
  totals matched the earlier screen. The private file was staged and
  verified on the tablet at
  `/sdcard/Download/KernelAdiutor/zram-lz4.dict`.
  SHA-256: `500c6218e50dce47279425b2067d0fb06a50df3725ad1c1e262cc9666fadb2af`.
  Automatic boot upload passed. Workload performance remains to be tested.

## Device-side vendor change

Performed in TWRP recovery on 2026-11-20, independently of any boot ZIP:

- Backup: `/vendor/etc/fstab.ramplus.t227u.bak`
- Changed only `/vendor/etc/fstab.ramplus`: commented the
  `/dev/block/zram0 ... zramsize=2147483648,auto_configure` line.
- Verification: vendor remounted read-only; subsequent kernel log reported
  `ZramDevice:0kB` and `Total swap = 0kB`.

This vendor change prevents automatic 2 GiB RamPlus activation. It does not
add an initramfs hook and leaves manual ZRAM configuration available.

## Historical source-only record

### Z-20261120-STREAM-OWNERSHIP

- Timestamp: 2026-11-20 EST.
- Commit: `dc5718e2a21f7c464eb1320737d435917dc4e4d8` on
  `codex/t227u-f2fs-bringup`.
- Disposition: **superseded** by `cbddad6a1`. The original trace missed
  the already-held slot bit spinlock and source mapping. A later run
  linked this mutex version using the older r7 config. The linked build
  was discarded and the tested config was recovered from the ZS image.
- Purpose: first, isolated modern-ZRAM dependency slice. It changes stream
  ownership and CPU-hotplug lifetime only; it deliberately retains the 4.19
  Crypto API backend and introduces no dictionary ABI, compressor change,
  sysfs node, initramfs hook, or vendor-file change.
- Functional trace: `zram_handle_comp_page()`, `__zram_bvec_read()`, and
  `__zram_bvec_write()` are the only callers of `zcomp_stream_get()`. Each
  now acquires the mutex before entering `kmap_atomic()`; CPU-offline takes
  the same mutex before freeing buffers, while a migration race retries if
  the selected stream has been torn down.
- Compile preflight: forced build of
  `drivers/block/zram/zcomp.o` and `drivers/block/zram/zram_drv.o` passed
  under Android Clang r383902 / 11.0.1 using the preserved T227U
  configuration and existing `out-t227u` output directory.
- Full-link status: **not completed**. A duplicate full build was detected
  before link completion and both build processes were stopped to protect the
  shared output directory. Therefore `vmlinux`, `Image.gz`, the vendor CRC
  gate, a ZIP, and a device test are all **not produced / not claimed**.

## 2026-11-21 MT6768 candidate compile checks

- Branch `codex/t227u-f2fs-bringup`, based on the r8 release source and
  later documentation. Commits `46aa41a65`, `3725c88a1`, `213d65daf`,
  `3a399c2b1`, `eddb9b267`, and `5cfbd2725` record the exact patches.
- Used the established source, toolchain, make flags, and
  `/home/legit-su/t227u-public-repro-build` output directory. The
  configuration SHA-256 matched before and after both object builds
  (`ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99`).
- Compiled `lib/scatterlist.o` and
  `drivers/media/common/videobuf2/videobuf2-core.o` first. The video
  object references `__wake_up_sync`. A second object build passed for
  `drivers/cpufreq/cpufreq.o`, `mm/cma.o`, `drivers/mmc/core/bus.o`, and
  `kernel/time/alarmtimer.o`.
- Full link, vendor CRC verification, boot, storage/SD, governor/hotplug,
  and camera/video tests remain pending for this candidate batch.

## 2026-11-21 MT6768 candidate full builds

- Both builds used the existing output directory and the common T227U
  toolchain and flags. The r8 config SHA-256 was preserved
  (`ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99`).
  Both linked and generated `Image.gz`, and both reported the existing
  14 section mismatches and three duplicate vendor module exports.
- Build #23 includes the previous six candidates and the fence ioctl
  patch later committed as `c3c875221`. A host harness compared the
  previous and new ioctl output bytes for count-only, single-fence,
  multi-fence, and error cases. It also verified that single-fence
  detail queries bypass allocation. Image SHA-256
  `a45cc70f77ea0fef26fc5679c4ce6d3d955c75e87da09770b61a0a73b92e9695`.
  Logs `/home/legit-su/t227u-20261121-candidate-full-build.log` and
  `/home/legit-su/t227u-20261121-candidate-crc.log`.
- Build #24 adds the swapoff lock fix `3b8275910`. The raw vendor CRC
  differences matched released build #22, and the applied gate verified
  all 197 mapped exports with zero remaining mismatches. Image SHA-256
  `27edee2f3687f4cb7bcee1c3d441297d6982625fa92404d7b44c05d8bdd0ce54`.
  Logs `/home/legit-su/t227u-20261121-swapoff-build.log` and
  `/home/legit-su/t227u-20261121-swapoff-crc.log`.
- The candidate image is local. Boot, radio, video, and live ZRAM
  resize on this build remain to be tested. The tablet baseline still
  runs #22, with F2FS `/data`, `mq-deadline` selected on `mmcblk0`,
  and the cgroup-v1 memory controller at `/dev/memcg`.

## 2026-11-21 ZRAM page-in candidate

- Build #25 adds `d5a666c06` on `codex/t227u-f2fs-bringup`. Both
  successful page-in paths now leave the compressed backing in place.
  Verified the ordinary slot-release callback remains in `swapfile.c`.
- Incremental build and full link passed in the existing output directory
  with the r8 configuration and vendor ABI string. The raw CRC differences
  matched #22 and the applied gate verified all 197 vendor exports.
- Image SHA-256
  `ca8bb57a935feb0aa005f1a64918021c1e5d6d00179ef5a80912176280f065d7`.
  Logs `/home/legit-su/t227u-20261121-pagein-build.log` and
  `/home/legit-su/t227u-20261121-pagein-crc.log`.
- Local flashable archive `E:\T227U-25.zip`, SHA-256
  `967a2abecb12168a90ca8263a23d5016b610de9357dcb799f69111bc8b95998e`.
  The package contains the exact CRC-verified #25 image. The r8
  AnyKernel installer, DTB, recovery tools, and single KernelSU Next
  Manager APK matched byte for byte. ZIP integrity passed.
- The tablet booted #25, obtained a Wi-Fi IPv4 address, and activated
  2040 MiB of dictionary-backed ZRAM. ADB recorded swap-ins and
  swap-outs with zero ZRAM I/O errors. See the runtime log for the
  remaining FPSGO/XGF work.

## 2026-11-21 XGF test build

- Build ID `B-20261121-XGF-26`, packaged at 02:18 EST.
  Branch `codex/t227u-f2fs-bringup`. Built from `9b50239d1` with the
  source edits committed verbatim as `8be986c48e4ecb6e86df07d2928d9b4adf927d8b`.
  Boot release `4.19.191-28847731-abT227USQSCEYE2`, build #26.
- Exact source hunks since build #25, relative to
  `kernel/drivers/misc/mediatek/performance/fpsgo_v3/`:
  - `composer/include/fps_composer.h`: `-9,0 +10,2`, `-37 +39,2`
  - `composer/src/fps_composer.c`: `-268 +268`, `-285 +285`, `-330,0 +331,2`, `-345,3 +347,2`, `-444 +445`, `-522 +523,2`
  - `fbt/include/xgf.h`: `-103,0 +104,5`, `-265,0 +271`, `-268 +274`
  - `fbt/src/xgf.c`: `-14,0 +15`, `-28,0 +30,7`, `-822,0 +831`, `-841,3 +850,2`, `-844,0 +853`, `-856 +865`, `-1291,0 +1301,11`, `-1294,2 +1314,2`, `-1299,9 +1319,2`, `-1375 +1388`, `-1379 +1391,0`, `-1381 +1392,0`, `-1405,0 +1417,11`, `-1523,2 +1545`, `-1526 +1547,2`, `-1528 +1550,2`, `-1530,4 +1553,7`, `-1535 +1561,28`, `-1611 +1664`, `-1617,0 +1671`, `-1648,0 +1703`, `-1668 +1723,2`, `-1673,8 +1729,3`
  - `fpsgo_main.c`: `-54,0 +55`, `-153 +154,2`, `-172 +174`, `-246 +248,2`, `-300,0 +304,3`

- The MT6765 queue-end notifier snapshots scheduler runtime before
  queueing work. Composer and XGF operate under their existing mutexes.
  The sample carries a start timestamp to detect PID recycling. It has
  no task pointer. XGF reuses its EMA and outer dependency list for the
  render thread, and FBT consumes the result using its existing policy.
  The host test executed the estimator for initialization, bounded and
  zero deltas, buffer isolation, task reuse, idle, counter rollback, and
  vendor callback precedence. Patch style and full link passed.
- Existing r8 output and configuration retained. The .config SHA-256
  was `ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99`.
  Build command from the source root:

  ```sh
  export PATH=/home/legit-su/kernel_src.oc.tar/toolchain_611/bin:$PATH
  out=/home/legit-su/t227u-public-repro-build
  make -C kernel O="$out" ARCH=arm64 LLVM=1 LLVM_IAS=1 \
    CLANG_TRIPLE=aarch64-linux-gnu- CROSS_COMPILE=aarch64-linux-gnu- \
    KCFLAGS=-w CONFIG_SECTION_MISMATCH_WARN_ONLY=y KSU_VERSION_OVERRIDE=33355 \
    KSU_VERSION_TAG_OVERRIDE=legacy-susfs-manual@465490a2 -j8
  ```

- Applied vendor CRC gate passed all 197 mapped exports with zero
  remaining mismatches. The all-module audit in `mt6768-donor-audit.md`
  records ten additional CRC mismatches outside the gate.
  Logs `/home/legit-su/t227u-20261121-xgf-build.log` and
  `/home/legit-su/t227u-20261121-xgf-crc.log`.
- Patched `Image.gz` SHA-256
  `13dc82d003410438020ea47be40a662d529b57b3d577283d3393686ad6cf337c`.
  Local test ZIP `E:\T227U-XGF.zip`
  SHA-256 `2a925a1ec81cb6950fa26de73b6ca9546273a26d88daf8e170044c7dd31f5f1c`.
  The #25 installer payloads, DTB, recovery tools and single KernelSU
  Manager APK matched byte-for-byte. ZIP integrity and embedded kernel
  identity passed.
- Device result **booted**. ADB confirmed #26, completed boot, and
  `fpsgo_enable=1`. A smoke process submitted 12 queue events through
  the normal `/proc/perfmgr/perf_ioctl` frame path. The first frame
  established a baseline. Eleven frames measured 3.069–3.203 ms of
  CPU time and FBT produced ten positive performance indices. Sampled
  CPU time stayed below the corresponding frame interval.
- During a separate ten-second Asphalt capture, the game's SurfaceFlinger
  buffer timestamps advanced while FPSGO recorded zero XGF runtime
  samples and zero FBT performance indices. This verifies the native
  kernel path with an explicit producer. Automatic frame delivery from
  the GSI remains unverified and was absent in the observed workload.
  Traces are at `/home/legit-su/t227u-20261121-xgf-device-smoke.log` and
  `/home/legit-su/t227u-20261121-xgf-asphalt.log`. Both private trace
  instances and the temporary device test binary were removed.
- A separate ABI check on a disposable copy of #26 passed all 203 mapped
  CRCs after adding the reviewed FM and GPS entries. The existing
  `E:\T227U-XGF.zip` was unchanged. This review produced no flashable
  artifact. Gate log `/home/legit-su/t227u-20261121-module-abi-crc.log`.

## 2026-11-21 GED to FPSGO test build

- Build ID `B-20261121-GED-27`, packaged at 02:40 EST. Branch
  `codex/t227u-f2fs-bringup`. Built from `38f30869e` with source edits
  committed verbatim as `29e07a2f1caf0c8e08ad45a167c8f1d913f5b55a`.
  Boot release `4.19.191-28847731-abT227USQSCEYE2`, build #27.
- Exact kernel hunks since build #26:
  - `kernel/drivers/gpu/mediatek/ged/src/ged_bridge.c`: `-146,0 +147,7`
  - `kernel/drivers/misc/mediatek/include/mt-plat/fpsgo_common.h`: `-12,0 +13,4`
  - `kernel/drivers/misc/mediatek/performance/fpsgo_v3/base/src/fpsgo_base.c`: `-531 +531`
  - `kernel/drivers/misc/mediatek/performance/fpsgo_v3/composer/include/fps_composer.h`: `-40,0 +41,2`
  - `kernel/drivers/misc/mediatek/performance/fpsgo_v3/composer/src/fps_composer.c`: `-282,0 +283,38`, `-288 +325,0`, `-290,2 +326,0`, `-331,34 +366`, `-375,0 +378,35`
  - `kernel/drivers/misc/mediatek/performance/fpsgo_v3/fbt/src/fbt_cpu.c`: `-633,0 +634,2`, `-640,4 +642,4`, `-646 +648`, `-1754 +1756,2`
  - `kernel/drivers/misc/mediatek/performance/fpsgo_v3/fpsgo_main.c`: `-8,0 +9`, `-41,0 +43`, `-48,0 +51`, `-82,0 +86,3`, `-267,0 +274,6`, `-276,0 +289,29`

- While Asphalt reported slow loading on #26, a five-second ADB sample
  showed flat eMMC request counters, near-zero memory and I/O pressure,
  and zero ZRAM failed reads and writes. About 529 MiB of memory was
  available and 1.67 GiB of swap was free in the first snapshot. The
  app was still alive and its most active worker threads were mostly
  sleeping on futexes. The snapshot did not establish the load cause.
- On #27, a successful GED queue from the selected process reaches
  XGF and FBT through the existing FPSGO workqueue. The ioctl caller
  supplies its own task sample before queuing work. The worker confirms
  the target is still selected. Compositor calls, invalid window IDs,
  and known different owners do not enter this path. GED has completion
  timestamps only, so its frames skip enqueue-length reports and the
  rescue timer that depends on enqueue-start timing.
- The selected process control is
  `/sys/module/fpsgo_main/parameters/ged_tgid`, verified in the linked
  object. Root can set the current game process ID, and zero is the
  default and disables forwarding. Worker activity and render expiry
  remain bounded by the existing FPSGO workqueue and idle handling.
- Host checks covered opt-in, caller and owner scope, invalid window,
  allocation failure, disabling queued work, monotonic completion,
  and legacy enqueue timing. Full link passed. The build reused the
  #26 command, r8 config, and established output directory.
  Config SHA-256
  `ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99`.
- Applied CRC gate verified all 203 mapped exports, including the
  reviewed GPS and FM updates, with zero unexpected CRCs after patch.
  A second import scan confirmed zero built-in CRC mismatches for
  Wi-Fi, Bluetooth, FM, and GPS. Logs
  `/home/legit-su/t227u-20261121-ged-fpsgo-build.log` and
  `/home/legit-su/t227u-20261121-ged-fpsgo-crc.log`.
- `Image.gz` SHA-256
  `3e082a36b1418a207707a5afa4457a328d713198ef2ecb1a29c8a4eda849ee13`.
  Local test archive `E:\T227U-GED.zip` SHA-256
  `d88d1742a77a24cca4b6ab568741ff775ead02c57e2c592e695a5893806f6954`.
  Package integrity and embedded image identity verified. The #26
  installer, DTB, recovery tools, and single manager APK match byte for
  byte.
- Device result **booted**. ADB confirmed #27, completed boot, and
  `ged_tgid=0`. Wi-Fi got IPv4. The Bluetooth, GPS, and FM modules
  loaded. GPS and FM created `/dev/stpgps` and `/dev/fm`, and the GNSS
  services were running. Reception and Bluetooth pairing were outside
  this check.
- With the bridge off, 197 GED buffers produced zero FPSGO frames.
  With Asphalt selected, 53 of 53 GED buffers reached the FPSGO
  composer. XGF returned 51 positive CPU samples, and FBT emitted 50
  positive indices. The game process stayed the same during the
  capture. The repeat off/on/off/on/off trace reproduced forwarding
  only while selected. CPU governor minimums and maximums matched in
  all five samples.
- Frame cadence varied between capture windows. The test verifies
  routing and CPU policy readback. A matched race or load remains
  needed to measure the performance effect. Both private trace
  instances were removed and the bridge was restored to zero.
  Logs `/home/legit-su/t227u-20261121-ged-device-ab.log` and
  `/home/legit-su/t227u-20261121-ged-device-repeat.log`.

## 2026-11-21 Asphalt server-sync storage check

- The device was still running #26. Its running config enables
  `CONFIG_MMC_MTK_PRO`, and the eMMC host uses MediaTek ComboA.
  The donor DMA-map change in `54d4c1aed` modifies the generic
  `mtk-sd` driver, which the running config excludes. The active MMC
  core change in `213d65daf` releases a device-tree reference during
  card removal or failed registration.
- F2FS `/data` resolves to `mmcblk0p52`. The `mmcblk0` counters were
  identical over the four-second sync-stall sample, with zero queued
  requests and 0.00% ten-second I/O pressure. ZRAM reported zero failed
  reads and writes. The available kernel ring covered roughly three
  minutes and contained no matching MMC resets, timeouts, tuning
  failures, or block/F2FS I/O errors.
- Wi-Fi was validated. Asphalt's Firebase telemetry connection failed
  and its hostname resolved to loopback on the tablet. The app log
  did not identify a failed request to the game's synchronization
  backend. The active eMMC scheduler was Kyber during this capture.

## 2026-11-21 automatic GED to FPSGO test build

- Build ID `B-20261121-GED-AUTO-28`, packaged at 03:00 EST. Branch
  `codex/t227u-f2fs-bringup`. Built from `82fb9a4f8` with source edits
  committed verbatim as `1a4908726bc638c1ab3438dce64e0a48502ced4d`.
  Boot release `4.19.191-28847731-abT227USQSCEYE2`, build #28.
- Exact kernel hunks since #27 in `kernel/drivers/misc/mediatek/performance/fpsgo_v3/fpsgo_main.c`: `-9,0 +10`, `-31,0 +33`, `-86 +88`, `-88 +90`, `-232,0 +235,36`, `-275,2 +313`, `-293 +330,6`, `-295,2 +337,4`

- The Android GSI places Asphalt and Launcher in `/top-app`. Automatic
  GED selection matches the process leader's cpuset at the ioctl and
  validates that it is still selected before the worker uses a sample.
  The worker also checks task start time against the sample so a recycled
  TID cannot inherit queued work. The existing GPU policy is kept.
- `ged_tgid=-1` now ships as the default and follows the top app.
  A positive TGID selects a single process, and zero disables forwarding.
  On the running #27 tablet, Asphalt was selected again after the
  earlier capture. FBT reported a positive index and the bridge was
  left active at the user's request.
- Host checks covered top-app selection, demotion, exact and truncated
  paths, overrides, thread reuse, changed process ownership, and exit.
  The linked default was verified as `-1`. The full build reused the
  #26 command, the established output directory, and the r8 config
  SHA-256 `ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99`.
- Applied CRC gate verified all 203 mapped exports. The independent
  import scan found zero built-in CRC mismatches for Wi-Fi, Bluetooth,
  FM, and GPS. Logs `/home/legit-su/t227u-20261121-ged-auto-build.log`
  and `/home/legit-su/t227u-20261121-ged-auto-crc.log`.
- `Image.gz` SHA-256
  `c60643204781aa1d0280abe9f22725d989b631888687b274f6c4cb5453d7b9e5`.
  Local test archive `E:\T227U-AUTO.zip` SHA-256
  `4afbb57777fdc62035512105636afe5f60a19b0229b610042b0cbc36bdd4eb49`.
  Archive membership, integrity and embedded image identity passed.
  All installer payloads and the single manager APK match #27.
- Device result **booted**. ADB confirmed #28 and read `ged_tgid=-1`
  from its default control. Foreground-app switching and Asphalt
  performance in automatic mode still need a matched test.

## 2026-11-21 MT6631 FM app compatibility

- Build #28 loads `fmradio_drv_mt6631`. The Android 14 GSI exposes
  `/dev/fm`, the vendor has MT6631 firmware and configuration, and
  the audio policy includes FM tuner ports. A temporary probe using
  the MediaTek FM chip-ID ioctl returned `0x6631`. The probe was removed.
  Station reception and audio playback remain untested.
- [RevampedFMRadio's MediaTek branch](https://github.com/iusmac/RevampedFMRadio/tree/mtk)
  uses `/dev/fm` via `libmtkfmjni`.
  [TechyMinati's FMRadio source](https://github.com/techyminati/android_packages_apps_FMRadio)
  explicitly supports MT6631. Both use the system shared UID and
  platform signing. Neither upstream publishes an APK release.
  The current GSI's framework APK signer differs from the AOSP public
  platform test certificate. A direct port would need integration and
  signing with this GSI's platform key, or a separate app design with
  an explicitly authorized FM backend.

## 2026-11-21 RevampedFMRadio build

- Built the unmodified upstream MediaTek source at
  `02a4f9991434e60931c539e67a0b5e24cf0a2c35` in
  `/home/legit-su/t227u-revamped-fmradio`. The work directory is
  `/home/legit-su/t227u-fm-build`.
- The main APK retains `com.android.fmradio`, version `3.1.3-mtk`,
  and the system shared UID. It includes ARM64 `libmtkfmjni.so` with
  its JNI entry point. The separate recordings APK and upstream
  privileged-permission XML are in the same archive.
- Java and resources used Android 14 framework inputs. JNI used NDK
  r27c, a local compatibility include for the legacy Android logging
  header, and the GSI's `libcutils` as a link input. Packaging used
  SDK 35 tools, CardView 1.0.0, and AndroidX Core 1.12.0.
- Local archive `E:\T227U-FMRadio.zip`, SHA-256
  `244caf9dd54ecf535326cf3638ed0be09cc1ef61b0497b373de7fbd86edba1c4`.
  Verified both manifests compile at API 34, APK alignment and
  integrity, ARM64 JNI identity, and ZIP integrity.
- Both APKs are unsigned ROM integration artifacts. The current
  GSI uses its own platform signer, so install and FM playback
  testing still require suitable signing and integration.

- On request, a separate signed APK variant with its own application UID
  and its signed recordings companion were sideloaded. KernelSU Next
  granted root to `com.android.fmradio` using the stock app-profile CLI.
  Launching reached the FM activity and then crashed during
  `FmService` construction. Android's audio service denied
  `MODIFY_AUDIO_ROUTING` in `getMediaAudioProductStrategy()`.
  The two data apps remain installed and the FM app's root profile remains
  granted. The platform integration ZIP and the system partition were
  unchanged.

- The systemless version-code 8 variant retains the signer and
  application UID. KernelSU module `t227u_fmradio_priv` mounts the
  privileged APK and adds the FM permission allowlist. Android granted
  audio routing and tuner capture after reboot.
- The app's initial `/dev/fm` SELinux denial was resolved by assigning
  the node to the app's verified group and allowing only the needed
  tuner ioctls. SELinux remains enforcing. The app opened the tuner,
  scanned, and tuned successfully. Android reported PLAYING, and the
  app was left running.
- The final late service re-applied the device group and policy in a
  manual test. A subsequent reboot with this final service remains
  untested. Local module archive
  `/home/legit-su/t227u-fm-build/root-install/fm-systemless.zip`,
  SHA-256 `b9538d0230fd030037c7287b325eafd01e37f66070334494912f507f1bd03121`.

### FM reception disposition

**Unsupported on SM-T227U hardware.** On build #28, the MT6631 reported
chip ID 0x6631, powered up, and accepted a tune to 98.9 MHz. On the
successful reinsertion, MT6357 ACCDET identified a 4-pole headset.
Android registered the wired route and delivered the plug event to
RevampedFMRadio. The tuner returned RSSI -114 for three consecutive
reads with no stereo lock, and the user heard static.

The headset detection result confirms the jack switch and codec
classification. The RF connection from the jack to the tuner remains
unverified. Samsung's T227U board schematic and BOM are confidential.
FM reception is outside the supported feature list for this device.

## 2026-11-21 donor audit build #29

- Build ID `B-20261121-DONOR-29`. Branch
  `codex/t227u-kernel-bringup`. Compiled from `532b5a473` with
  the changes committed verbatim as `b1e9f9ae7`, `01f40c929`,
  and `c21e15097`. Kernel release
  `4.19.191-28847731-abT227USQSCEYE2`, build #29.
- Exact source changes are in the three commits. Files touched
  `kernel/drivers/opp/of.c`,
  `kernel/drivers/power/supply/power_supply_sysfs.c`,
  and `kernel/net/sched/sch_fq_codel.c`.
- Reused the #26 command, Clang 11.0.1, and
  `/home/legit-su/t227u-public-repro-build`. Config SHA-256 before
  and after was
  `ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99`.
- Checkpatch reported zero errors or warnings. An extracted host
  harness passed uevent key/value checks for all 292 property names,
  full key-table and buffer handling, 64-bit OPP scaling, and FQ-CoDel
  default MTU bounds.
- Full link and module build passed with the existing 14 section
  mismatches and three duplicate vendor exports. The CRC gate verified
  all 203 mapped exports, corrected 28 values, and verified zero
  remaining mismatches. Logs
  `/home/legit-su/t227u-20261121-donor-resume-build.log` and
  `/home/legit-su/t227u-20261121-donor-resume-crc.log`.
- CRC-patched `Image.gz` SHA-256
  `1fe53ef121ad8e66f0730ae66aaa2bbfe0013488a21904eefec5e69662de2025`.
  Build verification is host-only. The tablet remains on #28.

## 2026-11-21 eMMC and reclaim test build #30

- Build ID `B-20261121-IO-30`, branch
  `codex/t227u-kernel-bringup`. Built from `10fa0ca30` with changes
  committed verbatim as `65f7736ae` (`kernel/block/blk-stat.c`),
  `bd68797df` (`kernel/mm/vmscan.c`), and `a26c71901`
  (`kernel/drivers/mmc/host/mediatek/ComboA/dbg.c`).
  Release `4.19.191-28847731-abT227USQSCEYE2`, build #30.
- Reused the #26 command, Clang 11.0.1, and
  `/home/legit-su/t227u-public-repro-build`. The before and after
  config SHA-256 matched
  `ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99`.
- Checkpatch passed. An extracted host harness covered the logging
  default, write validation, disable before the timestamp and ring
  writes, enable during a command, ring wrap, and an interleaved
  completion. The link contains the `msdc.cmd_history` parameter.
- Full link passed with the existing 14 section mismatches and
  three duplicate vendor exports. The applied gate verified all 203
  vendor CRCs, patched 28 mismatches, and verified zero remaining.
  Logs `/home/legit-su/t227u-20261121-io-build.log` and
  `/home/legit-su/t227u-20261121-io-crc.log`.
- CRC-patched `Image.gz` SHA-256
  `19097118fe0080b3a253ffc3eb7ffcc0c94e5c55818511369df7ebd3189df8a5`.
  Local test ZIP `E:\\T227U-IO.zip` SHA-256
  `265a72e7cbd10db27375fb7e97048cf64b09a7e467f6cf16a9abdd70d1c86f73`.
  ZIP integrity and embedded-image identity passed. All other entries,
  including the installer, DTB, recovery tools, and single KernelSU
  Manager 33457 APK, match the booted #28 ZIP byte for byte. Device
  boot, radio, and latency testing for #30 remain pending.

### ComboA command history default after build #30

- Changed `kernel/drivers/mmc/host/mediatek/ComboA/dbg.c` so the
  zero-initialized capture generation starts with command logging
  disabled. Root can write `1` to
  `/sys/module/msdc/parameters/cmd_history` to enable capture.
- Recompiled the ComboA `dbg.o` target with Clang 11.0.1 in the
  established output directory. Verified the generation is in
  zero-filled BSS and the module parameter is present. The config hash
  matched build #30. Log
  `/home/legit-su/t227u-20261121-msdc-default-off-object.log`.
  Object verification only. The running #30 tablet already has
  capture disabled through its runtime setting.

## 2026-11-21 r9 build #31

- Build ID `B-20261121-R9-31`. Built kernel source
  `35f338bf4f6d0b8af065aab1407f2c0e65261d53` on
  `codex/t227u-kernel-bringup`. Release
  `4.19.191-28847731-abT227USQSCEYE2`, build #31.
- Reused the #26 command, Clang 11.0.1, and the established
  `/home/legit-su/t227u-public-repro-build` output directory.
  The config hash remained
  `ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99`.
  The exact build input is tracked as `configs/t227u-r9.config` and
  selected by the public build script.
- Full link passed with the existing 14 section mismatch and three
  duplicate vendor export warnings. The linked history generation is
  zero-filled and the runtime command history control remains present.
  The applied CRC gate verified all 203 mapped exports after applying
  28 overrides. An independent import comparison matched all built-in
  imports for seven vendor Wi-Fi, BT, connectivity, GPS, and FM modules.
  Logs `/home/legit-su/t227u-20261121-r9-build.log`,
  `/home/legit-su/t227u-20261121-r9-crc.log`, and
  `/home/legit-su/t227u-20261121-r9-imports.log`.
- Patched image SHA-256
  `c5f5c189daa3ffffe1ecf11f048df33c352b3ccba56540a53c38ab61c7263ff8`.
  Local release candidate `E:\\T227U-R9.zip` SHA-256
  `946128ef597ea2a1e7f0d3cbd5645ca7705d4e20054e25e9f291cd0291d13ad8`.
  The ZIP replaced the kernel and installer display string from #30.
  The recovery payloads, DTB, and single Manager 33457 APK were
  matched byte-for-byte. The standalone Manager and Kernel Adiutor
  match the hashes of the corresponding published assets. The
  trainer script was copied from the tagged source and its help
  command completed.

## GPU OC test builds #32 and #33

- Build #32 compiled the first 775, 800, and 825 MHz table revision
  on base ae95d6ebb. Link and the 203-entry CRC gate passed. The
  cap condition in that revision would have disabled explicit
  lower caps on other GPU segments. Build #33 superseded it before
  packaging. The #32-only change was the use of
  g_segment_id == MT6765_SEGMENT alone in the target cap condition.
  Logs /home/legit-su/t227u-20261121-gpu825-build.log and
  /home/legit-su/t227u-20261121-gpu825-crc.log.
- Build #33 used source 83b5e4e1df5d87de0fdc829bd51026eb48786da0
  on codex/t227u-kernel-bringup. The complete diff covers
  kernel/drivers/gpu/mediatek/gpufreq/mt6765/mtk_gpufreq_core.c and
  mtk_gpufreq_core.h. The added bins request nominal 825 mV through
  the existing VCORE QoS mapping. Segment 3 starts at its 680 MHz
  stock OPP and returns to 680 MHz when resetting the OC ceiling.
- Both builds used the #26 command, Clang 11.0.1, the established
  /home/legit-su/t227u-public-repro-build output directory, and
  config SHA-256
  ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99.
  Kernel release 4.19.191-28847731-abT227USQSCEYE2.
- Checkpatch reported zero errors and warnings. A host harness
  compiled the driver policy functions and checked startup at 680,
  all three cap writes, applying a lower cap while active, thermal
  clamp behavior, voltage bounds and reset, and lower caps on other
  segments. Verified the nine linked Segment-3 OPP rows and CRC
  imports for the seven Wi-Fi, BT, connectivity, GPS and FM modules.
- Build #33 linked with the baseline 14 section mismatches and three
  duplicate vendor export warnings. The CRC gate applied the 28
  required overrides and verified all 203 mapped exports with zero
  remaining mismatches. Logs under /home/legit-su use prefix
  t227u-20261121-gpu825 with suffixes -final-build.log,
  -final-crc.log, -policy.log, -linked.log, and -package.log.
- CRC-patched Image.gz SHA-256
  8a1b9c37ac9edcdd8cb4e76fdcffdf9b656c2f7ebf7d4748e152de57396b1661.
  The local test ZIP E:\T227U-GPU.zip SHA-256
  c9d1cccdff3f1604d8ac9ce8d9daa501db633d6c1d14795011dfa4b52fcfc1da
  passed ZIP integrity checks and embedded image comparison. The
  only payload changes from the r9 candidate are the image and
  installer display string. The ZIP contains one Manager 33457 APK.
  Tablet boot, rail readback under load, and bin stability are pending.

## GPU 1 GHz test build #34

- Build #34 used kernel source 914fef7c89b202bc894601d8184c0b398b792761 on
  codex/t227u-kernel-bringup. The exact diff is in
  kernel/drivers/gpu/mediatek/gpufreq/mt6765/mtk_gpufreq_core.c and
  mtk_gpufreq_core.h. The added Segment-3 bins are 850, 875, 900,
  925, 950, 975, and 1000 MHz, with the existing shared VCORE
  request. Startup and cap reset use the stock 680 MHz point.
  The 975 and 1000 MHz bins program the experimental divide-by-two
  path using the existing clock parking sequence. The VCO targets
  are 1.95 and 2.0 GHz. All bins through 950 MHz use the established
  divider. The legacy raw fixed-voltage clock control rejects new
  above-950 MHz frequencies before writing the regulator.
- Reused the #26 command, Clang 11.0.1, and
  /home/legit-su/t227u-public-repro-build. The before and after
  config SHA-256 matched
  ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99.
  Kernel release 4.19.191-28847731-abT227USQSCEYE2.
- Checkpatch reported zero errors and warnings. Host harnesses
  compiled the current driver functions and verified the stock
  startup, requested caps, active cap reduction, thermal clamp,
  voltage bounds, all seven PLL DDS values, parked clock writes,
  the /4 to /2 transition and return to /4, and rejection of
  invalid frequencies and non-Segment-3 /2 requests. The linked
  kernel contains all 16 expected Segment-3 OPP rows.
- Full link passed with the existing 14 section mismatch and
  three duplicate vendor export warnings. The CRC gate corrected
  28 values and verified all 203 exports with zero remaining
  mismatches. A separate import check passed for seven vendor
  Wi-Fi, BT, connectivity, GPS, and FM modules.
- Logs in /home/legit-su with prefix t227u-20261121-gpu1000 and
  suffixes -build.log, -crc.log, -policy.log, -pll.log, -linked.log,
  and -package.log. CRC-patched image SHA-256
  b1ee743f15d4bb51d45ee5729fdb6d348f368516177738258ef58c1f6a90c8cf.
- Local E:\T227U-G1.zip SHA-256
  19a818185a64181571446d3b6a12230705c47a2d9a1bb05764cd858b67a8eaf5.
  Checked ZIP integrity, embedded image identity, recovery payload
  modes, and the single Manager 33457 APK. The image and installer
  display string are the only changed payloads from the r9 template.
  Build #34 boot and GPU stability remain pending device testing.

## 2026-11-22 runtime top VCORE test builds #35 and #36

- Build #35 used 0d9556a6871cde6b9ac752e92d5a079f883dac1f and
  passed the link and the 203-export CRC gate. It was superseded
  before packaging when the host harness flagged the unsigned
  conversion in the sysfs write return expression. Logs
  /home/legit-su/t227u-20261122-vcore-build.log and
  /home/legit-su/t227u-20261122-vcore-crc.log.
- Build #36 used 1c594628196ec2fed5189c143108f7508ea1d980 on
  codex/t227u-kernel-bringup. Exact kernel changes are in the two
  commits. They cover the MT6765 DVFSRC debug driver, its header,
  the SPM common wrapper, and the secure service header. Build
  #36 preserves signed write errors explicitly.
- The test sysfs file is
  /sys/devices/platform/10012000.dvfsrc/helio-dvfsrc/dvfsrc_top_vcore_uv.
  It accepts 800000, 806250, 812500, 818750, or 825000 in µV.
  Writing 0 restores the stock 800000 µV command. No voltage
  change runs automatically. A read shows the programmed command,
  the PMIC regulator readback, and the active DVFSRC gear. The
  regulator may reflect the new command only on a gear transition.
  This experiment adjusts shared VCORE for all users of the top gear.
- The code verifies the current firmware gear and SPM command
  layout before invoking the locked secure service. It checks the
  return value and command readback and attempts rollback when
  the top command changes unexpectedly. The compiled host
  harness covered all selectors, range rejection, command and
  regulator reporting, reset, firmware errors, mismatched
  command rollback, and rejection of other layouts. Linked
  symbols include the sysfs attribute, its two callbacks, and the
  SPM wrapper. The 16 linked GPU OPP rows match build #34.
- Reused the #26 command, Clang 11.0.1, the established
  /home/legit-su/t227u-public-repro-build output directory and
  config SHA-256
  ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99.
  Kernel release 4.19.191-28847731-abT227USQSCEYE2.
- Checkpatch passed. The final link reported the existing 14
  section mismatches and three duplicate exports. The CRC gate
  fixed 28 CRCs and validated all 203 mapped exports. All seven
  vendor connectivity module import checks passed. Logs in
  /home/legit-su with prefix t227u-20261122-vcore and suffixes
  -final-build.log, -final-crc.log, -host.log, -symbols.log,
  -imports.log, and -package.log.
- Local E:\T227U-VC.zip SHA-256
  9313b4a803e480303c62ea4ed34afa68b741bb91a3170794c418ed7625b24360.
  CRC-patched Image.gz SHA-256
  4adda16bc59999cf08816202c69ca025258a65f3d3d768f322e572ae4a7f3ae1.
  ZIP integrity, embedded image identity, single Manager APK, and
  installer payload comparison passed. Boot, firmware acceptance,
  and active-gear rail readback remain pending on hardware.

## 2026-11-22 VCORE readback test build #37

- Built 9f2071bace518519042fd8e46644f0445e7d09bc on
  codex/t227u-kernel-bringup. The source diff is in
  kernel/drivers/misc/mediatek/dvfsrc/dvfsrc-debug-v61.c. Uses the
  normalized gear table in the power driver and reports live
  VCORE independently when the command preflight fails.
- Built in /home/legit-su/t227u-public-repro-build with the #26
  command and unchanged config SHA-256
  ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99.
  Host harness passed with ascending firmware table input and no
  optional debug cache, including write rejection with a valid
  live voltage readout. Checkpatch passed. All 203 mapped CRCs
  and all seven vendor module import comparisons passed.
- Logs in /home/legit-su under prefix t227u-20261122-vcore-a
  with -build.log, -crc.log, -host.log, -imports.log, and
  -package.log suffixes. CRC-patched image SHA-256
  32e5e0b41791cd20085e32837c3ccb2940dd2ba21d6d701381be7ae841892f53.
  Local E:\T227U-VC2.zip SHA-256
  4c756d4b1270c4ae1a4c8014a6381d7107911b4924985de35912a18a8ea05f58
  passed integrity, embedded image and installer payload checks.
  Boot and live write acceptance remain pending.

## 2026-11-22 experimental 900 mV VCORE ceiling build #38

- Built c99b674b6051f168de5798aa90793e46d088df7e on
  codex/t227u-kernel-bringup in the established
  /home/legit-su/t227u-public-repro-build with the #26 command.
  Config SHA-256 before and after
  ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99.
- The complete diff changes the DVFSRC debug driver and its
  header. Its experimental ceiling is 900000 µV and it advertises
  the limit separately through dvfsrc_top_vcore_max_uv. The
  existing command/readback format is unchanged. Firmware startup
  retains the stock 800000 µV top gear. Setting a new voltage is
  manual and remains volatile.
- Checkpatch passed. The host harness verified every selector
  from 45 through 61, rejection above 900000 µV, restore on
  mismatch, stock reset, and rejected firmware writes. All 203
  mapped vendor CRCs and all seven separate vendor import checks
  passed. The four baseline link warnings were present.
- Logs under /home/legit-su use t227u-20261122-vcore900 with
  -build.log, -crc.log, -host.log, -imports.log, and -package.log.
  CRC-patched image SHA-256
  d90d33f93f5a641766c1e47517e437ec8f815decbf7598983e2ecaf04a41559a.
  Local E:\T227U-900.zip SHA-256
  0234541066433ea7bba59ef30f0f79ecc705f3473e821f33793c70dfac88b4b2
  passed integrity, embedded image and installer payload checks.
  Running #38, voltage above 825 mV and VCORE/SRAM headroom
  at those voltages remain unverified on hardware.

## 2026-11-22 VCORE ceiling follow-up build #39

- Built 46eac9a8c98604eb0c8ef119318c73313a9991d3 on
  codex/t227u-kernel-bringup in the established
  /home/legit-su/t227u-public-repro-build with the #26 command.
  The one-line change in dvfsrc-debug-v61.c restricts the top
  gear override and advertised ceiling to 875000 µV. Startup
  still uses the firmware's stock 800000 µV command. The build
  did not change the VSRAM setting.
- Config SHA-256 before and after
  ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99.
  Checkpatch passed. The host harness verified every selector
  from 45 through 57, rejection above 875000 µV, reset and
  rollback. The link and all 203 mapped CRC checks passed,
  including separate import comparisons for the seven vendor
  connectivity modules.
- CRC-patched image SHA-256
  0dd3b367358fd68b223392463ca02cafefefae0ef9d655be1cda3ee470aba6b6.
  Local E:\T227U-875.zip SHA-256
  cd70fc5930dd204027508034c27baebc2296b79d8ce42e75e32c4cccd5a9d5d1.
  ZIP integrity, embedded image and installer payload checks
  passed. Logs under /home/legit-su use t227u-20261122-vcore875
  with suffixes -build.log, -crc.log, -host.log, -imports.log,
  and -package.log. Build #39 supersedes #38 for further VCORE
  testing. Boot and voltages above 825 mV remain unverified.

## 2026-11-22 guarded VSRAM test builds #40 and #41

- Build #40 compiled source 78bfed6192abde607de31668714027b8ff4babac.
  It added the guarded SRAM test and passed link and CRC gating.
  The extracted host check identified two signed comparisons.
  Build #41 fixed the comparisons and validates the reported
  DVFS level count before it trusts the force-OPP state. Build
  #40 was superseded before packaging. Logs use the prefix
  /home/legit-su/t227u-20261122-vsram with -build.log and -crc.log.
- Build #41 used source c6cc2c556e1bd1f742a87881018a20b1d5030d3d
  on codex/t227u-kernel-bringup. Both commits cover the DVFSRC
  v61 debug driver, probe and PM hooks, and their header. Used
  the established /home/legit-su/t227u-public-repro-build, #26
  command and config SHA-256
  ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99.
- The root-only file dvfsrc_vsram_test_uv under the helio-dvfsrc
  path accepts 900000–950000 µV in 6250 µV steps. It reads the
  MT6357 regulator directly and shows SRAM, VCORE, active gear,
  and the VCORE floor state. It requests and verifies the 700 mV
  VCORE floor before raising VSRAM. It refuses a transition if
  the measured or programmed VCORE would leave less than 100 mV
  of nominal headroom. While the floor is active, it blocks
  suspend and forced DVFSRC OPPs. Both voltage controls remain
  opt-in and the stock commands take effect at boot.
- To restore, reset the top VCORE request to 800000 µV using KA
  or write 0 to dvfsrc_top_vcore_uv. Allow gear changes until
  the live VCORE reading is at or below 800000 µV. Then write 0
  to dvfsrc_vsram_test_uv and confirm a 900000 µV readback with
  floor_active=0. The driver retains the floor after a failed
  SRAM rollback.
- The extracted host harness passed bounds, floor-acquisition
  failure, signed errors, both readbacks, coupled voltage limits,
  suspend, reset ordering and rollback cases. Checkpatch, full
  link, all 203 vendor CRCs and all seven connectivity module
  import comparisons passed. Logs use the same prefix with
  -host.log, -final-build.log, -final-crc.log, -imports.log and
  -package.log suffixes.
- CRC-patched image SHA-256
  81ea3a78694f9dc474b6597db1bd837e8b8e6b896b949e58d3d0daa6f7904300.
  E:\T227U-SR.zip SHA-256
  7880b7869d09b05b95d10afc018146a0e3ca78c42ade3ce2c73c4b3926bb372a.
  ZIP integrity and payload verification passed. A copy on the
  tablet at /sdcard/Download/T227U-SR.zip matched that hash.
  The tablet was running #38 when the copy was staged. Boot
  and actual VSRAM writes still require device verification.

## 2026-11-22 shared SRAM 75 mV gap build #42

- Built kernel source 8ead3ff54fdc4e55ed2642d532184b60f62a2e50
  on codex/t227u-kernel-bringup. The source diff is confined to
  dvfsrc-debug-v61.c. The top VCORE override validates measured
  VSRAM before any increase, including with the SRAM test inactive.
  The absolute VCORE ceiling is 875 mV and the minimum gap for
  VCORE and VSRAM writes is 75 mV. The published effective ceilings
  are 825, 850, and 875 mV at 900, 925, and 950 mV SRAM. The SRAM
  test keeps the 700 mV floor and suspend interlock. The rail
  readback now includes its maximum voltage and minimum gap.
- Reused the #26 build command, established toolchain and output
  /home/legit-su/t227u-public-repro-build. Config SHA-256
  ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99.
  Host tests verified all three effective ceilings, rejected
  requests with inadequate headroom or unreadable VSRAM, and
  covered floor, readback, suspend, reset, and rollback handling.
  Checkpatch passed, and the CRC gate validated all 203 exports
  and seven separate vendor connectivity module import sets.
- Logs under /home/legit-su/t227u-20261122-gap75 with -build.log,
  -crc.log, -imports.log and -package.log suffixes. Image SHA-256
  8de1da3013df31bb6ebe0db0ac98bbca22eae41ecff9417a8b53c28e36ea1d3b.
  Local E:\T227U-75.zip SHA-256
  f251c7071c16aeb29790e1577c14d4951b70048322be53c36cc1b3039a5a9ca1.
  The verified tablet copy is /sdcard/Download/T227U-75.zip.
  The tablet was still on #41 with the first VSRAM test active
  when the ZIP was staged. Boot and live validation are pending.

## 2026-11-22 live GPU rail readback build #43

- Built kernel source 8d858617f878b0361337c043ecf7f3bf752de13a
  on codex/t227u-kernel-bringup. The diff changes the vcore and
  VSRAM fields in the MT6765 GPU diagnostics to read the shared
  physical rails. Regulator read errors remain signed. The
  GPU's internal DVFS helpers and build #42 rail guard remain
  intact. Reused the #26 command and
  /home/legit-su/t227u-public-repro-build with unchanged config
  ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99.
- Checkpatch and the host diagnostic harness passed. The
  harness covered each rail, both unit conversions, missing
  regulator handles, and signed regulator errors. The 203-entry
  CRC gate and all seven separate vendor connectivity import
  checks passed. Log prefix /home/legit-su/t227u-20261122-rails
  with -build.log, -crc.log, -host.log, -imports.log and
  -package.log suffixes.
- Image SHA-256
  003862d325ed6d618e4236f009a2921a5a3aadcafea554eb3e3fcdb455c082c3.
  E:\T227U-RL.zip SHA-256
  74e5f11696e2856727ef0191e3774e137444bee2f02c9341d6a5fab9f49e040d.
  ZIP integrity, embedded image and installer payload checks
  passed. Boot and live readback on build #43 are pending.

## 2026-11-22 962.5 mV SRAM test build #44

- Built f1e7cd295eb19e60189839e2ee1783de34d77bcf on
  codex/t227u-kernel-bringup. The only kernel file changed was
  kernel/drivers/misc/mediatek/dvfsrc/dvfsrc-debug-v61.c.
  The closest MT6357 setting to 960 mV is 962.5 mV. The test
  raises the floor to VCORE gear 0 before setting SRAM above
  950 mV. It verifies gear and rail readback before the SRAM
  write, and releases the stricter floor only after confirming
  the lower SRAM value. The 75 mV minimum gap, 250 mV test
  maximum gap, 875 mV absolute VCORE ceiling and suspend
  interlock remain in effect. This is a runtime test.
- Reused #26 build command and
  /home/legit-su/t227u-public-repro-build with config SHA-256
  ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99.
  Checkpatch and the host harness passed. The harness verified
  both new values, rejection of unaligned and out-of-range
  values, floor transition ordering, failure to reach gear 0,
  rollback, and restoration of the previous floor. The
  203-entry CRC gate and all seven separate vendor import
  checks passed. Logs under /home/legit-su use
  t227u-20261122-sram962 with -build.log, -crc.log, -host.log,
  -imports.log and -package.log suffixes.
- Image SHA-256
  777ab907f0f19bf03e09acd4b373d7e4e445b69abc4927223e92b9fd3effdfea.
  E:\T227U-962.zip SHA-256
  af64dca138705fb1ae767490687980ad7b93ea308965e9afa2b019aa04f94ea2.
  ZIP integrity, embedded image, installer payload and the
  tablet copy at /sdcard/Download/T227U-962.zip passed checks.
  Boot and rail testing on #44 are pending.

## 2026-11-22 r9 release builds #45 through #47

- Build #45 used 56fd8fcfa72bd046946f52425ab984e420bcf337.
  It added 1.1/1.2 GHz GPU bins and a 975 mV SRAM ceiling.
  Build #46 used 2284ee125fde2f41afdb5ba5f29d7038823c4a54
  and set the absolute VCORE ceiling to 900 mV. Both passed
  link and the CRC gate. These are superseded by build #47.
- The release build #47 used source
  792bd0cbf0f8687dc7b1dd0efd2067a100482fba on
  codex/t227u-kernel-bringup. The three source commits contain
  the complete diff in the GPU OPP driver/header and DVFSRC
  debug driver. The SRAM test maximum is 1,000 mV and VCORE
  remains capped at 900 mV with the 75 mV measured headroom
  and 250 mV maximum test spread. The GPU starts capped at
  680 MHz, with the 1.1 and 1.2 GHz bins opt-in.
- All builds used the #26 command and established
  /home/legit-su/t227u-public-repro-build output with config
  ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99.
  The r9 kernel release is
  4.19.191-28847731-abT227USQSCEYE2. The #47 link showed the
  baseline section-mismatch and duplicate-export warnings.
- Checkpatch and host rail, GPU ceiling, and PLL harnesses
  passed. Verified all 18 Segment-3 table rows in the linked
  ELF. The CRC gate validated all 203 entries with zero
  remaining mismatches, and Wi-Fi, BT, connectivity, GPS
  and FM vendor module imports passed the independent scan.
  The #47 log prefix is /home/legit-su/t227u-20261122-r9-1v
  with -build.log, -crc.log, -host.log, -imports.log and
  -package.log suffixes.
- E:\T227U-R9.zip SHA-256
  484c67f2fc44bd851e49dd8b7d60b17edef5d0bf7328e9a45328f15fc0e071ae.
  Image SHA-256
  b3bf74955522e4581df03a08c5b7aa78ff8488295f9b0e14de9f6ea453f043e3.
  Packaging verified the embedded image, installer identity,
  a single Manager 33457 APK and every recovery payload mode.
  Release assets include KA 267, the identical standalone
  Manager APK, the trainer, and SHA256SUMS.txt. Build #47
  boot and the new extremes remain pending device validation.

### K-20261122-48-VCORE-REFRESH

- Packaged 2026-11-22 at 02:14 EST on
  `codex/t227u-kernel-bringup` at
  `1d6c98992c9a2b291866e6f352d303319d6d70b4`. Relative to
  build #47, the only source hunks are in
  `kernel/drivers/misc/mediatek/dvfsrc/dvfsrc-debug-v61.c`.
  The unified-zero hunk ranges are `-200,0 +201,55`,
  `-228,10 +283,7`, `-239,2 +290,0`, and `-242,0 +293,10`.
  The boot ramdisk is preserved by the existing r9 installer.
- With the elevated VSRAM floor active and gear 0 selected,
  a top VCORE write also refreshes the PMIC regulator if it
  still reports the previous voltage. The refresh holds gear 0,
  checks both rail gaps, and verifies the live readback. The
  temporary gear request and regulator consumer are released,
  and failure rolls back the firmware slot.
- Used the established `/home/legit-su/t227u-public-repro-build`
  output and config
  `ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99`.

  ```sh
  export PATH=/home/legit-su/kernel_src.oc.tar/toolchain_611/bin:$PATH
  make -C kernel O=/home/legit-su/t227u-public-repro-build ARCH=arm64 LLVM=1 LLVM_IAS=1 \
    CLANG_TRIPLE=aarch64-linux-gnu- CROSS_COMPILE=aarch64-linux-gnu- KCFLAGS=-w \
    CONFIG_SECTION_MISMATCH_WARN_ONLY=y KSU_VERSION_OVERRIDE=33355 \
    KSU_VERSION_TAG_OVERRIDE=legacy-susfs-manual@465490a2 -j8
  out=/home/legit-su/t227u-public-repro-build
  tools/t227u/vendor_crc_gate.sh apply "$out/vmlinux" "$out/arch/arm64/boot/Image.gz"
  ```

- Host checks passed for active-gear reapply, repeating the
  same requested voltage, failed apply and rollback. The CRC
  gate verified 203 exports, with zero mismatches after
  patching. The separate import scan passed for all seven
  Wi-Fi, Bluetooth, connectivity, GPS and FM modules. The
  linked OPP tables and ZIP contents passed. Logs use the
  `/home/legit-su/t227u-20261122-vcore-refresh` prefix with
  `-build.log`, `-crc.log`, `-host.log`, `-imports.log`,
  and `-package.log` suffixes.
- Local flashable `E:\T227U-VF.zip` SHA-256
  `80cbf8efcefcfd2cbd4242ea9f83a8aaab03fe1bba276287dce65cc89d694d7d`.
  Embedded image SHA-256
  `662e87e346c0c0001da512d59da0ac9b466d18dba488d06d5ba82de26561e70f`.
  The installer carries one Manager APK. Device status:
  **untested**.

### K-20261127-49-GPU-DVFS

- Packaged 2026-11-27 at 15:49 EST on codex/t227u-kernel-bringup,
  source 2d69989f9b2c043bf3dac367c23156d0d3b03d32. Relative to #48,
  all source hunks are in kernel/drivers/misc/mediatek/dvfsrc/dvfsrc-debug-v61.c.
  Unified-zero ranges follow:
      -111 +110,0
      -113 +112,2
      -116,2 +116
      -130 +129,2
      -208 +208
      -324,26 +323,0
      -363 +337
      -367 +340,0
      -380 +352,0
      -398 +369,0
      -401 +372
      -405 +376,2
      -409 +381,3
      -420,6 +393,0
      -427,3 +395
      -432 +398
      -440 +406,2
      -447 +414
      -450,11 +417,5
      -474 +435
      -721,2 +682,2

- Removed the persistent SRAM gear vote. The validated firmware
  slots reach 650 mV, so 1,000 mV SRAM uses a 350 mV maximum
  runtime spread. The active-gear refresh still uses a temporary
  vote. Elevated SRAM blocks suspend. KA 268 enforces 100 mV
  between programmed targets.
- Used the #48 build command and output
  /home/legit-su/t227u-public-repro-build, with config
  ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99.
  Checkpatch and the host tests passed, including ordered stock
  reset and recovery after a rail write error. All 203 vendor CRC
  exports verified after patching with zero mismatches. Seven
  independent vendor module import checks passed. Logs use
  /home/legit-su/t227u-20261127-dvfs-rails as their prefix.
- E:\T227U-DV.zip SHA-256
  275d9613514cde924f2fb100d895cc5ee15a794ba260c8a1e94ae62bbcd39de2.
  Embedded image SHA-256
  c6d4bc583cf2bee7ea046e546b33fa3bfc220496fe5d7e74a3704f9298b19e03.
  The installer carries one Manager APK. Ramdisk handling is
  inherited from the r9 installer. Device status is **untested**.

- Device result on 2026-11-27 is **booted**. KA 268 restored
  the requested 1,000 mV SRAM, 900 mV VCORE and 1,000 MHz
  ceiling. Screen-off idle reached gear 3 without a floor
  vote. Deep-suspend validation remains pending.

### K-20261127-50/51/52-GPU-RAIL-SUSPEND

- The work used codex/t227u-kernel-bringup and the established #48
  command, output and config hash
  ae63d8ec8ed72586802644719132ae95f303fbd3137518d9783012a50d39af99.
  Build #50 compiled. #51 replaced its sysfs return expressions with
  signed-error returns. #51 was packaged locally with ZIP SHA-256
  487261fcdeffa6340a4fed81cfd7fdb934c8efb11607c6f8915ed4104781da1b
  but superseded before device delivery.
- #51 source 5ba34b5fbaf80870a2a761847a9ad03e72cb28dc moves the
  GPU ceiling, VCORE and SRAM to stock in suspend preparation,
  then restores SRAM before VCORE and the ceiling on wake.
- #52 source b01d0d1c0954caf387a3813b4cd72ef5db7dcc9c was packaged
  at 16:18 EST. It raises the limits to 1,025/925 mV and requires
  gear 2 or higher above 1,000 mV SRAM to maintain a 350 mV maximum
  spread. Lowering SRAM back to 1,000 mV or less releases the gear
  vote. New VCORE settings above 900 mV require 100 mV headroom.

  Source paths and unified-zero hunk ranges through #51:

      kernel/drivers/gpu/mediatek/gpufreq/mt6765/mtk_gpufreq_core.c
        -25,0 +26
        -224,0 +226
        -275,0 +278,8
        -284,0 +295
        -366,6 +377,7
        -402,0 +415,23
        -1386 +1421
        -1426,0 +1462
      kernel/drivers/misc/mediatek/dvfsrc/dvfsrc-debug-v61.c
        -17,0 +18
        -117,0 +119,5
        -164 +170
        -208 +214
        -256,2 +262
        -259,2 +264,2
        -264,4 +268,0
        -274 +274,0
        -277 +277
        -279,4 +279,2
        -295 +293
        -303 +301,24
        -304,0 +326
        -347,2 +369
        -350,2 +371,2
        -354,4 +374,0
        -362 +378,0
        -380 +396
        -422,0 +439,16
        -423,0 +456
        -429,0 +463,113
        -441,0 +588,10
        -444,0 +601
        -449,0 +607
        -682 +840
      kernel/drivers/misc/mediatek/dvfsrc/dvfsrc-debug.c
        -277,3 +277,6
        -301 +304
        -302,0 +306,2
      kernel/drivers/misc/mediatek/dvfsrc/dvfsrc-debug.h
        -35,0 +36,4
        -59,0 +64,2
      kernel/include/linux/soc/mediatek/mtk_dvfsrc.h
        -23,0 +24,9

  Additional source hunks for #52:

      kernel/drivers/misc/mediatek/dvfsrc/dvfsrc-debug-v61.c
        -105 +105,2
        -111 +112
        -112,0 +114
        -114,0 +117,2
        -117,0 +122
        -134 +139,2
        -202,0 +209,3
        -204 +213
        -359 +368
        -362,0 +372
        -373 +383,2
        -397,3 +408,3
        -409,0 +421,19
        -414 +444
        -430 +460
        -432,0 +463,4
        -437,0 +472,5

- #52 passed checkpatch, host checks for rail order and failure
  recovery, including the high-rail guard and suspend restore.
  The CRC gate verified 203 exports with zero mismatches after
  patching. All seven vendor module import checks and the linked
  OPP table passed. Logs use /home/legit-su/t227u-20261127-rail-suspend.
- E:\T227U-PM.zip SHA-256
  a09912f8740382f4facfa136dc09baa393ccd6ffe587e69ef8eccceb05b12e15.
  Embedded image SHA-256
  845cceccba655b8b970b8113cb08d021341f634ff417d219e45318ff3ee063b7.
  r9 installer and ramdisk handling preserved. ZIP checks found one
  Manager APK. Device status: **untested**.

- Device result for #52 on 2026-11-27 is **booted**. The user
  canceled Apply on Boot. KA 270 removed one legacy GPU per-bin
  entry while retaining the 1,000 mV / 900 mV pair and the saved
  1,000 MHz ceiling. Live settings stayed at stock during this
  verification. Suspend and wake with an elevated profile are
  still pending on #52.

### K-20261127-53/54-REFLEX

- Build #54 packaged at 17:03 EST on codex/t227u-kernel-bringup,
  source 4cc8d5a2749ac5edf6e1639be9fee5bce74ce8a5. Build #53
  compiled and passed the CRC gate but was superseded when the host
  test found a rounding inversion in the Energy Model speed floor.
  Build #54 compares tied ratios using their remainders.

  Changed paths and unified-zero hunk ranges relative to #52:

      kernel/arch/arm64/configs/gta7lite_00_defconfig
        -45,0 +46
      kernel/drivers/cpufreq/Kconfig
        -211,0 +212,10
      kernel/kernel/sched/cpufreq_reflex.h
        -0,0 +1,175
      kernel/kernel/sched/cpufreq_schedutil.c
        -21,0 +22,20
        -28,0 +49,3
        -55,0 +79,3
        -69,0 +96,3
        -78,0 +108,56
        -196,0 +282,5
        -220,2 +310,3
        -233 +324
        -542,0 +634
        -546,0 +639
        -559 +652,2
        -603,0 +698
        -614,0 +710
        -626 +722
        -647,0 +744
        -712 +809
        -798 +895,15
        -800 +911,43
        -813 +966,2
        -814,0 +969
        -853 +1008,2
        -854,0 +1011
        -967 +1124
        -969,3 +1125,0
        -977,3 +1130,0
        -986,0 +1138,3
        -1009 +1163
        -1015 +1169
        -1017 +1171
        -1028,0 +1183,6
        -1033 +1193
        -1035 +1195
        -1037,0 +1198,2
        -1072 +1234,3
        -1073,0 +1238
        -1091,0 +1257
        -1147,0 +1314
        -1161,0 +1329,19
        -1196 +1382,2
      kernel/kernel/sched/pelt.c
        -62,0 +63,7
      kernel/kernel/sched/sched.h
        -2490,0 +2491,5
      kernel/kernel/sched/topology.c
        -341 +340,0
        -373 +372

- Ported Reflex CPUFreq governor v0.4.0 from firelzrd/reflex
  f0a6678e5ffa0a03040071008ff03ad7eff3170c onto the local
  schedutil/MediaTek SSPM path. Reflex is selectable. Schedutil
  remains the default. Reflex uses the registered Energy Model
  when its table covers the maximum OPP and uses the upstream
  cube-law fallback otherwise. It shares existing policy limits,
  uclamp handling, I/O wait boost and EAS compatibility.
- Used the established #48 command and
  /home/legit-su/t227u-public-repro-build output. The sole
  config delta is CONFIG_CPU_FREQ_GOV_REFLEX=y. The new SHA-256
  is 4085b2da0ef7e7f3a9426dab08bbf83cfb3eb4e4c279836a9ef3e5143ece328b.
- Checkpatch, targeted scheduler objects, host floor/demand checks,
  linked governor and registration checks, all 203 patched vendor
  CRCs and seven independent vendor module imports passed. Logs use
  /home/legit-su/t227u-20261127-reflex as the prefix.
- E:\T227U-RFX.zip SHA-256
  e09ac983b50ad2959795b90a4adc10b28bd17bacadabcd254b7c0a23b4c2e190.
  Embedded image SHA-256
  e49376caca08d9fe22429aca4a8e0360a87433dcf1ceb3ca76edce882041c992.
  One Manager APK and existing r9 ramdisk handling. Device
  status: **untested**.

## 2026-11-27 · SM-T227U SSPM CPU bounds #56

SM-T227U source 8e3022177. Build command and warnings are recorded in
`/home/legit-su/t227u-20261127-sspm-final.log`.

Build #55 was an intermediate compile checkpoint, logged at
`/home/legit-su/t227u-20261127-sspm-build.log`.

- The C65 mapping uses sixteen physical SSPM slots per cluster. It
  keeps the 900 and 400 MHz idle steps and 2501 and 1800 MHz boot
  ceilings. The opt-in caps are 2600 and 2300 MHz. The big cluster
  drops 2550 and the factory 1944 MHz step. The little cluster keeps
  all five OC steps and omits factory steps 1682, 1491, 1314, 1050
  and 542 MHz. C65T keeps the factory clock table.
- PPM and EEM continue to work with the sixteen factory reference
  rows. The governor and runtime controls use the compact hardware
  table. The floor and ceiling remain subject to translated PPM
  constraints and firmware residency telemetry leaves them intact.
- The host projection test checked both tables, opt-in limits,
  boot limits and thermal override of a conflicting floor. The
  config SHA-256 remained
  `4085b2da0ef7e7f3a9426dab08bbf83cfb3eb4e4c279836a9ef3e5143ece328b`.
- CRC verification passed for 203 vendor CRC overlays and seven independent module import checks.
- `E:/T227U-DVFS.zip` SHA-256 `c14e27f82ba2ad065b91549175c8b8ccac89af35686104d1ca5a454da753ca7e`. The recovery repack passed.
  AnyKernel payload checks preserved the DTB and single KernelSU
  Manager 33457. Companion KA build 273 is `E:/KA-CPU.apk`, source
  `e547e0a`. Runtime validation of both governor bounds and peak
  clocks is pending a flash.

## 2026-11-27 · SM-T227U AP-controlled CPU DVFS #58

- Source `a5b9dc48b`. Build #57 was the AP-path compile checkpoint.
  Logs are `/home/legit-su/t227u-20261127-ap-dvfs-build.log`
  and `/home/legit-su/t227u-20261127-ap-dvfs-final.log` respectively.
- SSPM on #56 acknowledged the requested rows while physical clock
  readings disagreed. #58 uses the vendor AP CPU transition path for
  both governors and checks regulator errors and actual PLL lock
  before lowering voltage. The OPPs, factory/EEM references, PPM
  envelope, boot ceilings, and KA interfaces carry forward.
- Host checks verified governor calls to the AP path, 16-slot bounds,
  and valid divider-one DDS values for both peaks. All 203 CRC
  overlays and independent imports from seven vendor modules passed.
- `E:/T227U-AP.zip` SHA-256
  `7d252107ce10985ec45bfeab2f205a4f9333dc0fc7aea107b6f6adcbc8a70aaa`.
  The ZIP retains the previous DTB and verified Manager 33457.
  Boot, physical peaks and suspend/resume await tablet testing.

## 2026-11-27 · T227U SSPM feedback-only correction

The original diagnosis on #54 was the four-bit SSPM log base wrapping
full PPM indexes 17 and 20 into 1 and 4, which changed the Linux minima
to 2550 and 1900 MHz. #56 combined a feedback fix with a firmware row
reorder and EEM remap. Live PLL and PMU tests failed to verify the peaks
for those rows. #58 tried direct AP control with the compact tables. The
user reported the peaks remained unavailable and requested source-only
review focused on the SSPM change.

The working comparison point is #54 (`040e38529`). Restore its CPU
tables, original SSPM initialization and WFI request behavior, EEM
order, and Reflex path together. Keep the KernelSU source-tracking fix.
Only change AP ownership of the full-width PPM limits and the two KA
floor/ceiling requests. The legacy 2550 MHz entry participates in the
original index layout for this comparison. Do not use a successful
host build as evidence of physical peak attainment.

### Build #60 verification

- T227U source commit `bc5a6454c` on `codex/t227u-kernel-bringup`.
  Its build used the existing output
  `/home/legit-su/t227u-public-repro-build`, Clang 11.0.1, and config
  SHA-256 `4085b2da0ef7e7f3a9426dab08bbf83cfb3eb4e4c279836a9ef3e5143ece328b`.
  Build #59 was the intermediate feedback compile before synchronizing
  the CPUFreq user policy. Its log is
  `/home/legit-su/t227u-20261127-feedback-build.log`. The final log is
  `/home/legit-su/t227u-20261127-feedback-final.log`.
- Change scope relative to #54 is `mtk_cpufreq_main.c` for full-width
  PPM limits and policy verification, `mtk_cpufreq_hybrid.c` for the
  feedback guard, `mtk_cpufreq_interface.c` for the two KA controls
  and user policy synchronization, and `mtk_cpufreq_platform.h`
  for the helper prototype. The exact #54 PVT data, WFI request
  function, OPP order, EEM data path, and Reflex dispatch were compared
  to the baseline.
- The native host harness compiled the actual bound arbitration and
  proc-to-CPUFreq helper functions. It checked 17/20 preservation,
  stock boot limits, 2600/2300 opt-in replacing stale stock limits,
  and a thermal cap winning over a conflicting request. The linked
  object call-path audit verified the regular KA, CPUFreq, governor
  and SSPM entry points. Harness and relocations are under
  `/home/legit-su/t227u-reflex-audit` in
  `test-feedback-bounds.py` and `feedback-call-path.log`.
- All 203 vendor CRC checks and seven independent stock module import
  checks passed. The AnyKernel ZIP integrity and host boot repack with
  the existing DTB passed. KA 273 remains the matching app.
- `E:/T227U-PPM.zip` SHA-256
  `6d62bdd53ab76a428ba9c0bb32f150ee2de7b9064fc33be31b1d810191ec6c1d`.
  Embedded image SHA-256
  `042b95af4f90f7b66b1932cb00a091c26389f1b4326e9905eb6c3f95f468283c`.
  Live testing verified boot, corrected policy floors, and thermal
  arbitration. The 2600/2300 MHz physical peaks remain unverified:
  PLL and PMU readings were below both peaks even with full PPM limits.
  The race and post-race soak measurements are in `RUNTIME_TEST_LOG.md`.

## 2026-11-28 · SM-T227U installer correction for build #60

- Ported the SM-T225 installer correction at `c83c1ee99`.
  The shared helper detects active Magisk init before restoration.
  Stock init with a stale marker keeps its init and unrelated
  overlays. Active Magisk restores a verified raw, compressed,
  or symlink backup, or a stock boot archive matching the
  recorded SHA-1. The updater also handles a USB ZIP path with
  spaces. Runtime cleanup requires actual Magisk files and
  follows a successful boot write.
- Host recovery cases for stock, stale marker, compressed, raw,
  symlink, and matching stock backup passed. Bad external hash
  and missing active backup aborted before boot or vendor writes.
  Updater tests reproduced the spaced USB directory reported by
  the T225 tester and checked normal sideload handling. QA is under
  `/home/legit-su/t225-build-audit/init-fix.BsyWRl`.
- `E:/T227-FIX.zip` SHA-256
  `db9bac647a933d6fd7c7d7440e6706d41735af1229dbba69b4e3eb125288065c`.
  The pinned `E:/T227U-PPM.zip` kernel, DTB and one Manager APK
  were copied byte-for-byte. Its originally CRC-verified Image.gz
  SHA-256 stays
  `042b95af4f90f7b66b1932cb00a091c26389f1b4326e9905eb6c3f95f468283c`.
  The current WSL output image differs and was not substituted.
  There was no kernel rebuild or app change.
- Future packages must ship the tracked `tools/restore-magisk.sh`
  helper. This installer revision has passed host recovery QA
  and has not been flashed on a tablet.

## 2026-11-28 · GrabBag T227U upgrade flash and T225 installer comparison

- Recovery flashed `GrabBag-T227U.zip` for build #60 from Downloads.
  Its SHA-256 matches `T227-FIX.zip` above. Recovery unpacked the
  existing ramdisk, detected the prior RamPlus patch, repacked and
  installed the image, and returned updater `RC=0` and TWRP status 0.
  Local evidence is in `t227u-reflash-20261128-210637/recovery.log`
  in the Windows workspace. Android then reported boot completed on
  `4.19.191-28847731-abT227USQSCEYE2 #60` with Wi-Fi connected.
- The release ZIPs share identical `update-binary`, `ak3-core.sh`,
  BusyBox, MagiskBoot, Magisk restoration helper, DTB and Manager APK.
  The T225 script checks the exact model before `dump_boot`, strips
  one additional legacy init file, aborts on tuning-hook cleanup
  failure, and scans all active zram entries for RamPlus. The T227U
  RamPlus path targets stock automatic zram0.
- The reported T225 failure reached the shared cpio extractor and
  stopped at `cpio: .: File exists`, before Magisk handling, RamPlus
  edits or boot writes. Cross-device reproduction and the installer
  correction are recorded below.

### Installer pin for the T227U release ZIP

- Both tablets reported TWRP `3.7.1_12-1-a28a9f38`. The extracted
  T227U recovery Toybox `0.8.4-android` returned
  `cpio: .: File exists` and status 1 for both valid ramdisks.
  T227U Android Toybox `0.8.9-android` extracted both. AnyKernel
  can pick either system or recovery tools after importing the
  mounted ROM's PATH. The original logs lack the resolved path.
- Ported the T225 `anykernel/anykernel.sh` change from `88fe83dee`
  to call bundled BusyBox for ramdisk extraction and creation.
  `GrabBag-T227U.zip` SHA-256 is
  `f92a85434090399ac1030186c4541c0990f8dd91d5416bc018d12ea8506e9862`.
  Every payload except the installer script is byte-identical
  to the prior release. The CRC gate passed all 203 exports and
  the packaged Image.gz matched the verified build #60.
- The replay used the actual captured T227U ramdisk with Toybox
  first on PATH, verified byte-identical ramdisk file contents after
  repack and attempted the simulated boot write. It also passed the
  stock, stale Magisk marker, compressed/raw/symlink/external restore
  and invalid/missing backup checks. The T225 retry was reported
  working on hardware. T227U validation of the new installer remains
  a simulated flash, using the kernel already booted on the tablet.
  QA is under `/home/legit-su/grabbag-cpio-release.FqhbCJ`.

## 2026-11-29 · SM-T227U SSPM slot alignment test build #61

- Built on `codex/t227u-kernel-bringup` using
  `/home/legit-su/t227u-public-repro-build`, Android Clang 11.0.1
  and the unchanged config SHA-256
  `4085b2da0ef7e7f3a9426dab08bbf83cfb3eb4e4c279836a9ef3e5143ece328b`.
  Log is `/home/legit-su/t227u-20261129-sspm-b61-build.log`.
- The MT6765 C65 projection puts the proposed 2600/2300 MHz opt-in
  peaks in slot 0, the 2501/1800 MHz boot ceilings in slot 1,
  and the original firmware rows 2–15 in their original slots.
  It displaces the original stock row 1 and leaves the intermediate
  software-only OC rows out of this test. The map feeds the CPUFreq
  table and the PVT payload. PPM translates its stock reference
  table to actual slot frequencies, and the EEM stock calibration
  remains mapped by its original source rows.
- The user requires real peak measurements with both governors and
  wants to avoid another mismatch between reported states and PLLs.
  The test should check the slot-15 idle floors, intermediate slots,
  slot 0 under a pinned workload with both native PLL and PMU reads,
  and a temporary PPM cap followed by restored peak availability.
  Legitimate thermal and power limits still take precedence.
- The host harness compiled the real slot projection and verified
  both bounds, boot/default ceilings, caps versus an opt-in floor,
  and the identity map for C65T. Linked calls and the 203-entry
  vendor CRC gate and seven separate module import checks passed.
  Boot-image repack preserved the candidate kernel, released DTB,
  and current tablet ramdisk by byte comparison. The ZIP uses the
  release's pinned BusyBox installer and single Manager.
- Artifact `E:/T227-61.zip` and
  `/sdcard/Download/T227-61.zip` matched SHA-256
  `ecf79896cf9da5e02cf963ef2c353e0739816b1fb94550c59fc762e3be1ae1fc`.
  Image.gz SHA-256 is
  `14ff7fd2d3841d6359caccf695a50768ae3acef9628be93c4bb04db45b83792c`.
  QA lives under `/home/legit-su/t227u-sspm61-qa.rpqtnM`.
  The live flash passed. Reported and measured idle and intermediate
  steps aligned, and PPM arbitration passed. Physical peak validation
  failed. See the `RUNTIME_TEST_LOG.md` 2026-11-29 results.

### Build #61 release decision

The user reported a successful game test and authorized publication.
Use the already flashed ZIP and source `e4e4fc3d0` for the model-specific
`grabbag-t227u-build61` prerelease. Publish the downclock and PPM fix
with the known gap between reported and measured OC peaks. The release
uses the tested artifact without a rebuild.

## 2026-11-29 · T227U Reflex local-idle test build #62

- The user asked to verify the suspected idle-core floor before
  changing Reflex. On #61 the live kprobe captured idle CPU 2
  with zero scheduler utilization and zero sampled demand adding
  a 2600 MHz floor, followed 52 microseconds later by a 2600 MHz
  cluster request. The default-weight trace contains 14 instances
  of a 2600 MHz floor with zero input util. Both probe events were
  removed and the user's weight 25 was restored. Evidence is
  `reflex-local-idle-probe-20261129-212010.log` in the Windows workspace.
- `sugov_reflex_util()` in `kernel/kernel/sched/cpufreq_schedutil.c`
  now applies the existing `idle_cpu()` check to local and remote
  CPUs. Idle calls retain the baseline utilization and any floor
  already accumulated from other CPUs. Runnable Reflex, schedutil
  and governor timing and weight defaults keep their prior path.
- Tested the actual old and new functions in a host harness using
  local and remote idle and runnable states, baseline I/O boost,
  a utilization clamp, and schedutil. Linked ARM64 shows the idle
  check before the demand and floor calculations.
  Harness is under `/home/legit-su/t227u-reflex-unit.e6L5jD`.
- Built on `codex/t227u-kernel-bringup` with Android Clang 11.0.1,
  existing output `/home/legit-su/t227u-public-repro-build` and
  config SHA-256
  `4085b2da0ef7e7f3a9426dab08bbf83cfb3eb4e4c279836a9ef3e5143ece328b`.
  Log is `/home/legit-su/t227u-20261129-reflex-idle-b62-build.log`.
  The 203-symbol vendor CRC gate, seven module import checks
  and a captured-ramdisk boot image repack passed.
- Test ZIP `E:/T227-62.zip`, SHA-256
  `9cdfdddc637dc95b8553ac0bc5b44514a8f36bb48947bfc75e72576f41d194a0`.
  Image SHA-256
  `416f6a39b2367444284ac4a6a9fea9e8108fa2d2404351a8649587e77cd569c7`.
  QA is under `/home/legit-su/t227u-reflex62-qa.Q4dFjV`. Live #62
  idle trace, eligible wakeup boost, and game testing are pending.

## 2026-12-01 · T227U #64 VCORE settling test

- Source 12c91c6f0 on codex/t227u-kernel-bringup. Fixes the traced
  false EIO when an active-gear VCORE readback is one 6.25 mV step
  away immediately after a regulator write. A bounded poll still
  requires the exact readback. See the runtime log for the trace
  and host regression.
- Incremental Android Clang 11.0.1 build in the existing output
  /home/legit-su/t227u-public-repro-build, preserved config
  SHA-256 4085b2da0ef7e7f3a9426dab08bbf83cfb3eb4e4c279836a9ef3e5143ece328b.
  Build log /home/legit-su/t227u-20261201-vcore-settle-build.log.
  The CRC gate applied and verified all 203 overrides. Pre-patch
  advisory entries matched #62. Independent imports passed for
  all seven connectivity and FM modules. ZIP test passed and kept
  the #62 installer logic, DTB, bundled BusyBox and single manager
  APK. Only the kernel image and installer display label changed.
- Local test ZIP E:/T227-64.zip, SHA-256
  9604af6a8d1766687670671fd68c201d5294209808cc3cd1e2a09cb65e921bd7.
  Image.gz SHA-256
  338f367f47d1910c2874d5038ac9b6c09c108b095b8a3384074ad24fdc22ac96.
  Host QA /home/legit-su/t227u-vcore-settle-qa.kvN6bx.
  Hardware validation pending on this test candidate.

#64 live rail test passed on T227U. The KA sysfs sequence completed
40 apply/reset cycles with no retries. Three gear-0 resets encountered
the old one-step transient and successfully waited for exact readback.
Suspend/resume and KA UI persistence are still unverified for this
candidate. See the 2026-12-01 runtime log for the physical trace.

## 2026-12-26 · T227U LZ4 v1.12.0 test build #66

- The user requested an upgrade to upstream LZ4 v1.12.0 for ZRAM.
  Source commit `8ca1c90400ed4c13eb0313fb23830f726c022757` on
  `codex/t227u-kernel-bringup` pins upstream
  `36f36d0f3e59668936da3d2b3a48e85cd1613062`. Use
  `git show --format= --unified=0 8ca1c9040` for exact file and line changes.
- `kernel/lib/lz4/v1.12.0/` includes the upstream raw-block C library,
  header and license. The library and header use kernel types and limits
  under `__KERNEL__`. `lz4_v112_kernel.h` adapts memory operations,
  inlining and visibility. The runtime wrappers in `lz4_compress.c`
  and `lz4_decompress.c` preserve existing caller signatures and buffers.
  The early boot inclusion in `decompress_unlz4.c` points to the original
  decoder in `lz4_decompress_boot.c`. LZ4HC remains on the existing source.
- The ZRAM callbacks still use a per-CPU caller-owned workspace, initialized
  before I/O, with a copy of the immutable dictionary state per write.
  Decode still checks for a full page and requires no allocation or stream
  acquisition. Crypto LZ4, IncFS, SquashFS and runtime initramfs keep the
  existing bounded decoder calls. F2FS keeps its output capacity and raw
  block format. EROFS uses the new `(inlen >> 8) + 65` overlap margin
  before choosing its existing scratch copy fallback.
- Initial direct compilation exposed the Linux `noinline` macro collision,
  unavailable userspace limits under Kbuild and the extra acceleration
  argument on the upstream bounded compressor. The final wrappers compiled
  with the existing ARM64 Kbuild flags and warnings enabled. Initial #65
  was withdrawn after checking the EROFS overlap caller. #66 includes its
  margin correction and the updated in-place partial decoder fixture.
- Build used Android Clang 11.0.1 and existing output
  `/home/legit-su/t227u-public-repro-build`, preserving .config SHA-256
  `4085b2da0ef7e7f3a9426dab08bbf83cfb3eb4e4c279836a9ef3e5143ece328b`.
  Exact command, inputs and logs are in
  `/home/legit-su/t227u-lz4-v112-qa/` in `build.log`,
  `roundtrip-final.log`, `crc-final.log`, `imports-final.log` and
  `package-final.log`.
- ARM64 round trips passed in all four old/new encoder and decoder
  combinations. Each used 1,024 plain pages including partial and eligible
  in-place reads, plus 192 dictionary-backed pages with 16 and 64 KiB
  dictionaries. An ARM64 userspace fixture linked against the real ZRAM
  backend and codec objects passed full-page round trips and truncated block
  rejection on the T227U. That fixture substitutes host memory allocation
  for the kernel allocator. Kernel scheduling and swap are outside the fixture.
- All 14 LZ4 export CRCs stayed identical. T227U vendor gate applied and
  verified 203 CRCs. All kernel and peer imports from the seven live
  connectivity and FM modules matched. Captured boot repack preserved the
  ramdisk and bundled DTB byte for byte. ZIP integrity and pinned BusyBox
  installer checks passed. The #64 ZIP supplied the installer and Manager.
- Local flash candidate `E:/T227-66.zip`, SHA-256
  `94ccef641cf1dcbd138e3c5aedaa07990a0045c356fe4591276fbf845dbe5b71`.
  Image.gz SHA-256
  `30d420f3fabbafb43f898f7494cc8378a45a28bcbcf4236f35fd00fd42584248`.
  Boot and in-kernel ZRAM runtime verification are pending. The T225 port
  follows T227U validation using the separate T225 build and CRC gate.
- Additional linked-code coverage in `stream-check.log` passed bounded
  destination compression, separated streaming decode, contiguous fast
  streaming decode and the legacy prefix entry point. Native userspace
  timings are recorded in the runtime log and are exploratory.

Build #66 booted and passed in-kernel ZRAM block round trips with both
dictionary settings. Seven vendor modules loaded and Wi-Fi associated.
See the latest runtime log for swap counters and the historical FPSGO
warning. Matched workload performance measurements are pending.

## 2026-12-26 · SM-T227U build #66 release rebuild

- User approved the #66 in-kernel compression benchmark and requested
  releases for all available device targets. Merged the upstream T220
  target from PR #2 in `ab8d7dbf8`. The only pre-existing kernel
  paths touched by that merge are the MediaTek DTB list and
  `scripts/setlocalversion`. The T227U release string was preserved.
- Ran complete Kbuild kernel and module targets and forcibly relinked
  with the #66 build number and timestamp in the existing output and
  configuration. Clang 11.0.1 and the config SHA-256 ending `328b`
  remained in use. Command and logs are in
  `/home/legit-su/grabbag-lz4-release-qa/`.
- The rebuilt kernel passed the 203-entry vendor CRC gate and the
  separate live module import check. Its decompressed `Image.gz` payload
  was byte-identical to the hardware-tested #66 payload, with SHA-256
  `27c8c86543b4851dc6688609c7ac34101b4d104c0b82e8cc1aa5682ce9147202`.
  Release `grabbag-t227u-build66` uses the exact earlier `T227-66.zip`,
  including its validated installer and bundled Manager 33457.

## 2026-12-26 · SM-T220 Wi-Fi LZ4 v1.12.0 build #1

- The user requested builds and GitHub releases for all supported
  devices after validating LZ4 on the T227U. PR #2 adds the T220
  (`gta7litewifi`) configuration, vendor gate and AnyKernel installer.
  It was merged on `codex/t227u-kernel-bringup` in `ab8d7dbf8`.
  Its LZ4 codec changes are in `8ca1c9040`.
- Built via `tools/t220/build_t220.sh` with Android Clang 11.0.1,
  `JOBS=5`, separate output `/home/legit-su/t220-public-repro-build`,
  and `configs/t220-r9.config`. Final config SHA-256
  `7ee9df84caa1f32574c097bb01b659677453b76264410ffbbd99085e39804457`.
  The kernel release is `4.19.191-28847731-abT220XXSAEYE4`.
  KernelSU, SUSFS and Reflex are enabled. Cellular modem symbols
  checked by the T220 CI are disabled.
- The 203-entry CRC gate passed. The T220-specific map verified all
  474 stock kernel imports, with zero missing and zero mismatched
  entries. All 14 LZ4 export CRCs match the baseline. ARM64 compatibility
  passed for old and new blocks, including 16 and 64 KiB dictionaries.
- The release ZIP uses the T220 installer and existing pinned AnyKernel
  tools, with one Manager 33457. Only its kernel image and installer
  script differ from the packaging base, and the DTB is omitted so
  recovery keeps the boot image's DTB. The packaging script initially
  expected a 30 MiB kernel. It now verifies the ARM64 Image marker and
  compares the full gate output.
- File-backed recovery replay tested stock, captured, and Magisk
  ramdisks with the compiled T220 DTB as a fixture. The installer
  preserved that DTB byte for byte and dispatched both cpio operations
  to its bundled path. The T225 and T227U codenames were rejected
  before boot and vendor file changes. The physical T220 has yet to
  flash this build. Logs are in
  `/home/legit-su/grabbag-lz4-release-qa/`.
- `E:/T220-1.zip` SHA-256
  `2df008abcbcdb24bd7c92f6a0cd631af4589a48a454af6c59333607ed3c2d151`.
  Image.gz SHA-256
  `d2bfb05771bcf5bac816089328884b2b0feb453d9dacf9e3f99b5752cff94dd8`.
  Release tag `grabbag-t220-build1`.

## 2026-12-26 · T227U #70 LZ4 dictionary sampling test

- User requested avoiding a dictionary-table copy per ZRAM page and
  measuring the case where the dictionary has zero coverage. Source
  `b3089bb6a0f28af5e12b2f1ff493585faf752858` on
  `codex/t227u-kernel-bringup` changes three files. Use
  `git show --format= --unified=0 b3089bb6a` for exact lines.
- `backend_lz4.c` zeroes the per-CPU workspace when it is allocated
  and uses the new independent block entry point from `linux/lz4.h`.
  `lz4_compress.c` samples 32 evenly spaced source positions on 4 KiB
  pages and checks exact 4-byte matches in the prepared dictionary.
  A miss uses the ordinary compressor. A hit shares the read-only
  table via the upstream attached context path. The existing streaming
  entry point and its threshold remain available to other callers.
- The existing ZRAM per-CPU borrow serializes access to each working
  context. The device owns dictionary state for its initialized
  lifetime. The change adds no I/O allocations or locks. Pages keep
  independent LZ4 blocks and the same decoder. Sparse matches can be
  missed, which may reduce compression ratio.
- The first shared-table build hit an upstream `KB` macro spelling
  mismatch. It was corrected. Benchmarked the shared table alone,
  then added exact-match sampling to cut lookup work on misses.
  The ARM64 backend harness verified every page after 16,384 timed
  writes, crossing the upstream workspace offset reset threshold.
  The prepared dictionary stream was byte-identical after reuse.
  Legacy roundtrip tests passed all 1,024 plain and 192 dictionary pages.
- Built with Android Clang 11.0.1 in the existing
  `/home/legit-su/t227u-public-repro-build`. Config SHA-256 remained
  `4085b2da0ef7e7f3a9426dab08bbf83cfb3eb4e4c279836a9ef3e5143ece328b`.
  All 14 existing LZ4 export CRCs matched and the new entry point linked.
  The 203-entry vendor gate and all seven connectivity/FM module
  import checks passed. Repack preserved the captured ramdisk and
  released DTB. ZIP integrity, pinned BusyBox and single Manager passed.
- Local test candidate `E:/T227-70.zip`, SHA-256
  `0d2e6723b9592281d760598b827f32b289ef749e3a76d4f07596ac5ebbdece72`.
  Image.gz SHA-256
  `05c22ae8db15b0d09dbd837d14edd374adef0d5186e1ae59673a202cb329527d`.
  Logs are under `/home/legit-su/t227u-lz4-dict-nocopy-qa/`.
  Device flash and in-kernel zero-coverage comparison are pending.

Build #70 booted on T227U and passed both in-kernel zero-coverage
benchmark runs. After KA restored the baseline setup, dictionary-on
writes improved from 66.4 to 89.7 MiB per CPU second versus #66.
Plain writes, reads and stored sizes matched closely or exactly.
See the runtime log for the two runs and their limits.

The identical covered-corpus test measured 11,584,397 compressed bytes
on #70 versus 11,519,261 on #66, a 0.57% increase. All readbacks and I/O
checks passed. See the runtime log for exact allocated size and timing
limitations.

## 2026-12-26 · GrabBag #70 dictionary update for SM-T227U, SM-T225 and SM-T220

The user requested the same implementation with three build targets
and a 16 KiB trainer default. The T227U and T220 builds use
`5609a8f5f1bcc502774038a8be481c3aaa5b6282` on
`codex/t227u-kernel-bringup`, containing codec diff `b3089bb6a`;
the T225 branch uses the identical diff as
`c92a0c402c4f18b5509ff309ee31a832741fc98a`. The three changed files
matched byte-for-byte across the targets. The existing trainer and KA
both still default to 16 KiB. See the #70 source entry above for the
code rationale and exact diff, and the runtime log for held-out results.

- Full kernel and module targets used Android Clang 11.0.1 (r383902)
  and the existing `/home/legit-su/<model>-public-repro-build` dirs.
  T227U and T225 retained config SHA-256
  `4085b2da0ef7e7f3a9426dab08bbf83cfb3eb4e4c279836a9ef3e5143ece328b`.
  T220 retained
  `7ee9df84caa1f32574c097bb01b659677453b76264410ffbbd99085e39804457`.
- All three passed 1,024 plain and 192 dictionary roundtrips per
  old/new codec pairing and preserved the 14 existing LZ4 export CRCs.
  The new dictionary entry point exported `0x3890ccde`. The compiled
  ZRAM backend harness exercised no dictionary, zero coverage and
  covered input. Each build matched the #70 payload and raw page totals,
  preserved the prepared dictionary byte-for-byte, and passed readback
  after 16,384 timed compression calls in each mode.
- **SM-T227U #70**. Base `4.19.191-28847731-abT227USQSCEYE2`.
  The full build relinked with the original #70 metadata and produced
  the same raw image bytes after the 203-export gate. Import checks
  passed for all seven real connectivity/FM vendor modules. Release uses
  the exact booted and benchmarked `E:/T227-70.zip`.
  ZIP SHA-256 `0d2e6723b9592281d760598b827f32b289ef749e3a76d4f07596ac5ebbdece72`.
  Image.gz SHA-256 `05c22ae8db15b0d09dbd837d14edd374adef0d5186e1ae59673a202cb329527d`.
- **SM-T225 #6**. Base `4.19.191-28847731-abT225XXSBEYE4`.
  All 481 kernel and 42 peer exports passed the model gate. The native
  `__check_object_size` CRC was `0x88db9f48`. The previous ZIP supplied
  the installer and DTB. The T225 branch ledger has the replay details.
  `E:/T225-6.zip` SHA-256 `5d9c7f9aff7b200822503ca3a5e26f144dc05425db55601d5d80f00af260ea52`.
  Image.gz SHA-256 `c999795678b078f1eb97b8ed598d789f30770821e4bc659aac67c7e647e36ec5`.
- **SM-T220 #2**. Base `4.19.191-28847731-abT220XXSAEYE4`.
  The 203 overrides applied, and all 474 stock kernel imports matched.
  The previous T220 ZIP supplied the installer, which preserves the
  existing DTB. `E:/T220-2.zip` SHA-256
  `a803c1fb87f24344bf572243dd0bac1326e1f2b9ee00f7c346bfd709bd006713`.
  Image.gz SHA-256 `42b7d8f65ad946f4473300644e927ad0f16ba007ed075f0e8d681a4306296aae`.
- New ZIPs differed from their predecessors only in compressed image and
  display label. Both passed stock and captured/compressed ramdisk replay
  using pinned BusyBox in the presence of a competing cpio. Preserved init,
  DTB routing, RamPlus behavior and one Manager 33457 APK were checked.
  Wrong-model replays aborted before writes.
- Raw logs, release notes and checksum manifests are in
  `/home/legit-su/grabbag-dict70-release-qa/`. T225 and T220 remain test
  candidates pending device boot, connectivity and live ZRAM readback.

Publish the rollout as one GitHub prerelease under `grabbag-22x-20261226`
with the three model ZIPs and one checksum manifest. This replaces
the three per-model release entries and tags originally created for
this rollout. The ZIP bytes and build source commits are unchanged.
