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

## 2026-11-28 review of the supplied SurfaceFlinger plan

The user confirmed that the experiment must build just the compositor
and necessary dependencies, without a full LineageOS GSI checkout or
image build. Keep a separate, selective source workspace. Start with
matching build infrastructure, product metadata, frameworks/native,
Skia, Binder/UI/graphics interfaces, their code generators, and the
prebuilt compiler. Expand the checkout only for a required dependency
reported by Soong. An existing matching build workspace or intermediate
cache can skip much of that bootstrap. The exact selective project
list and original GSI revision manifest remain to be verified.

In that workspace, the component build target is `m surfaceflinger`
for `lineage_arm64_bgN-userdebug`. Use `m nothing` to validate the
partial build graph before linking a baseline. The device has
`/system/bin/surfaceflinger` and no `/system/lib64/libsurfaceflinger.so`.
The matching native tree's `Android.bp` includes `librenderengine`
as a static dependency of the binary. The deployable is the matched
ARM64 executable in a systemless module. A full image, all ROM
applications, and a new kernel are outside this build.

Corrections to make before implementing the supplied proposal:

- Decide eligibility once for the frame and carry it from
  CompositionEngine into the RenderEngine layer settings. Normalize
  source and output dimensions for rotation before comparing sizes.
  A crop-to-frame ratio alone also matches scaled launcher and video
  layers. Begin with opaque, SDR, unprotected fullscreen game
  surfaces on the built-in display.
- Apply the decision where OutputLayer updates and validates the
  composition type. Include mode and strength in the client
  composition cache key and request a repaint on a selection change.
  Reading properties independently in the HWC and render paths can
  give inconsistent decisions, and property polling on draw cannot
  wake an idle display by itself. Measure the transition before
  promising a one-VSync response.
- Convert the shader's offsets through the established texture
  transform and crop. A runtime shader receives local coordinates.
  The child image shader already has a matrix, so a unit offset in
  the wrapper is not necessarily a one-source-pixel step. Preserve
  existing alpha and color processing. Keep the current RenderEngine
  backend initially. Forcing `skiagl` could change its threading.
- Use the existing KA custom Game Mode setting. The live Asphalt
  package reports only standard and custom modes, so the plan's
  performance-mode command does not apply the tested override.
  Scale changes require an app restart. Filter selection can be live
  after the compositor explicitly schedules the new composition.
- The supplied mode 2 is a diagonal unsharp filter, not the
  Qualcomm GSR 1 shader timed in FSR Bench. Mode 3 replaces the
  full EASU kernel with directional bilinear samples. Keep those
  approximations labeled separately. Port and benchmark the actual
  GSR 1 path before reusing the earlier GLES timings.
- Start with compiled-in Off and one filter. A custom external
  shader needs an explicitly supported transfer and compile path.
  Changing the shader file label alone does not grant access
  through the owner, parent-directory, and SELinux rules for
  `/data/adb`. Reload and input profiles are follow-up work.

The submitted SkSL compiled and rendered with Android 14
HardwareRenderer on the T227U. On a flat `808080ff` test image,
mode 3 produced black at strength 1.3333334. Applying the
`-0.1875` lobe clamp after strength multiplication kept the
denominator at or above 0.25 and preserved the exact gray at all
five sampled strengths from 0.75 to 1.5. Other modes preserved the
flat image in this probe. This checks shader compilation and a
numeric regression, separate from SurfaceFlinger composition.
Raw Windows workspace logs are `sf-plan-shader-probe-20261128.log`
and `sf-plan-shader-probe-clamped-20261128.log`. No compositor
replacement or full Android checkout was started in this review.

## 2026-11-28 component build and shader validation

The selective Android workspace is /home/legit-su/t227u-sf-build with
its own out directory. The product is lineage_arm64_bgN-userdebug,
Android 14, build ID UQ1A.240205.004. The build runs Soong in
make mode with surfaceflinger as its single target. There is no
system-image target in this command. Repository sync has been limited
to explicitly named projects. The Clang checkout is sparse at
54e738636a76ff990c0a78dc3e0d9829222eb084 with clang-r487747c and
its Soong plugin. Native applies the two GSI prerequisite patches and
all 14 TrebleDroid native patches first. The applied vendor baseline
is b4b45f58ab964cd3d72b876a6badc2d987cfce5d in this workspace.
The exact installed image manifest has not been published with the
binary being tested. Reproducing the original executable byte for byte
is still unverified.

