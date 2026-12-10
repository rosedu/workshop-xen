#!/bin/sh
# Build box-initrd.gz: a busybox-only initramfs for the PV guest in box.cfg.
# Needs root (for the /dev/console node) and busybox-static + cpio.
set -eu
cd "$(dirname "$0")"

[ "$(id -u)" -eq 0 ] || { echo "run as root: sudo $0" >&2; exit 1; }
BB=$(command -v busybox || true)
[ -n "$BB" ] || { echo "busybox not found: apt install busybox-static" >&2; exit 1; }
file -L "$BB" | grep -q 'statically linked' || \
    { echo "$BB is not static: apt install busybox-static" >&2; exit 1; }

rm -rf rootfs
mkdir -p rootfs/bin rootfs/proc rootfs/sys rootfs/dev
cp "$BB" rootfs/bin/busybox
mknod -m 600 rootfs/dev/console c 5 1

# Xen device drivers the guest needs for exercise 6 (modules on Debian; busybox
# insmod cannot read compressed ones, so unpack them here).
mkdir -p rootfs/lib/modules
for m in xen-evtchn xen-gntdev; do
    f=$(find "/lib/modules/$(uname -r)" -name "$m.ko*" | head -n 1)
    [ -n "$f" ] || { echo "module $m not found for $(uname -r)" >&2; exit 1; }
    case "$f" in
        *.xz)  xz -dc "$f" ;;
        *.zst) zstd -dc "$f" ;;
        *)     cat "$f" ;;
    esac > "rootfs/lib/modules/$m.ko"
done

# Exercise 6, side B (static binaries), if they were built.
for b in ex6-cross/evt-b ex6-cross/gnt-b; do
    [ -x "$b" ] && cp "$b" rootfs/bin/ && echo "added $b"
done

# `check` runs at boot and can be run again by hand inside the guest.
cat > rootfs/bin/check <<'CHECK'
#!/bin/busybox sh
ok=1
for d in evtchn gntdev; do
    [ -e /dev/xen/$d ] || { echo "check: /dev/xen/$d missing (module not loaded)"; ok=0; }
done
for b in evt-b gnt-b; do
    [ -x /bin/$b ] || echo "check: /bin/$b not in this initramfs (exercise 6 not built before mkbox.sh)"
done
[ $ok = 1 ] && echo "check: /dev/xen/evtchn and gntdev present, ready for exercise 6"
CHECK
chmod +x rootfs/bin/check

cat > rootfs/init <<'INIT'
#!/bin/busybox sh
/bin/busybox --install -s /bin
mount -t proc proc /proc
mount -t sysfs sys /sys
mount -t devtmpfs dev /dev 2>/dev/null
for m in /lib/modules/*.ko; do insmod "$m"; done
check
echo "Hello from $(hostname) inside Xen"
exec setsid cttyhack sh
INIT
chmod +x rootfs/init

(cd rootfs && find . | cpio -o -H newc --quiet | gzip) > box-initrd.gz
echo "built box-initrd.gz ($(du -h box-initrd.gz | cut -f1))"

# Dom0's own kernel, as a PV guest kernel (box.cfg uses ./vmlinuz).
K=/boot/vmlinuz-$(uname -r)
[ -e "$K" ] || { echo "kernel $K not found: edit box.cfg" >&2; exit 1; }
ln -sf "$K" vmlinuz
echo "kernel: vmlinuz -> $K"
echo "next: sudo xl create box.cfg"
