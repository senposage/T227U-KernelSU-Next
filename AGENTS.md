# grabbag project rules

- Document every code change in Markdown in the same work session. Record
  the files or symbols changed, the rationale, the relevant user expectation,
  and the commit that contains the exact diff. Record changes in direction
  and failed attempts so they stay visible during a handoff.
- Put kernel build records in `docs/BUILD_LEDGER.md` and device measurements
  in `docs/RUNTIME_TEST_LOG.md`. Each build entry records the source commit,
  branch, configuration and output directory, build number, artifact hash,
  and verification status. Link raw logs when available.
- Write an active handoff before pausing work. At the start of resumed work
  or after context compaction, read the latest ledger and active handoff,
  then verify the current branch and worktree status before editing.
- Distinguish source conclusions, host checks, and live hardware results.
  Record unresolved questions and the next falsifiable test.
- Use `main` as the ongoing integration branch. Start new work from it.
  Check the release ledger for the exact source revision of each model.

- Keep the known working build directories and configs unless a change is
  needed and documented. Use the model-specific vendor CRC gate before
  packaging a flashable kernel. Use the device's hardware measurements as
  evidence for clocks and rail voltages.
- Keep T225 and T227U packaging model-specific and keep Kernel Adiutor's
  grabbag changes separate from Suez. Put local test packages on E: and
  record the exact artifacts presented for testing.
- AnyKernel's recovery setup may replace its prepended tool PATH with the
  mounted ROM's `init.environ.rc` PATH. Pin ramdisk unpack and repack to
  `"$BIN/busybox" cpio` and keep MagiskBoot pinned to its bundled path.
  Test both clean installs and reflashes with the ROM/recovery cpio first
  on PATH. Include a repacked ramdisk with a normal `.` directory entry.
  TWRP Toybox 0.8.4 returns EEXIST on that entry, even on a fresh directory.
- Validate every code change through its normal entry point. Trace and test
  the changed function and affected callers, callees, and competing writers.
  Record the actual checks and evidence in Markdown.
- Validate hardware-dependent changes on the target device. For a CPU OPP
  change, request the bin through the governor or KA, let the policy settle
  under load, and compare the requested bin, effective CPUFreq and PPM limits,
  and physical PLL or hardware cycle count. Check whether vendor firmware,
  PPM, thermal policy, or hotplug overwrites the request as relevant. Source,
  compile, and test-harness checks cannot establish a physical clock. Label
  a build awaiting such testing as a test candidate.

- Publish one GitHub release with one `grabbag-22x-*` tag for each
  GrabBag 22X rollout. Attach the model-specific ZIPs to that release.
  Record each model’s exact source commit in the notes and ledger.
