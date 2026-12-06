/* Exercise 5, side B: maps the page A shared and prints it.
 * Run after owner:  sudo ./mapper
 */
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <xengnttab.h>
#include <xenstore.h>

#define REF_PATH "/local/domain/0/data/grant-ref"

int main(void)
{
    struct xs_handle *xs = xs_open(0);
    unsigned int len;

    if (!xs) {
        perror("xs_open");
        return 1;
    }

    /* TODO 1: read the ref from REF_PATH (xs_read) and convert with strtoul().
     * TODO 2: xengnttab_handle *gt = xengnttab_open(NULL, 0);
     * TODO 3: char *p = xengnttab_map_grant_ref(gt, 0, ref, PROT_READ);
     *         printf("%s\n", p);
     * TODO 4: xengnttab_unmap(gt, p, 1); xengnttab_close(gt); */

    (void)len;
    xs_close(xs);
    return 0;
}
