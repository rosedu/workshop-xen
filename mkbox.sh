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

cat > rootfs/init <<'INIT'
#!/bin/busybox sh
/bin/busybox --install -s /bin
mount -t proc proc /proc
mount -t sysfs sys /sys
mount -t devtmpfs dev /dev 2>/dev/null
echo "Hello from $(hostname) inside Xen"
exec sh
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
