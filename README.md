# Xen Project: Hacking a Type-1 Hypervisor

Hands-on workshop, part of the **Open Source Workshops** organized by [ROSEdu](https://rosedu.org) with support from Keysight.
Saturday, 12 December 2026, 10:00–18:00 EET, Faculty of Automatic Control and Computer Science (ACS), UPB, Corp EG.

No virtualization experience needed. If you passed the Operating Systems (SO) course, you already know every idea used here: processes, PIDs, system calls, signals, shared memory. Xen applies them one floor lower.

## Schedule

| Time        | What                                   |
| ----------- | -------------------------------------- |
| 10:00–11:30 | Project overview, setup                |
| 11:30–13:30 | Hands-on: `xl` and XenStore (ex. 1–2)  |
| 13:30–14:30 | Pizza                                  |
| 14:30–17:30 | Hands-on: Xen C libraries (ex. 3–5)    |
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

## Setup

You work inside a prepared VM that runs Xen nested on your laptop (QEMU/KVM). Inside it, Dom0 is Debian with Xen installed. Guests are paravirtualized (PV), so they do not need hardware virtualization inside the nested VM.

> TODO (organizers): link to the VM image / lab machines and login details.

Building your own Dom0 instead (Debian):

```bash
sudo apt install xen-system-amd64 xen-utils xenstore-utils libxen-dev build-essential busybox-static cpio
sudo reboot              # pick the "Debian GNU/Linux, with Xen hypervisor" GRUB entry
sudo xl info             # if this prints a xen_version, you are in Dom0
```

Clone this repository inside Dom0:

```bash
git clone <this-repo-url> xen-workshop && cd xen-workshop
```

### Build a tiny guest

We reuse the Dom0 kernel (Debian kernels support running as a PV guest) and a busybox initramfs, so no disk image is needed.

```bash
mkdir -p rootfs/{bin,proc,sys,dev}
cp /bin/busybox rootfs/bin/
cat > rootfs/init <<'EOF'
#!/bin/busybox sh
/bin/busybox --install -s /bin
mount -t proc proc /proc
mount -t sysfs sys /sys
echo "Hello from $(hostname) inside Xen"
exec sh
EOF
chmod +x rootfs/init
(cd rootfs && find . | cpio -o -H newc | gzip) > box-initrd.gz
```

`box.cfg`:

```
name    = "box1"
type    = "pv"
kernel  = "/boot/vmlinuz"        # or /boot/vmlinuz-$(uname -r)
ramdisk = "/root/xen-workshop/box-initrd.gz"
memory  = 128
vcpus   = 1
extra   = "console=hvc0"
```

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

1. Add the `memory/target` column, print it in MiB, compare with `xl list`.
2. Make it live: `xs_watch(xs, "/local/domain", "tok")`, then loop on `xs_read_watch()` and reprint when something changes.

## Exercise 4: ping-pong over an event channel (libxenevtchn)

Both programs run in Dom0, so the remote domain is `0`.

- **A**: `xenevtchn_open()`, `port = xenevtchn_bind_unbound_port(xce, 0)`, write `port` to `/local/domain/0/data/ping-port`, then `select()` on `xenevtchn_fd(xce)`.
- **B**: read the port from XenStore, `local = xenevtchn_bind_interdomain(xce, 0, port)`, `xenevtchn_notify(xce, local)`.
- **A** wakes up: `p = xenevtchn_pending(xce)`, `xenevtchn_unmask(xce, p)`, notify back.

Measure the round trip for 10 000 pings.

## Exercise 5: share a page (libxengnttab)

- **A**: `gs = xengntshr_open(NULL, 0)`, `page = xengntshr_share_pages(gs, 0, 1, &ref, 1)`, `strcpy(page, "hello")`, write `ref` to XenStore.
- **B**: `gt = xengnttab_open(NULL, 0)`, `p = xengnttab_map_grant_ref(gt, 0, ref, PROT_READ)`, print it, `xengnttab_unmap(gt, p, 1)`.
- **A**: `xengntshr_unshare(gs, page, 1)` when done.

**Stretch:** combine exercises 4 and 5: A writes into the shared page, notifies, B reads and answers. That is the skeleton of every Xen split driver (`netfront`/`netback`, `blkfront`/`blkback`).

## Going further

- Source: <https://gitlab.com/xen-project/xen> (the libraries above live in `tools/libs/`)
- Docs: `man xl`, `man xl.cfg`, <https://xenbits.xen.org/docs/>
- Project: <https://xenproject.org>
- Patches go to the `xen-devel` mailing list via `git send-email`.
