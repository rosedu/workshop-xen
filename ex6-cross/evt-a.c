/* Exercise 6, events, side A (runs in Dom0).
 * Usage: sudo ./evt-a <domid of box1> [count]
 * Like pong.c from exercise 4, but the remote end is a different domain.
 */
#include <stdio.h>
#include <stdlib.h>
#include <sys/select.h>
#include <xenevtchn.h>

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s <domid> [count]\n", argv[0]);
        return 1;
    }
    int domid = atoi(argv[1]);
    int count = argc > 2 ? atoi(argv[2]) : 10000;
    xenevtchn_handle *xce = xenevtchn_open(NULL, 0);

    if (!xce) {
        perror("xenevtchn_open");
        return 1;
    }

    /* TODO 1: allocate an unbound port that box1 (and only box1) may connect to:
     *   port = xenevtchn_bind_unbound_port(xce, domid);
     * The remote domain is <domid> this time, not 0. */
    int port = -1;

    (void)domid;

    if (port < 0) {
        fprintf(stderr, "evt-a: no port yet, finish TODO 1 first\n");
        return 1;
    }
    printf("port %d. In box1, run: evt-b %d %d\n", port, port, count);
    fflush(stdout);

    for (int i = 0; i < count; i++) {
        /* TODO 2: wait for a ping: select() on xenevtchn_fd(xce).
         * TODO 3: p = xenevtchn_pending(xce); xenevtchn_unmask(xce, p);
         *         xenevtchn_notify(xce, p);   answer */
    }
    printf("answered %d pings\n", count);
    xenevtchn_close(xce);
    return 0;
}
