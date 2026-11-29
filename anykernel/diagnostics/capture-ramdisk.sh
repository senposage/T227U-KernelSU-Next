#!/sbin/sh
# Capture the ramdisk input to AnyKernel's cpio step.

outfd=$2
package=$3

ui_print() {
  printf 'ui_print %s\nui_print\n' "$*" >&"$outfd"
}

fail() {
  ui_print "$*"
  exit 1
}

case "$(getprop ro.product.vendor.device) $(getprop ro.product.device) $(getprop ro.product.vendor.model) $(getprop ro.boot.em.model)" in
  *gta7lite*|*SM-T225*|*SM-T227U*) ;;
  *) fail "Expected a Galaxy Tab A7 Lite." ;;
esac

downloads=/sdcard/Download
[ -d "$downloads" ] || fail "Unlock internal storage in TWRP first."
scratch=$(mktemp -d "${TMPDIR:-/tmp}/grabbag-cpio.XXXXXX") ||
  fail "Could not create a diagnostic work directory."
trap 'rm -rf "$scratch"' EXIT
cd "$scratch" || fail "Could not open the diagnostic work directory."

unzip -p "$package" tools/busybox > busybox &&
  unzip -p "$package" tools/magiskboot > magiskboot &&
  chmod 700 busybox magiskboot || fail "Could not load the diagnostic tools."

report="$scratch/report.txt"
{
  printf 'Model: %s\n' "$(getprop ro.product.vendor.model)"
  printf 'Recovery: %s\n' "$(getprop ro.twrp.version)"
  printf 'Vendor build: %s\n' "$(getprop ro.vendor.build.fingerprint)"
} > "$report"

failed=/tmp/anykernel/split_img/ramdisk.cpio
if [ -s "$failed" ]; then
  printf 'Input: saved AnyKernel work file\n' >> "$report"
  ./busybox cp "$failed" ramdisk.cpio || fail "Could not copy the saved ramdisk."
else
  printf 'Input: current boot partition\n' >> "$report"
  boot=/dev/block/by-name/boot
  [ -b "$boot" ] || fail "Could not find the boot partition."
  ./busybox dd if="$boot" of=boot.img bs=1048576 >> "$report" 2>&1 ||
    fail "Could not read the boot partition."
  ./magiskboot unpack boot.img >> "$report" 2>&1
  [ -s ramdisk.cpio ] || fail "MagiskBoot could not find the ramdisk."
fi

# Match AnyKernel's input normalization. MagiskBoot usually emits raw CPIO.
compression=$(./magiskboot decompress ramdisk.cpio 2>&1 |
  ./busybox grep -v 'raw' | ./busybox sed -n 's;.*\[\(.*\)\];\1;p')
if [ -n "$compression" ]; then
  ./magiskboot decompress ramdisk.cpio ramdisk.raw >> "$report" 2>&1 &&
    ./busybox mv ramdisk.raw ramdisk.cpio || fail "Could not decompress the ramdisk."
fi

./busybox sha256sum ramdisk.cpio >> "$report"
printf '\nCPIO listing\n' >> "$report"
./busybox cpio -itv -F ramdisk.cpio >> "$report" 2>&1
printf '\nCPIO listing exit status: %s\n' "$?" >> "$report"

name=T225-CPIO-${scratch##*.}.tgz
./busybox tar -czf "$name" report.txt ramdisk.cpio ||
  fail "Could not archive the diagnostics."
./busybox cp "$name" "$downloads/$name" || fail "Could not save to Downloads."
ui_print "Saved Downloads/$name"
