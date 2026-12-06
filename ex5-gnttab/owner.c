/* Exercise 5, side A: shares one page with domain 0 and publishes the grant ref.
 * Run first:  sudo ./owner     (Enter to unshare and quit)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <xengnttab.h>
#include <xenstore.h>

#define REF_PATH "/local/domain/0/data/grant-ref"

int main(void)
{
    struct xs_handle *xs = xs_open(0);
    uint32_t ref;
    char buf[16];

    if (!xs) {
        perror("xs_open");
        return 1;
    }

    /* TODO 1: xengntshr_handle *gs = xengntshr_open(NULL, 0);
     * TODO 2: char *page = xengntshr_share_pages(gs, 0, 1, &ref, 1);
     *         (domid 0, one page, writable). Check for NULL. */
    /* TODO 3: strcpy(page, "hello"); publish ref in REF_PATH with xs_write. */

    (void)ref; (void)buf;
    printf("shared. press Enter to unshare\n");
    getchar();

    /* TODO 4: xengntshr_unshare(gs, page, 1); xengntshr_close(gs); */
    xs_rm(xs, XBT_NULL, REF_PATH);
    xs_close(xs);
    return 0;
}
