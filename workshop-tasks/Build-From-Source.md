# Building Xen From Source

So far, we have been using the Xen hypervisor binaries provided by Ubuntu
/Debian's package manager (apt). But what if you want to become a kernel
hacker? What if you want to patch a vulnerability, add a custom scheduler,
or **contribute code to the Xen Project**?

To do that, you need to compile Xen from its raw C source code.

1. **Clean the Slate**

   First, we must remove the apt version of Xen so our custom-built
   version doesn't conflict with it.

   ```console
   sudo apt remove --purge xen-hypervisor-amd64 xen-tools
   sudo apt autoremove
   ```

1. **Grab the Source Code**

   We will clone the official upstream repository straight from Xenbits.

   ```console
   cd ~
   git clone https://xenbits.xen.org/git-http/xen.git
   cd xen
   ```

1. **Configure the Build Environment**

   The Xen codebase is massive and contains tools for many different
   architectures (ARM, x86, etc). We need to configure the build system
   for our specific machine.

   Run the configuration script:

   ```console
   ./configure
   ```

   >Note: If this fails, it means you are missing dependencies. Refer back
   to the massive `apt install build-essential` command in `VBOXSETUP.md`!)

1. **Compile the Hypervisor and Tools**

   Here is where your CPU earns its keep. We are going to compile both the
   hypervisor (the microkernel that talks to the hardware) and the
   toolstack (the xl commands we used earlier).

   We use `-j$(nproc)` to tell make to use all available CPU cores to speed
   up compilation.

   >Note: If the build doesn't seem to work, maybe use only one processor core

   Build the hypervisor:

   ```console
   make xen -j$(nproc)
   ```

   Build the tools:

   ```console
   make tools -j$(nproc)
   ```

   >Note: Compiling the tools will take several minutes. Grab a coffee!

1. **Install and Update Bootloader**

   Once compilation finishes successfully, we need to copy our newly
   built binaries into the system folders (`/boot` and `/usr/sbin`).

   Install the hypervisor and tools:

   ```console
   sudo make install-xen
   sudo make install-tools
   ```

   Tell the system to start the Xen daemon at boot, and update GRUB to
   find our newly compiled hypervisor:

   ```console
   sudo systemctl enable xencommons
   sudo update-grub
   ```

1. **The Moment of Truth**

   Reboot your machine.

   ```console
   sudo reboot
   ```

   When it comes back up, run `sudo xl info`. If it works, look at the
   `cc_compile_by` and `cc_compile_date` fields. It should now show your
   username and today's date!

**Congratulations, you just compiled and booted your own custom hypervisor!**
