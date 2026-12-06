/* Exercise 6, grants, side B (runs inside box1; Dom0 is the granting domain).
 * Usage: gnt-b <ref printed by gnt-a>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <xengnttab.h>

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s <ref>\n", argv[0]);
        return 1;
    }
    uint32_t ref = strtoul(argv[1], NULL, 10);
    xengnttab_handle *gt = xengnttab_open(NULL, 0);

    if (!gt) {
        perror("xengnttab_open");
        return 1;
    }

    /* TODO 1: map Dom0's page, readable AND writable this time:
     *   p = xengnttab_map_grant_ref(gt, 0, ref, PROT_READ | PROT_WRITE);
     * TODO 2: print it, then answer: strcpy(p, "hello from box1");
     * TODO 3: xengnttab_unmap(gt, p, 1); */
    char *p = NULL;

    (void)ref;
    if (!p) {
        fprintf(stderr, "gnt-b: nothing mapped yet, finish TODO 1 first\n");
        return 1;
    }
    xengnttab_close(gt);
    return 0;
}
