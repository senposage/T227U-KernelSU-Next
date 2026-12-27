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
