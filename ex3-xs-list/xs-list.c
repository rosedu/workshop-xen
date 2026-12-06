/* Exercise 3 (solution): a tiny live `xl list` on top of libxenstore. */
#include <stdio.h>
#include <stdlib.h>
#include <xenstore.h>

static void print_domains(struct xs_handle *xs)
{
    unsigned int n, len;
    char **doms = xs_directory(xs, XBT_NULL, "/local/domain", &n);

    if (!doms)
        return;
    printf("\n%-4s %-12s %8s\n", "ID", "Name", "Mem(MiB)");
    for (unsigned int i = 0; i < n; i++) {
        char path[128];

        snprintf(path, sizeof(path), "/local/domain/%s/name", doms[i]);
        char *name = xs_read(xs, XBT_NULL, path, &len);

        snprintf(path, sizeof(path), "/local/domain/%s/memory/target", doms[i]);
        char *mem = xs_read(xs, XBT_NULL, path, &len);

        if (mem)    /* Dom0 has no memory/target */
            printf("%-4s %-12s %8lu\n", doms[i], name ? name : "?",
                   strtoul(mem, NULL, 10) / 1024);
        else
            printf("%-4s %-12s %8s\n", doms[i], name ? name : "?", "-");
        free(name);
        free(mem);
    }
    free(doms);
}

int main(void)
{
    struct xs_handle *xs = xs_open(0);
    unsigned int num;

    if (!xs) {
        perror("xs_open");
        return 1;
    }
    if (!xs_watch(xs, "/local/domain", "tok")) {
        perror("xs_watch");
        return 1;
    }
    print_domains(xs);
    for (;;) {
        char **ev = xs_read_watch(xs, &num);   /* blocks */

        if (!ev)
            break;
        free(ev);
        print_domains(xs);
    }
    xs_close(xs);
    return 0;
}
