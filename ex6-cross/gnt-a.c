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
    xengntshr_handle *gs = xengntshr_open(NULL, 0);
    uint32_t ref;

    if (!gs) {
        perror("xengntshr_open");
        return 1;
    }
    char *page = xengntshr_share_pages(gs, atoi(argv[1]), 1, &ref, 1);
    if (!page) {
        perror("share_pages");
        return 1;
    }
    strcpy(page, "hello from Dom0");
    printf("ref %u. In box1, run: gnt-b %u\nThen press Enter here.\n", ref, ref);
    fflush(stdout);
    getchar();

    printf("the page now says: %s\n", page);
    xengntshr_unshare(gs, page, 1);
    xengntshr_close(gs);
    return 0;
}
