#!/bin/sh
# Boot the workshop VM. First boot configures it through cloud-init (needs internet
# in the VM; user-data is served from this folder). Wait for /root/SETUP_DONE.
# Login: root / xen   (ssh -p 2222 root@localhost)
set -eu
cd "$(dirname "$0")"
IMG=${1:-../xen-workshop.qcow2}
python3 -m http.server 8000 --bind 127.0.0.1 >/dev/null 2>&1 &
HTTP=$!
trap 'kill $HTTP' EXIT
qemu-system-x86_64 -enable-kvm -cpu host -smp 4 -m 4096 \
    -drive file="$IMG",if=virtio -nographic \
    -smbios 'type=1,serial=ds=nocloud;s=http://10.0.2.2:8000/' \
    -nic user,hostfwd=tcp:127.0.0.1:2222-:22
