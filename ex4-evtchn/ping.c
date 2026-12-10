/* Exercise 4, side B: connects to A's port and times the round trip.
 * Run after pong:  sudo ./ping [count]
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <sys/select.h>
#include <xenevtchn.h>
#include <xenstore.h>

#define PORT_PATH "/local/domain/0/data/ping-port"

static double now(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

int main(int argc, char **argv)
{
    int count = argc > 1 ? atoi(argv[1]) : 10000;
    xenevtchn_handle *xce = xenevtchn_open(NULL, 0);
    struct xs_handle *xs = xs_open(0);
    unsigned int len;

    if (!xce || !xs) {
        perror("open");
        return 1;
    }

    /* TODO 1: read the remote port: char *s = xs_read(xs, XBT_NULL, PORT_PATH, &len); */
    /* TODO 2: local = xenevtchn_bind_interdomain(xce, 0, remote_port); */
    int local = -1;

    if (local < 0) {
        fprintf(stderr, "ping: not connected yet, finish TODO 1 and 2 first\n");
        return 1;
    }

    /* Provided: binding marks our new port pending, so the first event we
     * would read is not an answer. Swallow it, or every round trip below is
     * off by one and pong waits forever for its last ping. */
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
        /* TODO 3: xenevtchn_notify(xce, local);
         *         select() on xenevtchn_fd(xce);
         *         p = xenevtchn_pending(xce); xenevtchn_unmask(xce, p); */
    }
    double dt = now() - t0;

    printf("%d round trips in %.3f s: %.2f us each\n", count, dt, dt / count * 1e6);
    (void)len;
    xs_close(xs);
    xenevtchn_close(xce);
    return 0;
}
