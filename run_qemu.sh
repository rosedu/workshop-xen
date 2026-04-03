#!/bin/bash

if [ -z "$1" ]; then
    echo "Usage: $0 <path_to_qcow2>"
    exit 1
fi

DISK_PATH="$1"

if [ ! -f "$DISK_PATH" ]; then
    echo "Error: File $DISK_PATH not found!"
    exit 1
fi

echo "Starting Xen VM with disk: $DISK_PATH"

qemu-system-x86_64 \
  -m 2G \
  -smp 2 \
  -cpu host,vmx=on \
  -drive file="$DISK_PATH",format=qcow2 \
  -net nic -net user \
  -enable-kvm
