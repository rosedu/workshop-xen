# Xen Workshop: Advanced Configuration

Now that you know how to create and manage a basic DomU, it's time to dig into
the hypervisor's resource management.

By default, Xen tries to share resources fairly among all domains. But
what if guest1 is a high-priority database, and you don't want it fighting
with other guests for CPU time? We can explicitly manipulate the
hypervisor's scheduler.

1. **Hotplugging Memory**

   You can change the amount of RAM a guest has while it is running
   (assuming the guest OS supports ballooning, which our Linux guest does).

   Start your guest if it isn't already running:

   ```console
   sudo xl create /etc/xen/guest1.cfg
   ```

   Check its current memory:

   ```console
   sudo xl list
   ```

   Let's starve it! Drop its memory down to 256MB on the fly:

   ```console
   sudo xl mem-set guest1 256
   ```

   Run `sudo xl` list again. You'll see the memory instantly drop.

   Why does this work? Xen uses a "balloon driver" inside the guest OS.
   When you run mem-set, Xen inflates the balloon, forcing the guest OS
   to give RAM back to the hypervisor.

1. **CPU Pinning (Locking cores)**

   By default, Xen's Credit Scheduler will bounce your guest's virtual
   CPUs (vCPUs) across any available physical CPU (pCPU). We can "pin" a
   vCPU to a specific physical core to guarantee performance.

   Let's see how the CPUs are currently mapped:

   ```console
   sudo xl vcpu-list
   ```

   Look at the CPU A (CPU Affinity) column for guest1. If it says any cpu,
   the guest can bounce around.

   Let's pin guest1 exclusively to physical CPU core 0.
   (Syntax: `xl vcpu-pin <domain> <vcpu_id> <pcpu_id>`)

   ```console
   sudo xl vcpu-pin guest1 0 0
   ```

   Run `sudo xl vcpu-list` again. You should now see the affinity for
   guest1 locked to physical core 0! This is heavily used in enterprise
   environments to prevent "noisy neighbors" from stealing CPU cache.

1. **The Credit Scheduler**

   Xen assigns a **weight** to each domain. By default, every domain gets
   a weight of 256. If you double the weight, the domain gets twice as
   much CPU time when the system is under heavy load.

   Check current weights:

   ```console
   sudo xl sched-credit
   ```

   Make guest1 extremely important by giving it a weight of 512:

   ```console
   sudo xl sched-credit -d guest1 -w 512
   ```

   >Note: If you create a second guest later, guest1 will now completely
   dominate it in performance benchmarks!)
