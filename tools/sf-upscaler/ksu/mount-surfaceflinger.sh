# Sourced by post-fs-data.sh. bb is the KernelSU BusyBox executable.

mount_surfaceflinger() (
    payload="$1"
    target="$2"
    mountinfo="$3"
    payload_size=$("$bb" stat -c %s "$payload")
    stage=$("$bb" mktemp -d /dev/grabbag-gsr1.XXXXXX)
    stage_mounted=0
    target_mounted=0

    cleanup() {
        if [ "$target_mounted" = 1 ]; then
            "$bb" umount "$target"
        fi
        if [ "$stage_mounted" = 1 ]; then
            "$bb" umount "$stage"
        fi
        "$bb" rmdir "$stage" 2>/dev/null || true
    }
    trap cleanup EXIT

    # A direct bind from /data would inherit nosuid and block init's SELinux transition.
    "$bb" mount -t tmpfs -o "nodev,mode=0700,size=$((payload_size + 1048576))" grabbag_gsr1 "$stage"
    stage_mounted=1
    staged="$stage/surfaceflinger"
    "$bb" cp "$payload" "$staged"
    "$bb" chown 0:2000 "$staged"
    "$bb" chmod 0755 "$staged"
    chcon u:object_r:surfaceflinger_exec:s0 "$staged"
    "$bb" cmp -s "$payload" "$staged"
    "$bb" mount -o remount,ro,nodev "$stage"

    "$bb" mount -o bind "$staged" "$target"
    target_mounted=1
    "$bb" umount "$stage"
    stage_mounted=0
    "$bb" rmdir "$stage"

    # Check the bound file in init's namespace before leaving the replacement active.
    if ! "$bb" awk -v target="$target" '
        $5 == target {
            flags = "," $6 ","
            for (i = 7; i <= NF && $i != "-"; i++) {}
            mounted = flags ~ /,ro,/ && flags ~ /,nodev,/ &&
                flags !~ /,(nosuid|noexec),/ && $(i + 1) == "tmpfs" &&
                $(i + 2) == "grabbag_gsr1"
            if (mounted) print
        }
        END { exit !mounted }
    ' "$mountinfo"; then
        echo 'SurfaceFlinger mount failed flag or namespace validation'
        exit 1
    fi
    "$bb" cmp -s "$payload" "$target"
    target_mounted=0
)
