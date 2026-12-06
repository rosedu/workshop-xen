#!/bin/sh
# Sanity-check that this machine is a working Xen Dom0 for the workshop.
EXPECT_VERSION=4.22
MIN_FREE_MIB=512
fail=0
ok()   { printf '  [ ok ] %s\n' "$1"; }
bad()  { printf '  [FAIL] %s\n         -> %s\n' "$1" "$2"; fail=1; }

echo "Xen workshop setup check"

# 1. Are we Dom0?
if [ "$(cat /proc/xen/capabilities 2>/dev/null)" = "control_d" ]; then
    ok "running as Dom0"
elif [ "$(cat /sys/hypervisor/type 2>/dev/null)" = "xen" ]; then
    bad "Xen is running but the Dom0 services are not" "sudo systemctl enable --now xen-init-dom0 xenstored xenconsoled"
else
    bad "not running as Dom0" "you booted plain Linux: pick the Xen entry in GRUB (see TROUBLESHOOTING.md)"
fi

# 2. xl present and talking to the hypervisor
if ! command -v xl >/dev/null 2>&1; then
    bad "xl not found" "run 'sudo make install-tools && sudo ldconfig' in the xen tree"
elif ! INFO=$(xl info 2>/dev/null); then
    bad "xl cannot talk to the hypervisor" "run with sudo; if it still fails you are not in Dom0"
else
    VER=$(echo "$INFO" | sed -n 's/^xen_version *: *//p')
    case "$VER" in
        $EXPECT_VERSION*) ok "Xen version $VER" ;;
        *) bad "Xen version is '$VER', expected $EXPECT_VERSION.x" "did you install the Xen you built? 'sudo make install-xen' then reboot" ;;
    esac
    FREE=$(echo "$INFO" | sed -n 's/^free_memory *: *//p')
    if [ "${FREE:-0}" -ge "$MIN_FREE_MIB" ]; then
        ok "free memory ${FREE} MiB"
    else
        bad "only ${FREE:-0} MiB free for guests (need $MIN_FREE_MIB)" "lower dom0_mem in GRUB_CMDLINE_XEN_DEFAULT or give the VM more RAM"
    fi
fi

# 3. xenstored
if pgrep -x xenstored >/dev/null || pgrep -x oxenstored >/dev/null; then
    if xenstore-read /local/domain/0/name >/dev/null 2>&1; then
        ok "xenstored running and answering"
    else
        bad "xenstored runs but does not answer" "try with sudo; else 'sudo systemctl restart xenstored'"
    fi
else
    bad "xenstored is not running" "sudo systemctl enable --now xenstored xenconsoled"
fi

# 4. guest files
[ -f box-initrd.gz ] && [ -e vmlinuz ] && ok "box-initrd.gz and vmlinuz present" || bad "box-initrd.gz or vmlinuz missing" "run: sudo ./mkbox.sh from the repo root"

# 5. exercise 6 (only with: ./check-setup.sh ex6)
if [ "$1" = "ex6" ]; then
    echo "Exercise 6 (Dom0 <-> box1)"
    for b in evt-a evt-b gnt-a gnt-b; do
        [ -x ex6-cross/$b ] || bad "ex6-cross/$b not built" "cd ex6-cross && make"
    done
    for b in evt-b gnt-b; do
        [ -x ex6-cross/$b ] && ! file -L ex6-cross/$b | grep -q 'statically linked' && \
            bad "ex6-cross/$b is not static" "it runs in the guest, which has no Xen libraries: use the Makefile"
    done
    if [ -f box-initrd.gz ]; then
        LIST=$(zcat box-initrd.gz 2>/dev/null | cpio -t 2>/dev/null)
        for f in bin/evt-b bin/gnt-b lib/modules/xen-evtchn.ko lib/modules/xen-gntdev.ko; do
            echo "$LIST" | grep -q "^$f$" || bad "$f missing from box-initrd.gz" "build ex6 first, then rerun: sudo ./mkbox.sh"
        done
    fi
    if DOMID=$(xl domid box1 2>/dev/null); then
        ok "box1 is running with domid $DOMID (use it with evt-a / gnt-a)"
    else
        bad "box1 is not running" "sudo xl create box.cfg"
    fi
    [ $fail -eq 0 ] && ok "ex6 ready"
fi

[ $fail -eq 0 ] && echo "All good." || echo "Some checks failed, see TROUBLESHOOTING.md."
exit $fail
