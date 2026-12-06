# Publishing the VM images (maintainers)

The `.qcow2` and `.ova` are too big for git (GitHub rejects files over 100 MiB, and history would keep them forever). Publish them as **GitHub Release assets**: up to 2 GiB per file, no quota on downloads, and they stay out of the repository. `.gitignore` already excludes `*.qcow2` and `*.ova`.

## 1. Shrink and check

```bash
# qcow2: compress (zero free space in the guest first: sudo fstrim -av, or dd zeros then rm)
qemu-img convert -O qcow2 -c xen-workshop-raw.qcow2 xen-workshop.qcow2

# ova: no VirtualBox needed
vm/make-ova.sh xen-workshop.qcow2 xen-workshop.ova

ls -lh xen-workshop.*                 # each file must be < 2 GiB
sha256sum xen-workshop.qcow2 xen-workshop.ova > SHA256SUMS
```

If a file is over 2 GiB, split it (`split -b 1900M -d xen-workshop.ova xen-workshop.ova.part-`) and tell people to run `cat xen-workshop.ova.part-* > xen-workshop.ova`.

The network config in the image must not depend on the NIC: the cloud image ships a netplan file bound to QEMU's MAC address (`52:54:00:12:34:56`), which leaves VirtualBox and VMware with no network. The workshop image has `/etc/netplan/50-cloud-init.yaml` matching `name: "e*"` with DHCP, and cloud-init's network config is disabled (`/etc/cloud/cloud.cfg.d/99-disable-network-config.cfg`). Check any rebuilt image with a different MAC (`-device e1000,mac=08:00:27:ab:cd:ef`).

## 2. Upload

```bash
gh release create images-v1 xen-workshop.qcow2 xen-workshop.ova SHA256SUMS \
    --repo rosedu/workshop-xen \
    --title "Workshop VM images v1" \
    --notes "Debian 13, build dependencies preinstalled, 4 vCPU / 4 GiB / 20 GiB. See README, section 0."
```

Then put the release URL in the README (the `TODO` in *Setup*) and check the download on a clean machine: `sha256sum -c SHA256SUMS`.

## 3. Venue Wi-Fi

Dozens of people downloading ~2 GiB over the venue Wi-Fi will not work. Ask people to download **the day before**, and bring USB sticks with both images plus `SHA256SUMS` as a fallback. A local mirror on a laptop (`python3 -m http.server` on the venue LAN) also helps.

## Alternatives

Needs more than 2 GiB or a permanent home: Git LFS (free quota is small: 1 GiB storage and bandwidth/month), or an external host (university mirror, Zenodo, Hugging Face datasets) linked from the README.
