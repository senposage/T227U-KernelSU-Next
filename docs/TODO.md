# T227U follow-up work

## Next kernel and Kernel Adiutor pass

- Add opt-in per-app CPU and GPU OC profiles to Kernel Adiutor. Select a
  target package, apply its profile when it becomes the active app, and
  restore the user's previous settings when the app leaves the foreground.
  Keep this independent of the existing per-app render scale.
- Reuse the existing CPU policy, OC ceilings and GPU rail controls.
  Expose only controls supported by the running kernel. Trace the actual
  transitions and change the kernel interface only where that trace shows
  a gap. Keep PPM, thermal and regulator limits authoritative.
- Verify launch, switching between configured apps, exit to the launcher,
  screen off and resume, and service restart or a rejected write. Check
  requested settings against CPUFreq/PPM limits and actual clocks and
  rails. Confirm restoration and preserve manual tuning and Apply on Boot.

## CPU DVFS

- Verify the new C65 CPU tables on both submodels. Exercise each minimum
  and maximum under both governors, confirm the bounds through a PPM update,
  and compare the PLL readback at idle and under sustained load.

## Shelved: reusable CPU OC test bin

The user wants to set the test frequency in MHz for each cluster and
find the hardware ceiling without recompiling for each step. Keep this
parked until the user resumes it.

### Findings

- On C65, the existing 16-slot SSPM mapping already has a suitable test
  row. Slot 0 is the OC peak, slot 1 is the factory ceiling, and slots
  2–15 retain their factory mapping. The kernel projects the same source
  OPPs into its runtime CPUFreq table.
- The AP fills the frequency table at `cpuhvfs_pre_module_init()` and
  sends `IPI_DVFS_INIT_PTBL`. The supported runtime paths change requested
  indexes, limits, and voltage. There is no verified live frequency-table
  reload or acknowledgement on the MT6765 firmware. Its CPU turbo hooks
  are stubs. A CSRAM readback could confirm an AP store while firmware
  still uses previously loaded data.
- The packed frequency field is in whole MHz. The common clock driver's
  3.8 GHz PLL setting supplies no silicon stability limit. The current
  top bins request the existing 1.12 V CPU voltage ceiling.
- On the saved T227U #61 boot fixture, the bundled ARM MagiskBoot from
  `T227-70.zip` unpacked and repacked the boot header with a trial
  argument. The command line survived and the unpacked kernel, ramdisk,
  and DTB were byte-identical. This proves the packaging path on that
  fixture. Device bootloader forwarding remains to be checked.

### Implementation plan

1. Add an explicit boot argument, proposed as
   `grabbag.cpu_test_mhz=2650,0` for big/little. Zero preserves that
   cluster's normal peak. Parse whole MHz, reject malformed or
   out-of-range values, and apply only to the existing C65 slot 0.
   Leave the factory rows, boot cap, divider method, voltage and EEM,
   PPM and thermal controls intact.
2. Resolve the requested frequency before SSPM table initialization so
   firmware and CPUFreq get the same value. Exercise argument absence,
   disabled clusters, malformed input, limits and slot ordering. Verify
   the actual build uses the same frequency and divider in CSRAM and
   CPUFreq and passes the model's vendor CRC gate.
3. Reuse one kernel ZIP. Provide a host helper to set or clear the test
   boot argument in its recovery installer, using the existing boot-image
   repack path. Validate that only the intended command-line token
   changes and verify a clear-argument rollback. The first version needs
   a reboot per frequency. Keep test candidates separate from the release.
4. On the T227U, confirm argument forwarding in `/proc/cmdline`, stock
   boot limits, and discovery through KA's existing OC ceiling control.
   Start with one cluster and one small step. Compare requested and
   effective policy, firmware slot, physical PLL, hardware cycles and
   live VPROC under idle and load. Check PPM cap/release and resume, then
   reset the trial. Extend to the other targets after the T227U path is
   proven.
5. Revisit runtime changes only if the firmware reload and acknowledgement
   can be established under a stock cap and the transition can be rolled
   back. Preserve the existing apply/restore design for per-app profiles.

The unbuilt code sketch was saved outside the worktree at
`/home/legit-su/grabbag-cpu-test-bin-sketch.bPMQgj/unbuilt-prototype.patch`
and reverted from `main`. Header replay evidence is in
`/home/legit-su/grabbag-cmdline-inspect.8al18H/`. No kernel or APK was
built, no device settings changed, and no release was updated.
