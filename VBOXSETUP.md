# VirtualBox Easy Setup

### VirtualBox on Windows

If you plan to run VirtualBox on windows, look for a litte **Green Turtle** at
the bottom of your VM window. If it exists, make sure to disable `Hyper-V` from
Windows as it will make your VM run super slow:

```console
bcdedit /set hypervisorlaunchtype off
```

After these changes, reboot your device and continue on with the workshop!

> Note: This will kill WSL and Windows Sandbox, to revert the change, run the
  command below:

```console
bcdedit /set hypervisorlaunchtype auto
```

## VirtualBox Set Up

To set up a VirtualBox VM for Xen, follow the steps below:

1. First, install VirtualBox from the [official site](https://www.virtualbox.org/).

   For linux users:

   ```console
   sudo apt install virtualbox
   ```

1. Download the ISO image of the VM's OS (we highly recommend [Ubuntu 22.04 LTS](https://releases.ubuntu.com/jammy/))

1. In VirtualBox, press `New` and write a name and put the ISO image and continue.

   > Note: For the virtual hardware we recommend at least 4GB of RAM if you plan
   to run multpile domains at once.

1. Continue with the installation and boot up the VM. Wait for it to install as
   it will take a few minutes.

1. After the installing is done, try to open a new bash with `Ctrl+Alt+t`.

   If that doesn't work, don't worry, it's an easy fix.

   Go to settings and look for `Region & Language`. There, change the languages
   to US. Then poweroff the machine. Now next time you boot the VM up, it will work.

   Now in order to continue, **please shutdown your VM**, as we will make some
   mandatory changes to how the VM works in order to run Xen on it.

1. **The Settings**

   Go into the VM's **settings -> System -> Processor : Enable PAE/NX and Nested
   VT-x/AMD-V** so that we can enable **virtualization** in the VM.

   Now, in order to have network connectivity on the VM, we should set up a [bridge](https://wiki.xenproject.org/wiki/Xen_Networking#Bridging):

   ```console
   Settings -> Network -> Adapter1:
     Attached to : Bridged Adapter
     Adapter Type : Intel PRO/1000 T Server(82543GC)
     Promiscous Mode : Allow All
   ```

1. **The commands**

   Now that we have a working, ready-to-use virtual environment, we should set
   up the Linux environment.

   First let's give you sudo privileges:

   ```console
   su
   apt install sudo
   adduser vboxuser sudo
   # if you changed your username, put it instead of vboxuser
   
   visudo
   # find the line with root ALL=(ALL:ALL) ALL and put below it:
   # vboxuser ALL=(ALL:ALL) ALL ; restart bash and now you have sudo privileges
   
   exit
   sudo apt update && sudo apt upgrade -y
   ```

   Now that you have sudo privileges, we can start setting up the environment,
   copy the one-liner below:

   ```console
   sudo apt install -y build-essential make gcc libc6-dev fakeroot \
      dpkg-dev zlib1g-dev python3-dev libncurses5-dev libssl-dev \
      libelf-dev uuid-dev libyajl-dev libaio-dev libpixman-1-dev \
      pkg-config libglib2.0-dev libx11-dev libsdl1.2-dev \
      bison flex gettext acpica-tools libext2fs-dev libnl-3-dev \
      libnl-route-3-dev bc git python3-venv python3-tomli ninja-build
   ```

   >Note: If you can't directly copy-paste the command above, you might want to
   clone this repository on your VM and copy the command from there.

1. Now that we have the linux environment set up and running, now the only thing
   left to do is to **installing Xen**:

   ```console
   sudo apt install xen-hypervisor-amd64 xen-tools -y
   ```

1. Now we need to configure GRUB because Xen should boot **before** the linux kernel:

   ```console
   sudo dpkg-divert --divert /etc/grub.d/08_linux_xen --rename /etc/grub.d/20_linux_xen
   sudo update-grub
   sudo reboot
   ```

   Now next time you reboot you will, at last, have an **Xen Ubuntu VM**. If you
   wish to check, run :

   ```console
   sudo xl list
   ```

   The output should show something like:

   ```console
   Name                                       ID    Mem  VCPUs  State   Time(s)
   Domain-0                                    0    3922     1  r-----       40
   ```
