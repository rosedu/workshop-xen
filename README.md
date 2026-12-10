# Xen Project: Hacking a Type-1 Hypervisor

Hands-on workshop, part of the **Open Source Workshops** organized by [ROSEdu](https://rosedu.org) with support from Keysight.
Saturday, 12 December 2026, 10:00–18:00 EET, Faculty of Automatic Control and Computer Science (ACS), UPB, Corp EG.

No virtualization experience needed. If you passed the Operating Systems (SO) course, you already know every idea used here: processes, PIDs, system calls, signals, shared memory. Xen applies them one floor lower.

Slides: [`slides/xen-workshop.pdf`](slides/xen-workshop.pdf) (editable: [`slides/xen-workshop.pptx`](slides/xen-workshop.pptx)).

## Schedule

| Time        | What                                   |
| ----------- | -------------------------------------- |
| 10:00–11:30 | Project overview; build and install Xen|
| 11:30–13:30 | Hands-on: `xl` and XenStore (ex. 1–2)  |
| 13:30–14:30 | Pizza                                  |
| 14:30–17:30 | Hands-on: Xen C libraries (ex. 3–6)    |
| 17:30–18:00 | Outcomes and wrap-up                   |

## From SO to Xen

| In SO you met          | In Xen it is    |
| ---------------------- | --------------- |
| Process                | Domain          |
| PID                    | domid (Dom0 = 0)|
| System call            | Hypercall       |
| Signal / interrupt     | Event channel   |
| Shared memory          | Grant table     |
| `/proc`, config files  | XenStore        |

## Setup: build Xen yourself, then boot into it

You start from a plain **Debian 13 VM** (VirtualBox, VMware or QEMU/KVM on your laptop, no Xen in it yet). You build Xen **4.22.1** (latest stable, released 27 Nov 2026) from source, install it, reboot, and the same Debian comes back up as **Dom0** on top of your hypervisor.

Download the image the day before, not at the venue (about 1.5 GiB): [xen-workshop.qcow2](https://github.com/rosedu/workshop-xen/releases/download/images-v1/xen-workshop.qcow2) (QEMU/KVM), [xen-workshop.ova](https://github.com/rosedu/workshop-xen/releases/download/images-v1/xen-workshop.ova) (VirtualBox, VMware), and [SHA256SUMS](https://github.com/rosedu/workshop-xen/releases/download/images-v1/SHA256SUMS). Check the download with `sha256sum -c SHA256SUMS`. Log in as `root`, password `xen`; the Xen source is already cloned in `/root/xen`.

### 0. The VM

The image ships as an **OVA** (VirtualBox, VMware) and a **qcow2** (QEMU/KVM). Give it 4 vCPUs, 4 GiB RAM and a 20 GiB disk. Pick what runs on your laptop:

| Your laptop          | Use                                                  |
| -------------------- | ---------------------------------------------------- |
| Linux                | QEMU/KVM (command below) or virt-manager             |
| Windows              | VMware Workstation Pro (free) or VirtualBox 7: *File → Import Appliance* |
| macOS on Intel       | VMware Fusion (free) or VirtualBox 7                 |
| macOS on Apple Silicon | Ask us for a lab machine: x86 Xen does not run there at a usable speed |

QEMU/KVM, with the serial console in your terminal:

```bash
qemu-system-x86_64 -enable-kvm -cpu host -smp 4 -m 4096 \
    -drive file=xen-workshop.qcow2,if=virtio -nographic \
    -nic user,hostfwd=tcp:127.0.0.1:2222-:22
```

Guests in this workshop are paravirtualized (PV), so they do not need nested VT-x/AMD-V: you do **not** have to enable nested virtualization in VirtualBox or VMware.

On Windows, if Hyper-V, WSL2 or Memory Integrity is on, VirtualBox runs on top of Hyper-V and gets slow. VMware Workstation copes better with that; otherwise turn Hyper-V off for the day.

### 1. Build dependencies

Already installed on the workshop image. On your own Debian 13:

```bash
sudo apt install build-essential git bison flex pkg-config python3-dev \
    uuid-dev libyajl-dev libncurses-dev libglib2.0-dev libpixman-1-dev \
    libzstd-dev liblzma-dev libbz2-dev zlib1g-dev libaio-dev libnl-3-dev \
    acpica-tools gettext qemu-system-x86 seabios busybox-static cpio \
    libsystemd-dev systemd-dev
```

### 2. Build

On the workshop image the source is already in `/root/xen` (tag `RELEASE-4.22.1`). On your own Debian, clone it first: `git clone --depth 1 -b RELEASE-4.22.1 https://gitlab.com/xen-project/xen.git /root/xen`.

```bash
cd /root/xen
./configure --prefix=/usr --enable-systemd --disable-docs --disable-stubdom \
            --with-system-qemu=/usr/bin/qemu-system-i386 \
            --with-system-seabios=/usr/share/seabios/bios.bin
make -j$(nproc) dist-xen      # the hypervisor: xen/xen.gz
make -j$(nproc) dist-tools    # xl, xenstored, libxenstore, libxenevtchn, ...
```

`--enable-systemd` is needed: without it the build installs no `xenstored.service`, `xenconsoled.service` or `xen-init-dom0.service`. `--with-system-qemu` skips building Xen's own QEMU (the slowest part), and `--disable-stubdom` skips the stub domains. Neither is needed for PV guests. `--with-system-seabios` uses Debian's SeaBIOS: without it, `make dist-tools` clones SeaBIOS from xenbits.xen.org and fails with no network. Start the build during the morning talk: the hypervisor takes a few minutes, the tools a bit longer.

Take a look while it compiles: `xen/arch/x86/` is the hypervisor, `tools/xl/` is the `xl` you will use, `tools/libs/` holds the C libraries from exercises 3–6.

### 3. Install and make it boot by default

```bash
sudo make install-xen install-tools
sudo ldconfig
sudo systemctl enable xen-init-dom0 xenstored xenconsoled
```

You will see a few warnings about `xencommons` (a legacy SysV script) and `AF_VSOCK`. They are harmless: ignore them. `systemctl is-enabled xen-init-dom0 xenstored xenconsoled` should print `enabled` three times.

Debian's GRUB finds `/boot/xen*.gz` on its own. Make the Xen entry the default and give Dom0 a fixed amount of memory:

```bash
sudo mv /etc/grub.d/20_linux_xen /etc/grub.d/09_linux_xen
echo 'GRUB_CMDLINE_XEN_DEFAULT="dom0_mem=1024M,max:1024M console=vga,com1 com1=115200"' \
    | sudo tee -a /etc/default/grub
sudo update-grub
sudo reboot
```

### 4. Check that you are in Dom0

On the console you should see Xen's own boot log (`(XEN) ...` lines) before Linux. Then:

```bash
sudo xl info | grep xen_version    # 4.22.1
sudo xl list                       # Domain-0 is you
```

If `xl` says it cannot open the hypervisor interface, you booted plain Linux: check the GRUB menu.

Everything from here on (the `xl` you run, the headers and libraries you link against) is the code you just built. No `libxen-dev` package needed.

The workshop image already has this repository in `/root/workshop-xen`. Go there and get the latest fixes (needs network):

```bash
cd /root/workshop-xen && git pull
```

No `/root/workshop-xen` (your own Debian, or an older image)? Clone it instead: `git clone https://github.com/rosedu/workshop-xen.git && cd workshop-xen`.

### Build a tiny guest

We reuse the Dom0 kernel (Debian kernels support running as a PV guest) and a busybox initramfs, so no disk image is needed. `mkbox.sh` builds the initramfs, and [box.cfg](box.cfg) describes the guest:

```bash
sudo ./mkbox.sh
```

Run `xl` from the repository root: `ramdisk = "box-initrd.gz"` and `kernel = "vmlinuz"` (a symlink `mkbox.sh` makes to `/boot/vmlinuz-$(uname -r)`) are relative paths.

Check that everything is in place (Dom0, Xen version, xenstored, free memory, guest files):

```bash
sudo ./check-setup.sh
```

Stuck? See [TROUBLESHOOTING.md](TROUBLESHOOTING.md).

## Exercise 1: a box from birth to destroy (`xl`)

| Command               | What it does                           |
| --------------------- | -------------------------------------- |
| `xl info`             | Hypervisor version, free memory        |
| `xl list`             | Running domains and their state        |
| `xl create box.cfg`   | Boot a new domain                      |
| `xl console box1`     | Attach to its console (`Ctrl+]` exits) |
| `xl pause` / `unpause`| Freeze / resume its vCPUs              |
| `xl shutdown box1`    | Ask the guest to power off cleanly     |
| `xl destroy box1`     | Pull the plug                          |
| `xl dmesg`            | The hypervisor's own log               |

Tasks:

1. `xl create box.cfg`, then find it in `xl list`.
2. `xl console box1`, look around (`ps`, `cat /proc/cpuinfo`, `free`), leave with `Ctrl+]`.
3. Pause it. What changes in the `State` and `Time(s)` columns?
4. Start `box2` and `box3` (change `name`). Compare `xl shutdown` with `xl destroy`.
5. Keep creating boxes until `xl create` fails. Check `free_memory` in `xl info`. Why?

Reading `xl list`:

```
Name        ID   Mem VCPUs  State   Time(s)
Domain-0     0  1024     2  r-----     58.3
box1         1   128     1  -b----      1.9
```

`Mem` is MiB, `Time(s)` is CPU seconds consumed. State letters: `r` running, `b` blocked (idle, waiting for an event: the normal state of an idle guest), `p` paused, `s` shutdown, `c` crashed, `d` dying. Domain IDs are not reused while Xen runs.

## Exercise 2: watch the toolstack (XenStore)

| Command                    | Does                     |
| -------------------------- | ------------------------ |
| `xenstore-ls -f`           | Dump the tree            |
| `xenstore-list PATH`       | Children of a node       |
| `xenstore-read PATH`       | Read a value             |
| `xenstore-write PATH VAL`  | Write a value            |
| `xenstore-watch PATH`      | Print changes under PATH |
| `xenstore-rm PATH`         | Delete a node            |

Useful paths: `/local/domain/<domid>/name`, `/local/domain/<domid>/memory/target` (KiB), `/local/domain/<domid>/device/` (frontends), `/local/domain/0/backend/` (backends), `/vm/<uuid>/`.

1. Find your box's name and memory target by hand.
2. In a second terminal: `xenstore-watch /local/domain`.
3. Create and destroy a box. Read the stream: these are the keys `xl` writes so frontends and backends find each other.
4. Write your own key under `/local/domain/0/data/` and read it back.

## The C libraries

| Library          | Header           | Wraps                                      |
| ---------------- | ---------------- | ------------------------------------------ |
| `libxenstore`    | `xenstore.h`     | XenStore: read, write, list, watch         |
| `libxenevtchn`   | `xenevtchn.h`    | Event channels: async notifications        |
| `libxengnttab`   | `xengnttab.h`    | Grant tables: share (`xengntshr_*`) and map (`xengnttab_*`) pages |
| `libxentoolcore` | `xentoolcore.h`  | `xentoolcore_restrict_all()`: lock open handles to one domain |

```make
CFLAGS = -Wall -g
LDLIBS = -lxenstore -lxenevtchn -lxengnttab -lxentoolcore
```

Programs need root in Dom0.

## Exercise 3: a tiny `xl list` in C (libxenstore)

Skeleton with TODOs in [ex3-xs-list/](ex3-xs-list/): `cd ex3-xs-list && make && sudo ./xs-list`. The code below is the starting point.

```c
#include <stdio.h>
#include <stdlib.h>
#include <xenstore.h>

int main(void)
{
    struct xs_handle *xs = xs_open(0);
    unsigned int n, len;
    char **doms = xs_directory(xs, XBT_NULL, "/local/domain", &n);

    for (unsigned int i = 0; i < n; i++) {
        char path[128];
        snprintf(path, sizeof(path), "/local/domain/%s/name", doms[i]);
        char *name = xs_read(xs, XBT_NULL, path, &len);
        printf("%-4s %s\n", doms[i], name ? name : "?");
        free(name);
    }
    free(doms);
    xs_close(xs);
    return 0;
}
```

1. Add the `memory/target` column, print it in MiB, compare with `xl list`. Dom0 has no such key: print `-` for it.
2. Make it live: `xs_watch(xs, "/local/domain", "tok")`, then loop on `xs_read_watch()` and reprint when something changes.

## Exercise 4: ping-pong over an event channel (libxenevtchn)

Skeletons in [ex4-evtchn/](ex4-evtchn/): `pong.c` is A, `ping.c` is B. Start `pong` first.

Both programs run in Dom0, so the remote domain is `0`.

- **A**: `xenevtchn_open()`, `port = xenevtchn_bind_unbound_port(xce, 0)`, write `port` to `/local/domain/0/data/ping-port`, then `select()` on `xenevtchn_fd(xce)`.
- **B**: read the port from XenStore, `local = xenevtchn_bind_interdomain(xce, 0, port)`, `xenevtchn_notify(xce, local)`.
- **A** wakes up: `p = xenevtchn_pending(xce)`, `xenevtchn_unmask(xce, p)`, notify back.

Binding leaves one event pending on B's new port; the provided block in `ping.c` swallows it before timing starts.

Measure the round trip for 10 000 pings.

## Exercise 5: share a page (libxengnttab)

Skeletons in [ex5-gnttab/](ex5-gnttab/): `owner.c` is A, `mapper.c` is B. Start `owner` first.

- **A**: `gs = xengntshr_open(NULL, 0)`, `page = xengntshr_share_pages(gs, 0, 1, &ref, 1)`, `strcpy(page, "hello")`, write `ref` to XenStore.
- **B**: `gt = xengnttab_open(NULL, 0)`, `p = xengnttab_map_grant_ref(gt, 0, ref, PROT_READ)`, print it, `xengnttab_unmap(gt, p, 1)`.
- **A**: `xengntshr_unshare(gs, page, 1)` when done.

## Exercise 6: the same thing across two domains

Exercises 4 and 5 run both ends in Dom0 (remote domain `0`): good for the API, but not the point. Here A runs in Dom0 and B runs **inside `box1`**, so the events and the shared page really cross a domain boundary. Skeletons in [ex6-cross/](ex6-cross/): `evt-a.c` / `evt-b.c` (events) and `gnt-a.c` / `gnt-b.c` (grants).

Differences from exercises 4 and 5:

- A takes the guest's domid (`xl domid box1`) instead of `0`: `xenevtchn_bind_unbound_port(xce, domid)`, `xengntshr_share_pages(gs, domid, ...)`. B's remote domain is `0`.
- No XenStore here: A prints the port or grant ref, and you type it as an argument in the guest.
- B needs no Xen libraries inside the guest: the Makefile links `evt-b` and `gnt-b` statically, and `mkbox.sh` puts them in the initramfs (with the `xen-evtchn` and `xen-gntdev` kernel modules; the busybox `init` loads them). So build first, then rebuild the guest:

```bash
cd ex6-cross && make && cd ..
sudo ./mkbox.sh
sudo xl destroy box1; sudo xl create box.cfg
```

Check that everything is in place, in Dom0 and in the guest:

```bash
sudo ./check-setup.sh ex6
```

The guest also runs `check` when it boots (and you can run it by hand in `xl console box1`): it tells you whether `/dev/xen/evtchn` and `/dev/xen/gntdev` exist.

Events (two terminals in Dom0; the second one is the guest console):

```bash
sudo ./ex6-cross/evt-a $(sudo xl domid box1)        # prints a port
sudo xl console box1                                # then, inside the guest:
evt-b <port>
```

Grants:

```bash
sudo ./ex6-cross/gnt-a $(sudo xl domid box1)        # prints a ref
sudo xl console box1                                # then, inside the guest:
gnt-b <ref>                                         # then press Enter in the Dom0 terminal
```

Questions:

1. Compare the round-trip time with exercise 4 (both ends in Dom0). Why is a real cross-domain notification slower? (Hint: the hypervisor has to wake the other domain's vCPU.)
2. Remove the "provided" block in `evt-b.c` that swallows the first event. What happens to `evt-a`, and why?
3. In `gnt-b`, map the page with `PROT_READ` only and try to write to it. What does the guest see?

**Stretch:** combine events and grants: A writes into the shared page and notifies, B reads and answers in the page. That is the skeleton of every Xen split driver (`netfront`/`netback`, `blkfront`/`blkback`).

## Solutions

In the `solutions` branch of this repository, published at the end of the workshop: `git checkout solutions`.

## Going further

- Source: <https://gitlab.com/xen-project/xen> (the libraries above live in `tools/libs/`)
- Docs: `man xl`, `man xl.cfg`, <https://xenbits.xen.org/docs/>
- Project: <https://xenproject.org>
- Patches go to the `xen-devel` mailing list via `git send-email`.

## License

[MIT](LICENSE).