The GrabBag implementation is recorded as native commit 4d73ab7
and as [0001-surfaceflinger-gsr1.patch](../tools/sf-upscaler/0001-surfaceflinger-gsr1.patch).
The first version exposes a global filter preference for the built-in
display. KA app integration and additional filters were deferred until
the live compositor path is verified.

| Code | Behavior and reason |
| --- | --- |
| SurfaceFlinger::doDump and composite | Root-only --grabbag-upscaler status/off/gsr1 command. Starts Off, requires Skia to enable, schedules a repaint, and identifies the primary output once per frame. The primary output's layer flattening is suspended during GSR1 so cached layer sets cannot bypass the filter. |
| CompositionEngine Output and OutputLayer | Require an opaque, fullscreen SDR RGBA or RGBX buffer and positive upscaling from the full source crop. Normalize a 90-degree buffer rotation before comparing sizes. Skip rounded corners and secure, protected, sideband, native-size, and partially cropped content. Send the selected layer through normal CLIENT composition and avoid reusing an HWC prediction while the mode is enabled. |
| RenderEngine LayerSettings and ClientCompositionRequestCache | Carry the per-layer mode with the buffer and include it in both client composition request comparisons. The output-layer dump reports useGsr1, and RenderEngine traces shader construction. |
| SkiaRenderEngine and Gsr1SkSL | Use separate nearest and bilinear children with the existing source-to-layer texture matrix at the wrapper. Run the 12-tap Qualcomm GSR1 filter in source pixel coordinates and keep the existing color effect afterward. Use the normal image shader if the runtime effect cannot be built. |

The [shader](../tools/sf-upscaler/gsr1.sksl) adapts Qualcomm's BSD-3-Clause
GSR 1 mobile RGBA shader at d926f074bcb9d714e179f1ce0fcb9ee2eeb5074e.
The license is included beside it. Strength is fixed at 2.0, with the
upstream 8/255 edge threshold and 23/255 delta limit. The port uses
SkSL child evaluations since SkSL does not expose textureGather.
Denominator guards protect the output from degenerate samples.

The [device probe](../tools/sf-upscaler/Gsr1Probe.java) compiled with
SDK 35 and ran as an Android 14 HardwareRenderer process on the T227U
PowerVR GE8320. It upsamples 64 by 48 pixels to 80 by 60 pixels and
reads back the full RGBA target against linear filtering. The first
comparison had identical pixels because the driver rejected GLSL
containing the generated parameter name sample. The GPU log showed
the rejected declaration. After renaming the parameter to centeredValue,
the full flat field was exact 808080ff, and the textured image differed
from bilinear on 4,654 of 4,800 pixels with a maximum 24-code-value
change. All sampled alpha codes were 255. This verifies the shader in
the tablet graphics driver. An installed SurfaceFlinger process must
still verify the CLIENT/DEVICE transition and game presentation.

Build logs and evidence are in the selective workspace. The initial
checkout lacked the Soong Bazel protobufs, Go modules, VNDK metadata
required by the product, and the Clang Soong sparse directory. The
discovery log records each error and the subsequent selective sync.
The stock executable was pulled again for ABI comparison. Its
SHA-256 exactly matches the earlier measurement. The stock ELF and
readelf output are in validation along with the shader probe log.

Host checks compared the standalone shader byte-for-byte with the shader
embedded in the native patch. Clang 17 syntax-checked the C++ shader
builder against the pinned Skia RenderEngine headers with conversion
warnings enabled. This checks the child shader API and local matrix
signature separately from the full SurfaceFlinger compile.

### Selective build checkpoint

The native candidate is 4d73ab761cbe54cf803809e0bad4a0782de83949.
Source preservation is in GrabBag commit 574f060a0. The package draft
is in the WSL workspace under module-template. Its post-fs-data script
checks the T227U vendor model, the exact GSI fingerprint, the stock
executable hash, the candidate hash, and that init can see the bind
mount. It uses the stock executable's SELinux label. The script has
passed shell syntax checking. A boot with the executable overlay has
yet to be measured.

