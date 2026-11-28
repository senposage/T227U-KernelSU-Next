# Systemless runtime upscaler for the T227U GSI

The user wants one selectable filter for upscaled content, controlled
from KA, delivered through a removable module while keeping the current
GSI image and avoiding a complete ROM build. The benchmark filters have
already run on the PowerVR GE8320. They currently execute only in the
standalone FSR Bench app.

## Confirmed on the current tablet

- Android 14 LineageOS 21 TD pre-QPR2, release
  `21.0-20260614-UNOFFICIAL-arm64_bgN`. Build fingerprint
  `google/lineage_arm64_bgN/tdgsi_arm64_ab:14/UQ1A.240205.004/eng.crossg.20260615.045658:userdebug/release-keys`.
  Stock SurfaceFlinger build ID `24134be1632d122f02f917c85ef88127`,
  SHA-256
  `967b8e5543099d7044a023d1095674246968a7da099c3969585d82dd5ec1a1d7`.
- Live SurfaceFlinger uses Skia GPU resources and PowerVR GLES.
  Android Game Mode scaled Asphalt to 1139 × 680. The layer was
  composed by HWC DEVICE at 1340 × 800. Game Mode can change scale
  and FPS and has no runtime filter selector.
- The existing FM Radio KernelSU module is proof that systemless
  mounts reach init's mount namespace on this GSI. It overlays
  `/system/priv-app` and bind-mounts a permissions file from
  `/data/adb/modules`. An executable mount must separately prove
  that it happens before the SurfaceFlinger service starts.
- The stock executable links the platform's private graphics and
  Binder libraries. It has no dynamically linked RenderEngine
  library. The source builds `librenderengine` as a static
  dependency of the SurfaceFlinger target.
- The vendor PictureQuality service is present. Stock property
  `ro.vendor.pq.mtk_disp_tdshp_support=0` reports the display
  sharpness processor disabled for this configuration. The presence
  of HAL symbols does not establish that a filter is applied at the
  panel, and the vendor service is not a GSR/FSR shader loader.

## Proposed component build

1. Start at the [matching GSI build branch](https://github.com/AndyCGYan/lineage_build_unified/tree/lineage-21-pre-qpr2-td).
   The published target is `lineage_arm64_bgN-userdebug`. Preserve
   the TrebleDroid Samsung HWC, old-kernel GPU service, GED KPI, and
   composition patches from the matching
   [patch branch](https://github.com/AndyCGYan/lineage_patches_unified/tree/lineage-21-pre-qpr2-td).
   The source checkout is still required for Soong and static
   dependencies. Build the `surfaceflinger` target only. A GSI
   image, kernel or complete ROM build is unnecessary for this
   experiment.
2. Port GSR 1 to SkSL in RenderEngine. Use the existing layer image
   shader as the child. GSR's GLES `textureGather` path requires
   a SkSL adaptation and timing on target. Keep texture transforms,
   crop, alpha, color handling and fences in the normal image
   shader path. Prototype on the chart at the same input and
   output size before enabling it in display composition.
3. Let one global runtime selection apply to eligible upscaled,
   unprotected buffer layers on the built-in display. Use the
   layer buffer crop and output bounds to detect a real upscale.
   CompositionEngine must request CLIENT for eligible layers
   while a shader is selected. Keep native-resolution UI layers,
   protected and sideband buffers out of this path. Off should
   preserve existing hardware composition. Avoid forcing the
   entire display to GPU composition. Invalidate the affected
   client composition cache when the preference changes.
4. Expose a root-only mode selector and a live compositor
   capability/readback command. Initial supported modes are
   Off and GSR 1 once both are validated. Advertise additional
   modes only after their SkSL implementations run. KA can
   show the enum returned by the module beside Android's
   existing per-app scale control. Choosing a compiled-in
   filter should take effect on the next eligible frame without
   restarting SurfaceFlinger.
5. Package the validated executable in a KernelSU module ZIP.
   Mount it over `/system/bin/surfaceflinger` at boot on the
   exact verified GSI and leave the system image untouched.
   Validate ELF imports against the installed system, mount
   visibility to init, the actual process build ID, and recovery
   rollback through disabling the module. Start with Off as
   the default. Test an Off boot first, then confirm client
   composition with the filter selected, and compare matched
   Asphalt runs using present timestamps and temperatures.

## Source lookup

The GSI reports build epoch 2026-06-14 20:54:20 UTC. Last
visible upstream revisions at or before that timestamp are:

| Project | Candidate revision |
| --- | --- |
| LOS21-pre-QPR2/android | `2b005dd9a1eaeb39d98509b35631234b82d30484` |
| LOS21-pre-QPR2/android_frameworks_native | `2e8ea151743b3438832bb237e2a180eab0b96b72` |
| LOS21-pre-QPR2/android_external_skia | `dca7f32d44d61df2c4fead684b2baf96489e96a5` |
| AndyCGYan/lineage_patches_unified | `c867009a0bb468843be4e1205d52dc43b5218cdd` |
| AndyCGYan/lineage_build_unified | `edac8329d0212a9609a40f3efc6eec877cc88b85` |

These are source candidates based on publication timestamps.
The original pinned build manifest has not been verified. The
candidate native tree contains the layer-level force-client
decision in `OutputLayer::updateCompositionState` and the
image child-shader path in `SkiaRenderEngine::drawLayersInternal`.
The bench APK is the only built shader artifact so far. No
SurfaceFlinger replacement or module was installed.
