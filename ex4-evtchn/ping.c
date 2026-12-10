/* Exercise 4 (solution), side B. */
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
    char *s = xs_read(xs, XBT_NULL, PORT_PATH, &len);
    if (!s) {
        fprintf(stderr, "no %s: start pong first\n", PORT_PATH);
        return 1;
    }
    int remote = atoi(s);
    free(s);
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

    printf("%d round trips in %.3f s: %.2f us each\n", count, dt, dt / count * 1e6);
    xs_close(xs);
    xenevtchn_close(xce);
    return 0;
}
