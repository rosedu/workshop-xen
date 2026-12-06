/* Exercise 5 (solution), side B. */
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <xengnttab.h>
#include <xenstore.h>

#define REF_PATH "/local/domain/0/data/grant-ref"

int main(void)
{
    struct xs_handle *xs = xs_open(0);
    xengnttab_handle *gt = xengnttab_open(NULL, 0);
    unsigned int len;

    if (!xs || !gt) {
        perror("open");
        return 1;
    }
    char *s = xs_read(xs, XBT_NULL, REF_PATH, &len);
    if (!s) {
        fprintf(stderr, "no %s: start owner first\n", REF_PATH);
        return 1;
    }
    uint32_t ref = strtoul(s, NULL, 10);
    free(s);

    char *p = xengnttab_map_grant_ref(gt, 0, ref, PROT_READ);
    if (!p) {
        perror("map_grant_ref");
        return 1;
    }
    printf("%s\n", p);
    xengnttab_unmap(gt, p, 1);
    xengnttab_close(gt);
    xs_close(xs);
    return 0;
}
