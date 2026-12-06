/* Exercise 3: a tiny `xl list` in C, on top of libxenstore.
 * Build: make     Run: sudo ./xs-list
 */
#include <stdio.h>
#include <stdlib.h>
#include <xenstore.h>

int main(void)
{
    struct xs_handle *xs = xs_open(0);
    unsigned int n, len;

    if (!xs) {
        perror("xs_open");
        return 1;
    }

    char **doms = xs_directory(xs, XBT_NULL, "/local/domain", &n);

    for (unsigned int i = 0; i < n; i++) {
        char path[128];
        snprintf(path, sizeof(path), "/local/domain/%s/name", doms[i]);
        char *name = xs_read(xs, XBT_NULL, path, &len);

        /* TODO 1: also read /local/domain/<id>/memory/target (KiB, a string),
         *         convert it with strtoul() and print it in MiB.
         *         Compare with the Mem column of `xl list`.
         *         Note: Dom0 has no memory/target key, so xs_read() returns NULL
         *         for it: print "-" in that case. */
        printf("%-4s %s\n", doms[i], name ? name : "?");
        free(name);
    }
    free(doms);

    /* TODO 2: make it live.
     *   xs_watch(xs, "/local/domain", "tok");
     *   loop: char **ev = xs_read_watch(xs, &num);   (blocks until a change)
     *         reprint the table, free(ev).
     * Refactor the loop above into a print_domains(xs) function first.
     * Try `xl create box.cfg` / `xl destroy box1` in another terminal. */

    xs_close(xs);
    return 0;
}
