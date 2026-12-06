/* Exercise 5 (solution), side A. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <xengnttab.h>
#include <xenstore.h>

#define REF_PATH "/local/domain/0/data/grant-ref"

int main(void)
{
    struct xs_handle *xs = xs_open(0);
    xengntshr_handle *gs = xengntshr_open(NULL, 0);
    uint32_t ref;
    char buf[16];

    if (!xs || !gs) {
        perror("open");
        return 1;
    }
    char *page = xengntshr_share_pages(gs, 0, 1, &ref, 1);
    if (!page) {
        perror("share_pages");
        return 1;
    }
    strcpy(page, "hello");
    snprintf(buf, sizeof(buf), "%u", ref);
    if (!xs_write(xs, XBT_NULL, REF_PATH, buf, strlen(buf))) {
        perror("xs_write");
        return 1;
    }

    printf("shared ref %u. press Enter to unshare\n", ref);
    getchar();

    xengntshr_unshare(gs, page, 1);
    xengntshr_close(gs);
    xs_rm(xs, XBT_NULL, REF_PATH);
    xs_close(xs);
    return 0;
}
