# A .backup/.magisk marker can survive a repair which already restored init.
# Check the boot program itself before taking the Magisk restore path.
is_magisk_init() {
  if [ -L "$1" ]; then
    case "$(readlink "$1")" in *magiskinit*) return 0 ;; esac
    return 1;
  fi
  [ -f "$1" ] && strings "$1" | grep -Eq 'magiskinit|\.backup/\.magisk|\.magisk/rootdir';
}

valid_stock_init() {
  if [ -L "$1" ]; then
    case "$(readlink "$1")" in
      /system/bin/init|system/bin/init) return 0 ;;
      *) return 1 ;;
    esac
  fi
  [ -f "$1" ] && [ -x "$1" ] &&
    [ "$(od -An -tx1 -N4 "$1" | tr -d ' \n')" = 7f454c46 ] &&
    ! is_magisk_init "$1";
}

copy_magisk_backup() {
  local source="$RAMDISK/.backup/$1";
  if [ -L "$source" ] || [ -f "$source" ]; then
    cp -pP "$source" "$2";
  elif [ -f "$source.xz" ]; then
    magiskboot decompress "$source.xz" "$2";
  else
    return 1;
  fi
}

# Use only the external stock image whose hash matches Magisk metadata.
extract_magisk_stock_ramdisk() (
  local sha archive;
  sha=$(sed -n 's/^SHA1=//p' "$RAMDISK/.backup/.magisk" 2>/dev/null);
  printf '%s\n' "$sha" | grep -Eq '^[0-9a-f]{40}$' || exit 1;
  archive="/data/magisk_backup_$sha/boot.img.gz";
  [ -s "$archive" ] || exit 1;
  mkdir "$1" && cd "$1" &&
    magiskboot decompress "$archive" stock.img &&
    [ "$(magiskboot sha1 stock.img)" = "$sha" ] &&
    magiskboot unpack stock.img &&
    [ -s ramdisk.cpio ] &&
    magiskboot cpio ramdisk.cpio test &&
    mkdir ramdisk && cd ramdisk &&
    EXTRACT_UNSAFE_SYMLINKS=1 cpio -id -F ../ramdisk.cpio
)

restore_magisk_ramdisk() {
  local staged fstab stock;
  staged=$(mktemp -d "$AKHOME/magisk-restore.XXXXXX") ||
    abort "Could not stage original ramdisk files.";

  if copy_magisk_backup init "$staged/init" &&
      { [ -L "$staged/init" ] || chmod 0750 "$staged/init"; } &&
      valid_stock_init "$staged/init"; then
    ui_print "Restoring original init from the Magisk ramdisk backup.";
  else
    stock="$staged/stock";
    rm -f "$staged/init" &&
      extract_magisk_stock_ramdisk "$stock" &&
      valid_stock_init "$stock/ramdisk/init" &&
      cp -pP "$stock/ramdisk/init" "$staged/init" ||
      abort "Magisk init is active, but no usable original init was found. Boot was not written.";
    ui_print "Restoring original init from the matching Magisk stock boot backup.";
  fi

  for fstab in fstab.mt6765 fstab.mt8768; do
    if [ "$stock" ] && [ -f "$stock/ramdisk/$fstab" ]; then
      cp -pP "$stock/ramdisk/$fstab" "$staged/$fstab" ||
        abort "Could not stage original $fstab.";
    elif [ -f "$RAMDISK/.backup/$fstab" ] || [ -f "$RAMDISK/.backup/$fstab.xz" ]; then
      copy_magisk_backup "$fstab" "$staged/$fstab" ||
        abort "Could not restore $fstab. Boot was not written.";
    fi
    if [ -e "$staged/$fstab" ] || [ -L "$staged/$fstab" ]; then
      [ -f "$staged/$fstab" ] && [ ! -L "$staged/$fstab" ] && [ -s "$staged/$fstab" ] ||
        abort "Invalid $fstab backup. Boot was not written.";
      rm -f "$RAMDISK/$fstab" && mv -f "$staged/$fstab" "$RAMDISK/$fstab" ||
        abort "Could not install restored $fstab.";
    fi
  done

  rm -f "$RAMDISK/init" && mv -f "$staged/init" "$RAMDISK/init" ||
    abort "Could not install restored init. Boot was not written.";
  rm -rf "$RAMDISK/overlay.d" "$RAMDISK/.backup" "$staged" ||
    abort "Could not remove Magisk ramdisk files. Boot was not written.";
}

if is_magisk_init "$RAMDISK/init"; then
  restore_magisk_ramdisk;
elif [ -f "$RAMDISK/.backup/.magisk" ]; then
  valid_stock_init "$RAMDISK/init" ||
    abort "Cannot verify the current boot ramdisk init. Boot was not written.";
  ui_print "Stock init found. Ignoring stale Magisk backup metadata.";
  # Prevent AnyKernel's automatic Magisk check from treating this as rooted.
  rm -f "$RAMDISK/.backup/.magisk" ||
    abort "Could not remove stale ramdisk metadata. Boot was not written.";
fi
