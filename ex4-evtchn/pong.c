/* Exercise 4 (solution), side A. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <xenevtchn.h>
#include <xenstore.h>

#define PORT_PATH "/local/domain/0/data/ping-port"

int main(int argc, char **argv)
{
    int count = argc > 1 ? atoi(argv[1]) : 10000;
    xenevtchn_handle *xce = xenevtchn_open(NULL, 0);
    struct xs_handle *xs = xs_open(0);
    char buf[16];

    if (!xce || !xs) {
        perror("open");
        return 1;
    }
    int port = xenevtchn_bind_unbound_port(xce, 0);
    if (port < 0) {
        perror("bind_unbound_port");
        return 1;
    }
    snprintf(buf, sizeof(buf), "%d", port);
    if (!xs_write(xs, XBT_NULL, PORT_PATH, buf, strlen(buf))) {
        perror("xs_write");
        return 1;
    }

    printf("port %d, waiting for %d pings\n", port, count);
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

    xs_rm(xs, XBT_NULL, PORT_PATH);
    xs_close(xs);
    xenevtchn_close(xce);
    return 0;
}
