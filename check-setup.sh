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

[ $fail -eq 0 ] && echo "All good." || echo "Some checks failed, see TROUBLESHOOTING.md."
exit $fail
