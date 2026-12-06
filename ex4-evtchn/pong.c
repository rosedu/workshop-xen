/* Exercise 4, side A: owns an unbound event channel and answers every ping.
 * Run first:  sudo ./pong [count]       (count: pings to answer, default 10000)
 */
#include <stdio.h>
#include <stdlib.h>
#include <sys/select.h>
#include <xenevtchn.h>
#include <xenstore.h>

#define PORT_PATH "/local/domain/0/data/ping-port"

int main(int argc, char **argv)
{
    int count = argc > 1 ? atoi(argv[1]) : 10000;
    xenevtchn_handle *xce = xenevtchn_open(NULL, 0);
    struct xs_handle *xs = xs_open(0);

    if (!xce || !xs) {
        perror("open");
        return 1;
    }

    /* TODO 1: allocate an unbound port that domain 0 may connect to:
     *   int port = xenevtchn_bind_unbound_port(xce, 0);
     * TODO 2: publish it: xs_write(xs, XBT_NULL, PORT_PATH, str, strlen(str)) */

    printf("waiting for %d pings\n", count);
    for (int i = 0; i < count; i++) {
        /* TODO 3: select() on xenevtchn_fd(xce) until it is readable. */

        /* TODO 4: int p = xenevtchn_pending(xce);   which port fired?
         *         xenevtchn_unmask(xce, p);          re-arm it (else no more events)
         *         xenevtchn_notify(xce, p);          answer */
    }

    xs_rm(xs, XBT_NULL, PORT_PATH);
    xs_close(xs);
    xenevtchn_close(xce);
    return 0;
}
