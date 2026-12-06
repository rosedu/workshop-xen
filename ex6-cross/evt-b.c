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
    int local = xenevtchn_bind_interdomain(xce, 0, remote);
    if (local < 0) {
        perror("bind_interdomain");
        return 1;
    }

    /* Binding marks our new port pending: swallow that first event, or every
     * round trip below would be off by one. */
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
        fd_set fds;
        int fd = xenevtchn_fd(xce);

        xenevtchn_notify(xce, local);
        FD_ZERO(&fds);
        FD_SET(fd, &fds);
        if (select(fd + 1, &fds, NULL, NULL, NULL) < 0)
            break;
        int p = xenevtchn_pending(xce);
        if (p < 0)
            break;
        xenevtchn_unmask(xce, p);
    }
    double dt = now() - t0;

    printf("%d round trips Dom0 <-> box1 in %.3f s: %.2f us each\n",
           count, dt, dt / count * 1e6);
    xenevtchn_close(xce);
    return 0;
}
