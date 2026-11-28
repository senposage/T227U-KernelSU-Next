#!/system/bin/sh
set -eu
moddir="$(dirname "$0")"
bb=/data/adb/ksu/bin/busybox
target=/system/bin/surfaceflinger
payload="$moddir/payload/surfaceflinger"
fingerprint=google/lineage_arm64_bgN/tdgsi_arm64_ab:14/UQ1A.240205.004/eng.crossg.20260615.045658:userdebug/release-keys
stock_sha=967b8e5543099d7044a023d1095674246968a7da099c3969585d82dd5ec1a1d7

exec >"$moddir/mount.log" 2>&1

if [ "$(getprop ro.product.vendor.model)" != SM-T227U ] ||
   [ "$(getprop ro.build.fingerprint)" != "$fingerprint" ]; then
    echo 'T227U GSI fingerprint mismatch'
    exit 1
fi
if [ ! -x "$bb" ] || [ ! -f "$payload" ] || [ ! -s "$moddir/payload.sha256" ]; then
    echo 'KernelSU BusyBox or payload missing'
    exit 1
fi
if "$bb" pidof surfaceflinger >/dev/null; then
    echo 'SurfaceFlinger already started'
    exit 1
fi
if [ "$("$bb" sha256sum "$target" | "$bb" cut -d ' ' -f 1)" != "$stock_sha" ] ||
   ! (cd "$moddir" && "$bb" sha256sum -c payload.sha256); then
    echo 'SurfaceFlinger checksum mismatch'
    exit 1
fi

"$bb" chown 0:2000 "$payload"
"$bb" chmod 0755 "$payload"
chcon u:object_r:surfaceflinger_exec:s0 "$payload"
"$bb" mount -o bind "$payload" "$target"
if ! grep -q ' /system/bin/surfaceflinger ' /proc/1/mountinfo; then
    "$bb" umount "$target"
    echo 'Init cannot see the bind mount'
    exit 1
fi
echo 'GrabBag SurfaceFlinger mounted for init'
