/* Exercise 6, events, side A (runs in Dom0).
 * Usage: sudo ./evt-a <domid of box1> [count]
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
    int port = xenevtchn_bind_unbound_port(xce, domid);
    if (port < 0) {
        perror("bind_unbound_port");
        return 1;
    }
    printf("port %d. In box1, run: evt-b %d %d\n", port, port, count);
    fflush(stdout);

    for (int i = 0; i < count; i++) {
        fd_set fds;
        int fd = xenevtchn_fd(xce);

        FD_ZERO(&fds);
        FD_SET(fd, &fds);
        if (select(fd + 1, &fds, NULL, NULL, NULL) < 0)
            break;
        int p = xenevtchn_pending(xce);
        if (p < 0)
            break;
        xenevtchn_unmask(xce, p);
        xenevtchn_notify(xce, p);
    }
    printf("answered %d pings\n", count);
    xenevtchn_close(xce);
    return 0;
}