The partial build uses TARGET_BUILD_UNBUNDLED_IMAGE=true for Soong's
native build configuration with Java dex preoptimization disabled.
Bazel mixed mode is disabled. Only the SurfaceFlinger target is sent
to Ninja. The framework slice contains the original PowerManager and
stats bootstrap AIDL definitions and filegroups at
bfc476f313bc613974f4aa44de59c1b3ee0327f0. No Java framework target, ROM
image, or kernel is requested. The checkout revisions are recorded
in validation/sf-pinned-checkout.tsv and the framework slice hashes
in validation/frameworks-base-native-slice.sha256.

The partial graph produced duplicate ART native test install outputs.
The Ninja target graph was inspected before using dupbuild=warn. All
48 warnings referred to ART nativetest or nativetest64 outputs, and no
test install command appeared in the SurfaceFlinger dependency closure.
Keep checking those warnings after graph regeneration. The discovery
log records unresolved dependencies and later syncs. A build is usable
only after the actual SurfaceFlinger target and ELF checks succeed.

The pinned Clang host harness passed the rotated 1139 by 680 to
800 by 1340 eligibility case, ordinary landscape, and exclusion of
1:1, cropped, translucent, secure, protected, sideband, non-RGBA
and HDR content. This used the real geometry headers and mock layer
and buffer inputs. It complements the PowerVR readback, ahead of the
live HWC composition check.

### 2026-11-28 local test package

The selective SurfaceFlinger build completed with 359 of 359 actions
on the final retry and installed the executable at
/home/legit-su/t227u-sf-build/out/soong/target/product/tdgsi_arm64_ab/system/bin/surfaceflinger.
No kernel or GSI image target was built. The project selection and
revisions are in the WSL workspace at validation/sf-pinned-checkout.tsv.

The first native pass required additional Rust sources, the pinned
Clang CFI blocklist, and four original PowerManager parcelable AIDL
imports. The [Treble board patch](../tools/sf-upscaler/0002-treble-board-soong.patch)
includes the existing Lineage Soong defaults. Its gralloc usage mask
resolves to the vendor configuration's default zero. The companion
TrebleDroid HWC interface patch adds the vendor800 command used by
SurfaceFlinger's Samsung FOD path. It is in hardware/interfaces
commit 6db8d22876452b705825e43d0a99134f727a130a. No replacement
shared library is included in the ZIP.

- Native source commit 4d73ab761cbe54cf803809e0bad4a0782de83949
- Executable build ID f22bcb9afe927d8fcc3c4d92d92c4516
- Executable SHA-256 31965ddb03206947633e13422882140d021303c9d4220a82a24780ee91d87839
- E:/T227-GSR1.zip SHA-256 6e3793daf666d0bf8dee568e4a54d37a913f96382fdb6cb5dacbb17a76a5dc54

