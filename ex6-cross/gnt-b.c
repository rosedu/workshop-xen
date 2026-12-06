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
    xengnttab_handle *gt = xengnttab_open(NULL, 0);

    if (!gt) {
        perror("xengnttab_open");
        return 1;
    }
    char *p = xengnttab_map_grant_ref(gt, 0, strtoul(argv[1], NULL, 10),
                                      PROT_READ | PROT_WRITE);
    if (!p) {
        perror("map_grant_ref");
        return 1;
    }
    printf("Dom0 wrote: %s\n", p);
    strcpy(p, "hello from box1");
    xengnttab_unmap(gt, p, 1);
    xengnttab_close(gt);
    return 0;
}
