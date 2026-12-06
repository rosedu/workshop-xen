/* Exercise 6, events, side B (runs inside box1; Dom0 is the remote domain).
 * Usage: evt-b <port printed by evt-a> [count]
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <sys/select.h>
#include <xenevtchn.h>

static double now(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s <port> [count]\n", argv[0]);
        return 1;
    }
    int remote = atoi(argv[1]);
    int count = argc > 2 ? atoi(argv[2]) : 10000;
    xenevtchn_handle *xce = xenevtchn_open(NULL, 0);

    if (!xce) {
        perror("xenevtchn_open");
        return 1;
    }

    /* TODO 1: connect to Dom0's port:
     *   local = xenevtchn_bind_interdomain(xce, 0, remote);
     * (domain 0 = the owner of <remote>) */
    int local = -1;

    (void)remote;

    if (local < 0) {
        fprintf(stderr, "evt-b: not connected yet, finish TODO 1 first\n");
        return 1;
    }

    /* Provided: binding marks our new port pending, so the first event we
     * would read is not an answer. Swallow it, or every round trip below is
     * off by one and evt-a waits forever for its last ping.
     * (Try removing this block and see.) */
    {
        fd_set fds;
        struct timeval tv = { 0, 200000 };
        int fd = xenevtchn_fd(xce);

        FD_ZERO(&fds);
        FD_SET(fd, &fds);
        if (select(fd + 1, &fds, NULL, NULL, &tv) > 0) {
            int p = xenevtchn_pending(xce);

            if (p >= 0)
                xenevtchn_unmask(xce, p);
        }
    }

    double t0 = now();
    for (int i = 0; i < count; i++) {
        /* TODO 2: xenevtchn_notify(xce, local);
         *         select() on xenevtchn_fd(xce);
         *         p = xenevtchn_pending(xce); xenevtchn_unmask(xce, p); */
    }
    double dt = now() - t0;

    printf("%d round trips Dom0 <-> box1 in %.3f s: %.2f us each\n",
           count, dt, dt / count * 1e6);
    xenevtchn_close(xce);
    return 0;
}
