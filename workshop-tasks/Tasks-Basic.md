# Xen Workshop: Basics

Now that your VM is set up and Xen is successfully running,
it's time to actually use it.

### 1. Exploration

First, let's verify that Xen is actually in charge. In a normal Linux
system, the kernel owns everything. Under Xen, the hypervisor owns the
hardware, and your current Linux OS is just a highly privileged guest
called Domain-0 (or Dom0).

1. **Meet the Hypervisor**

   Run the following command to ask the hypervisor for system information:

   ```console
   sudo xl info
   ```

   Look at `total_memory` and `nr_cpus`. This is the physical hardware
   Xen sees. Xen is sitting directly on the metal! (That's what bare-metal
   means)

1. **Check the Domain List**

   ```console
   sudo xl list
   ```

   Right now, you should only see Domain-0. Notice how it has a state of
   `r-----`. This means it is currently running. Dom0 is special because
   it contains the drivers to talk to your hard drive and network card.

### 2. Getting Familiar with Xen

This is where the fun begins. We are going to create an unprivileged guest
virtual machine, known as a **DomU** (Domain-User).

#### Creating your first DomU

Building a VM from scratch can be tedious, but luckily Debian/Ubuntu has
a suite called `xen-tools` that automates this. We will use it to bootstrap
a tiny Linux guest.

1. First, we need a place to store out guest's virtual hard drive. Let's
create a directory for it:

   ```console
   sudo mkdir /var/xen/images
   ```

1. Now, tell `xen-tools` to create a new image. We will call it `guest1`.

   > Note: this might take a minute as it downloads and unpacks a minimal
   Debian \ Ubuntu file system).

   ```console
   sudo xen-create-image --hostname=guest1 --memory=512mb --vcpus=1 \
   --dhcp --dir=/var/xen/images --dist=bullseye
   ```

   >Note: Remember the password this command generated.

1. Where did it go? `xen-create-image` generated a configuration file for
us. Let's look in it:

   ```console
   cat /etc/xen/guest1.cong
   ```

   **Why do we need this?** This `.cfg` file is the blueprint. It tells
   the hypervisor how much RAM, how many CPU cores and which hard drive file
   to give to the guest when it boots up.

#### Managing the guest lifecycle

First we need to setup a **bridge**:

```bash
sudo ip addr flush dev ens3
sudo ip link add name xenbr0 type bridge
sudo ip link set dev ens3 master xenbr0
sudo ip link set dev ens3 up
sudo ip link set dev xenbr0 up
sudo dhclient xenbr0
```

Let's turn it on and play with it!

1. **Boot up the guest:**

   ```console
   sudo xl create /etc/xen/guest1.cfg
   ```

   Run `sudo xl list` again. You should now see `guest1` running alongside
   `Domain-0`!

1. **Connect to the guest:**

   Since it's a server, it doesn't have a graphical monitor. We interact
   with it via a virtual serial console:

   ```console
   sudo xl console guest1
   ```

   Hit `Enter` a few time to get the login prompt. Log in with `root`
   (the password was generated and printed on your screen when you ran
   `xen-create-image`!).

1. **Escaping the console:**

   When you are inside the console, `Ctrl+C` will just cancel commands
   inside the guest. To detach from the console and return to Dom0 without
   killing the guest, press: `Ctrl + ]`.

1. **Shutdown vs. Destroy**

   Just like a real PC, there is a polite way and a rude way to turn it off.

- **The polite way:** `sudo xl shutdown guest1` (Sends an ACPI power signal,
  the guest OS turns itself off safely).

- **The rude way:** `sudo xl destroy guest1` (Like pulling the power plug.
  Use only if the guest crashes!).
