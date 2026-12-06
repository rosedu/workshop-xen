# Troubleshooting

Run `sudo ./check-setup.sh` first: it catches most of the problems below.

## `xl` says it cannot open the hypervisor interface / `/proc/xen` is missing

You booted plain Linux, not Xen. At the GRUB menu pick the **Debian GNU/Linux, with Xen hypervisor** entry. If there is none, or it is not the default:

```bash
ls /boot/xen*.gz                       # was the hypervisor installed?
sudo update-grub                       # look for "Found Xen hypervisor" in the output
ls /etc/grub.d/                        # 09_linux_xen (renamed from 20_linux_xen) should exist
```

If `check-setup.sh` says *Xen is running but the Dom0 services are not*, Xen did boot and only the services are off (you skipped `systemctl enable`, or it failed): run `sudo systemctl enable --now xen-init-dom0 xenstored xenconsoled`. `/proc/xen` and `/dev/xen/privcmd` appear once they start.

On the console you should see `(XEN) ...` lines before Linux starts. If not, you are not in Xen. Confirm from inside: `cat /proc/xen/capabilities` prints `control_d` in Dom0.

## `xenstored` does not start (`xenstore-ls` hangs or fails)

```bash
sudo systemctl status xenstored
sudo journalctl -u xenstored -b
```

Common causes:

- Tools were installed but `sudo ldconfig` was not run: libraries not found.
- `/var/lib/xen`, `/var/run/xenstored` missing: `sudo mkdir -p /var/lib/xen /var/run/xenstored`.
- Stale state after a crash: `sudo systemctl restart xenstored xenconsoled`. Running domains are lost, so reboot if in doubt.
- Not root: XenStore's socket is root-only.

## `xl create` fails: not enough memory

`xl create` says `failed to allocate memory` or `Domain creation failed`. Check what is free:

```bash
sudo xl info | grep -E 'total_memory|free_memory'
```

`free_memory` is what guests can use. Dom0 holds the rest (`dom0_mem=1024M` in GRUB). Each box takes 128 MiB, so a 4 GiB VM fits roughly 20 boxes; this is the expected end of exercise 1.5. If you hit it with only a few boxes, `xl destroy` the old ones, or give the VM more RAM.

Other `xl create` errors:

- `Could not open kernel file`: run `sudo ./mkbox.sh` again (it recreates the `vmlinuz` symlink), from the repository root.
- `ramdisk` not found: run `sudo ./mkbox.sh`, and run `xl create` from the repository root.
- Guest dies at once: `sudo xl dmesg | tail` and `sudo xl create -c box.cfg` to see its console.

## VirtualBox is very slow on Windows

VirtualBox falls back to running on top of Hyper-V when Hyper-V, WSL2, Memory Integrity (Core isolation) or Windows Sandbox is on, and becomes several times slower. Options:

- Use VMware Workstation Pro, which copes with Hyper-V.
- Or turn Hyper-V off for the day (admin terminal, then reboot):

  ```
  bcdedit /set hypervisorlaunchtype off
  ```

  Turn it back on afterwards with `bcdedit /set hypervisorlaunchtype auto`.
- Or ask us for a lab machine.

You do **not** need nested virtualization: guests are PV.

## Exercise 6: `evt-b` / `gnt-b` fail inside box1

Start with `sudo ./check-setup.sh ex6` in Dom0 and `check` inside the guest.

- `xenevtchn_open: No such file or directory` (or the same for gntdev): the Xen modules are not loaded. Check `ls /dev/xen` in the guest: it must show `evtchn`, `gntdev`, `xenbus`. If not, rerun `sudo ./mkbox.sh` (it copies `xen-evtchn` and `xen-gntdev` for the *running* kernel) and recreate the guest.
- `evt-b: not found`: build ex6 *before* `mkbox.sh`, then `xl destroy box1` and `xl create box.cfg` again.
- `bind_interdomain` fails: the port printed by `evt-a` was allocated for another domid. Restart `evt-a` with `$(xl domid box1)`; the domid changes every time you recreate the guest.
- `evt-a` never exits: `evt-b` left before sending all its pings. Press Ctrl+C and rerun both.

## The VM does not boot / no network

- No network in VirtualBox or VMware: check `ip -br a` (an interface name starting with `e` should have an address). If not, `networkctl` shows the interface state; `sudo dhclient -v` on it is a quick workaround.

- QEMU: use `-enable-kvm`; without KVM it works but is slow.
- Apple Silicon Macs cannot run x86 Xen at a usable speed: ask for a lab machine.
- SSH into the QEMU VM: `ssh -p 2222 root@localhost` (password `xen`).

## Still stuck

Raise a hand, or open an issue on the repository with the output of `sudo ./check-setup.sh` and `sudo xl dmesg | tail -30`.