The signed June 14 GSI copy contains an executable byte-for-byte
identical to the one pulled from the tablet. The
[ELF check](../tools/sf-upscaler/check-surfaceflinger-elf.py) confirmed
AArch64, Android's linker64, all 46 stock dependencies, and resolution
of all strong imports from the reference library closure. The new
strong import is dprintf@LIBC, which resolves in the reference runtime
APEX. The archive passed extraction, payload hash, and byte comparison.
The binary includes the runtime mode command and the built-in shader.
[Reference GSI image](https://sourceforge.net/projects/andyyan-gsi/files/lineage-21-pre-qpr2-td/History/lineage-21.0-20260614-UNOFFICIAL-arm64_bgN-signed.img.gz/download)

The local ZIP is a KernelSU module. Its
[boot script](../tools/sf-upscaler/ksu/post-fs-data.sh) checks the model,
build fingerprint, and hashes before bind-mounting the executable.
It uses the SurfaceFlinger SELinux context and skips the mount if the
service is already running. The archive does not modify the GSI image.
The mode defaults to Off. Root can invoke
dumpsys SurfaceFlinger --grabbag-upscaler with status, gsr1, or off.
Verify the Off boot and service executable first, then confirm the
active mode, the eligible output layer's useGsr1 flag, and the HWC
transition on a scaled game. The tablet was disconnected at packaging
time. The module has not been installed or boot-tested.

### 2026-11-28 first on-device boot

After enabling the local KernelSU test ZIP and rebooting, the user
reported that the tablet stayed on the Samsung unofficial software
screen. Windows did not enumerate the tablet and ADB had no
transport during the first checks. The mode and mounted executable
could not be read back. The source of the boot stall is still unknown.
The recovery action is to disable only grabbag_gsr1, retain its boot
log if available, then verify boot with the original SurfaceFlinger
hash. An additional compositor package has not been produced.

TWRP ADB connected before the rollback reboot. The disable marker
was present in the active grabbag_gsr1 folder. The module mount log
reports a valid payload hash and a bind mount visible to init. That
puts the unresolved failure after the mount, with no evidence yet
that the replacement process started. The recovered last_kmsg
contains the LK bootloader trace. Pstore was empty and the newest
native tombstone predates this test. No fresh Android crash trace
was available in recovery.

Raw files, including recovery.log, recovery-dmesg.log, last_kmsg.log
and gsr1-mount.log, are saved at:
/mnt/c/Users/Legit-Su/Documents/ChatGPT/smu227 kernal/gsr1-recovery-20261128T193721

### 2026-11-28 retry and executable mount diagnosis

The user re-enabled grabbag_gsr1 for a second boot. The new mount
log reported a valid payload checksum and a bind visible to init.
TWRP confirmed the payload still had mode 0755, root:shell ownership,
and the surfaceflinger_exec label. The /proc/last_kmsg capture still
contained only the LK trace. Pstore was mounted and empty, and no
new native tombstone recorded the failed start.

A scratch bind of the identical payload on the tablet retained
rw,nosuid,nodev,noatime on its F2FS backing mount. The probe used a
temporary file under /tmp and removed it. A read-only, no-journal
replay mount of the vendor partition independently showed nosuid
on Android's /data in both fstab.mt6765 and fstab.mt8768. The Linux
4.19 bind path copies the source mount flags. This explains why the
module can successfully create its bind and still leave a service
executable on a nosuid mount.

The exact reference GSI's platform policy transitions init to the
surfaceflinger domain through the surfaceflinger_exec label. No
init-to-surfaceflinger process2 nosuid_transition grant was found
in its platform policy, the vendor policy files checked in recovery,
or active module rule files. The shipped kernel's exec hook falls
back to the init domain if the intended transition is disallowed on
a nosuid mount, then checks execute_no_trans on the executable.
Android reported Enforcing on the earlier rollback. This is the
leading explanation for the startup stall. The original boot's
live exec error did not survive in the recovered logs.

The user disabled the module after the retry. The recovery evidence
and rollback captures are saved in the Windows workspace at
/mnt/c/Users/Legit-Su/Documents/ChatGPT/smu227 kernal/gsr1-recovery-retry-20261128T194743

The rollback connected over ADB before sys.boot_completed and
reported stock SurfaceFlinger running as PID 1656. After the
USB restart, sys.boot_completed was 1 and both the process image
and system path matched the stock SHA-256. Android was Enforcing
and init's own mount table confirmed that /data had nosuid.

The live SELinux access vector queries in rollback-policy.txt gave
these results using init as the source context.

| Target and permission | Result |
| --- | --- |
| surfaceflinger process transition | Allowed |
| surfaceflinger process2 nosuid_transition | Denied |
| surfaceflinger_exec file execute_no_trans | Denied |

These results establish that the module's direct bind from /data
prevents init from executing SurfaceFlinger on this configuration.
The original failed boot's exact exec error did not persist.

The recovered stock-boot-dmesg.log covers the early init window.
Init started adbd at 61.55 s, killed its first process at 61.67 s,
and restarted it at 66.56 s. USB switched to config none at
90.45 s, just ahead of boot_complete at 90.52 s. Adbd returned at
91.33 s. The stock compositor's first instance was explicitly
restarted by the LCD density property action in vndk.rc. The second
instance reached Android boot completion with the module disabled.

### 2026-11-28 module 0.2-test

The installer retains the same module ID, GSI identity checks, and
SurfaceFlinger ELF. The change is confined to the module startup
path. The new mount-surfaceflinger.sh stages the verified executable
in a dedicated root-owned tmpfs with its original executable label
and permissions. It makes the filesystem read-only before binding
the file. The temporary directory and staging mount are removed
after the file bind. Init's mount table must show the replacement
as read-only and nodev, with exec and suid semantics. An invalid
mount or payload causes the file bind to be undone.

On the T227U with SELinux Enforcing, the private mount test rejected
a bind invisible to the real init and restored the stock hash. The
replacement's verified file bind was ro,nodev,relatime on tmpfs,
survived detaching the staging mount, and had the same payload
hash and SurfaceFlinger exec label. Android's own linker listed
its dependencies at /system/bin/surfaceflinger in the private
namespace. The first test used the mount helper. The second ran
the actual post-fs-data.sh in private PID and mount namespaces,
rejected a deliberately invalid checksum, then accepted the
unmodified payload.

Production Android stayed Enforcing with its stock executable
and the first module disabled. The version 0.2-test ZIP has passed
the archive integrity and byte-comparison checks. Its first
normal boot still needs verification.

- ELF SHA-256 31965ddb03206947633e13422882140d021303c9d4220a82a24780ee91d87839
- E:/T227-GSR1b.zip SHA-256 91ba099940e4e6eb8bc0455174b6f3c4bb709102a5dd59d17ddbbd8fb143cbe4

The tablet validation logs are v02-mount-qa.log and v02-entry-qa.log
in the Windows workspace at
/mnt/c/Users/Legit-Su/Documents/ChatGPT/smu227 kernal/gsr1-recovery-retry-20261128T194743

### 2026-11-28 module 0.2-test live boot

The user installed 0.2-test as a clean module replacement. Android
reached boot completion with SELinux Enforcing. Init's mount table
and the module log both show the read-only executable tmpfs bind.
The SurfaceFlinger process and system executable both matched the
candidate SHA-256 and the process ran as u:r:surfaceflinger:s0.
The control command returned mode=off supported=1 twice. An
actual frame with the GSR1 mode enabled has yet to be tested.

Init started the first SurfaceFlinger at 60.92 s and the final
instance at 65.91 s. Adbd started at 61.62 s and was available
after boot completion at 91.74 s. The live PowerShell watcher
missed the early transport because its transport-line regex
received an array. Buffered kernel and logcat captures after
boot recovered the startup sequence. The watcher was corrected
to select one transport line before extracting its ID.

Raw mode, mount, and boot logs are saved in the Windows workspace at
/mnt/c/Users/Legit-Su/Documents/ChatGPT/smu227 kernal/gsr1-recovery-retry-20261128T194743/v02-live-boot

### 2026-11-28 scaled frame test and module 0.3-test

Asphalt's current custom Game Mode scale was 0.6. The captured
opaque RGBX SurfaceView used an 804 by 480 RGBA8-family buffer
rotated into the 800 by 1340 physical display. With GSR1 selected,
the output layer still reported DEVICE and useGsr1=false. The
four-second graphics trace had no GSR1 shader event. The selector
was restored to Off.

The capture identified HIDL V0_SRGB, integer 142671872. The native
eligibility switch admitted the deprecated HIDL SRGB enumerator
with value 513. The [native patch](../tools/sf-upscaler/0003-surfaceflinger-v0-srgb.patch)
adds V0_SRGB to that switch. It preserves the other eligibility
conditions, including the protected buffer and HDR exclusions.
Native source revision 1a8963aedbc95b4b2705c4d52e9d12d405b0e449
contains the exact diff.

The host predicate test used the captured buffer dimensions,
rotation, RGBX format, usage flags, and dataspace with the actual
function body. The old predicate rejected the Asphalt layer and
the new predicate accepted it. The earlier geometry, opacity,
format, secure content, and HDR cases also passed. SurfaceFlinger
linked on the existing selective build. Its 46 direct libraries
and strong imports matched 0.2-test, and the reference GSI ABI
check resolved all strong imports. The 0.3-test archive passed
extraction and payload comparison checks.

- ELF SHA-256 5b86ed5356843d6eebf55f7a1efc897f003e302520d3601f1c6e57fed25b9c11
- Executable build ID 2c2f3867daf1c578e69fb2c6ca3ee8c5
- E:/T227-GSR1c.zip and tablet Download/T227-GSR1c.zip SHA-256 649c700b4fc2a25678877ac62d95a4775502769a0428c55cce920c269c098b71

The corrected ELF awaits a device boot and live DEVICE to CLIENT
transition with a rendered GSR1 frame. The first live capture is
saved at
/mnt/c/Users/Legit-Su/Documents/ChatGPT/smu227 kernal/gsr1-recovery-retry-20261128T194743/v02-live-boot/gsr1-frame-test

### 2026-11-28 module 0.3-test live GSR1 check

The tablet booted 0.3-test with SELinux Enforcing and the expected
SurfaceFlinger SHA-256. GSR1 reported Off on first readback.

For the live test, Asphalt's existing custom Game Mode profile
reported 0.6, while its actual active V0_SRGB RGBX SurfaceView
buffer was 1237 by 738. The display was 800 by 1340 with the
ROT_90 buffer transform. The layer remained the same size through
all three checks.

| Mode | Asphalt HWC type | Output layer flag |
| --- | --- | --- |
| Off before test | DEVICE | useGsr1=false |
| GSR1 | CLIENT | useGsr1=true |
| Off after test | DEVICE | useGsr1=false |

The five-second graphics trace retained 36 Grabbag GSR1 slices.
The trace shows the filter in the primary display draw path
followed by HWC present and release fences. The captured logcat
had no GSR1 or Skia shader compile error signatures. SurfaceFlinger
remained PID 1687 throughout the test. The runtime mode was then
confirmed Off and tracing was disabled. This is a functional
display composition test. Frame pacing, image quality, and power
comparisons remain unmeasured.

The raw state dumps, trace, and logcat are saved at
/mnt/c/Users/Legit-Su/Documents/ChatGPT/smu227 kernal/gsr1-recovery-retry-20261128T194743/v03-live

### 2026-11-28 scaler comparison module 0.4-test

The user requested the other filters for a matched in-game comparison.
Native source `253ee68e26d53280d1a41be80db72338c8b0eaaf` is based on
the verified 0.3-test revision. The exact source diff is
[0004-surfaceflinger-scaler-modes.patch](../tools/sf-upscaler/0004-surfaceflinger-scaler-modes.patch).

- Off uses the normal composition policy. Bilinear forces the same
  eligible layer into the GPU's normal bilinear path, so it measures
  the cost of client composition with the same input. GSR1 retains
  its existing filter. Mobile FSR 12-tap, Mobile FSR 4-tap, and
  Sharpen only use the fused spatial shader. The SkSL port samples
  RGB once per source tap because SkSL does not expose channel gather.
  The four-tap variant keeps the central 2x2. Sharpen only uses the
  same five linear samples and strength without the edge-adaptive pass.
- `Upscaler.h`, `SurfaceFlinger::doDump` and `composite` define
  the runtime choices, keep the original status format, and latch one
  mode per frame. `Output::updateCompositionState` keeps the existing
  secure, HDR, crop, format, and geometry exclusions and supplies the
  rotation-aware source-to-destination scale to the sharpen gain.
  `OutputLayer`, both buffer comparisons, and the output-layer dump
  carry the selected mode. `SkiaRenderEngine` uses the existing
  image matrices, child sampling, and color processing.
- The root-only command accepts `status`, `modes`, `off`,
  `bilinear`, `gsr1`, `fsr12`, `fsr4`, and `sharpen`.
  KA 277 reads the live choices. KA's last game-layer measurement
  combines that layer's reported filter with HWC composition.
  The global selector resets to Off at compositor start.
- [MobileFsrProbe.java](../tools/sf-upscaler/MobileFsrProbe.java)
  ran the exact SkSL extracted from the native header using Android
  HardwareRenderer on the T227U PowerVR. At 80% scale, all modes
  preserved flat black, mid-gray, and white and left alpha at 255
  across the 4,800-pixel test image. The three textured-image CRCs
  were ef430a94, 39a49ae1, and 16e9e283 for 12-tap, 4-tap, and
  sharpen respectively. The probe establishes that the shader
  variants compile and draw distinct output. Live composition timing remains pending.
- Soong regenerated the existing selective build graph. The first
  build hit the known duplicate ART native test targets. Every
  duplicate warning was checked against ART test install paths,
  the SurfaceFlinger command list contained no such install path,
  and Ninja then linked SurfaceFlinger using that graph with
  `dupbuild=warn`. The installed target retained the same 46 direct
  libraries, and the GSI reference check resolved all strong imports.
  The module keeps the existing ID `grabbag_gsr1`, exact device and
  firmware check, verified read-only bind mount, stock checksum guard,
  and original early-boot scripts. ZIP extraction and payload
  comparison passed. Device boot and in-game comparisons are pending.
- The ZIP is `E:/T227-Scalers.zip` and
  `/sdcard/Download/T227-Scalers.zip`. SHA-256
  `992ccfafe0262708b41e7481f60f578fcafa23ad5253c586839d84618450d44f`.
  ELF SHA-256
  `1e31b5bbcd35451047edcf4533275625ee8357df569baa8119ddf81237b83347`.
  ELF build ID `332e6b67dceba7bf4b6a8e0dd56832f7`.

### 2026-11-28 live Asphalt scaler benchmark

The 0.4-test binary booted with SHA-256
`1e31b5bbcd35451047edcf4533275625ee8357df569baa8119ddf81237b83347`
and advertised all six modes. With KA 277's overlay active, each mode
ran for 90.67 to 90.84 seconds in the same post-race demo. The app process,
BLAST layer, and 1237 x 738 crop to 1340 x 800 display stayed fixed.
Android Game Mode reported Standard with a saved Custom 80% value.
Off used DEVICE composition. Each GPU mode reported its requested filter
with CLIENT composition before and after its timed window. The original
Mobile FSR 4-tap selection was restored.

| Mode | FPS | p95 frame | Median GPU load | Median CPU temperature |
| --- | ---: | ---: | ---: | ---: |
| Off | 29.3 | 50.1 ms | 91.5% | 77.3 C |
| GSR1 | 24.6 | 83.1 ms | 100% | 76.7 C |
| Mobile FSR 4-tap | 24.7 | 83.1 ms | 100% | 74.7 C |
| GPU bilinear | 30.5 | 50.1 ms | 93% | 74.1 C |
| Mobile FSR 12-tap | 23.2 | 83.2 ms | 100% | 73.4 C |
| Sharpen only | 27.9 | 83.0 ms | 100% | 72.1 C |

The GPU clock median was 1000 MHz in every mode. Off and GPU bilinear
gave the strongest frame pacing in this pass. Sharpen only had the
highest throughput of the enhancement filters with similar p95 to
the other enhancements. Mode windows ran sequentially and were not
locked to the same replay phase. This is a live performance comparison
without an image-quality score.

Raw presentation timestamps, telemetry, the collector, and the report
are in the Windows workspace directory `scaler-demo-90s-20261129004347Z`.

### 2026-11-28 Lanczos-2 and Catmull-Rom 0.5-test

The user requested both additional filters and a standalone porting
repo. Native source `b28d6e4aac97d349dd9f781a381be00821629f4e`
adds the two modes. Lanczos-2 combines the positive center pair in
each axis using bilinear sampling and evaluates the corners in the
same pass. Catmull-Rom uses Skia's cubic sampler with the existing
layer matrix. The eligibility, cache selector, and mode readback
carry forward from 0.4-test.

The first PowerVR Lanczos probe found only one-code-value differences
on 44 of 4,800 textured pixels. Printing the phase showed that the
subtraction form lost the fractional coordinates on the tablet. After
computing phase with `fract(p - 0.5)`, the final probe changed 4,779
of 4,800 alternating-stripe pixels versus bilinear, with maximum
channel delta 23. Flat black, gray, and white were exact. Catmull-Rom
compiled and linked through the branch's Skia sampler. The module's
reference ABI gate found 46 direct libraries and resolved all strong
imports. Live compositor boot and presentation for both new modes
remain to be tested.

The portable patch series, examples, and ROM/GSI instructions are
in [surfaceflinger-scaler](https://github.com/senposage/surfaceflinger-scaler).
Applying all four patches to the documented base in a temporary Git
index reproduced the exact built native tree. The portable repo was
pushed at `6dd991e`.

- ELF SHA-256
  `eaa6567aa52bfa69df5c371df4675b5ae58af7d6073294458e84594192e335d0`.
- ELF build ID `b1cb53ccfae5e5076d02354710853d69`.
- `GrabBag-Scalers.zip` SHA-256
  `8a659941b328956d8736f493dab7f1dcc128f788081d4a89d573d25e3a599993`.
- The release bundle is `E:/GrabBag-2026-11-28.zip`, SHA-256
  `c39ba3426ffae8e26b4b5bb57a44bebcce953b47f9eac69ffde8079938348f7c`.
  It includes the existing corrected kernel ZIPs for the two models,
  verified again against 203 exports for T227U and 523 for T225.
  Re-exporting both CRC-verified ELFs matched each packaged kernel's
  uncompressed image byte-for-byte.

At the confirmed Android Custom 80% setting, the guarded demo measured
1072 x 640 to 1340 x 800. Hardware composition averaged 34.5 FPS and
33.4 ms p95. Asphalt exited after this first window, and the earlier 1237 x 738 results apply to their original scale. The partial data
and updated collector are in `scaler-demo-80pct-20261129010304Z` in the Windows workspace.
