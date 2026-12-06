/* Exercise 6, grants, side A (runs in Dom0).
 * Usage: sudo ./gnt-a <domid of box1>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <xengnttab.h>

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s <domid>\n", argv[0]);
        return 1;
    }
    int domid = atoi(argv[1]);
    xengntshr_handle *gs = xengntshr_open(NULL, 0);
    uint32_t ref = 0;

    if (!gs) {
        perror("xengntshr_open");
        return 1;
    }

    /* TODO 1: share one writable page with box1:
     *   page = xengntshr_share_pages(gs, domid, 1, &ref, 1);
     * TODO 2: strcpy(page, "hello from Dom0"); */
    char *page = NULL;

    (void)domid;
    if (!page) {
        fprintf(stderr, "gnt-a: nothing shared yet, finish TODO 1 first\n");
        return 1;
    }
    printf("ref %u. In box1, run: gnt-b %u\nThen press Enter here.\n", ref, ref);
    fflush(stdout);
    getchar();

    printf("the page now says: %s\n", page);
    xengntshr_unshare(gs, page, 1);
    xengntshr_close(gs);
    return 0;
}
