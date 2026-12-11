#include "radar.h"
#include <string.h>

bool radar_feed(radar_parser *p, uint8_t byte, uint8_t *state)
{
    static const uint8_t prefix[] = {0xfd,0xfc,0xfb,0xfa,13,0,2,0xaa};
    static const uint8_t suffix[] = {0x55,0,4,3,2,1};
    p->b[p->n++] = byte;
    while (p->n) {
        unsigned check = p->n < sizeof(prefix) ? p->n : sizeof(prefix);
        if (memcmp(p->b,prefix,check)==0) {
            if (p->n < sizeof(p->b)) return false;
            if (p->b[8] <= 3 && memcmp(p->b+17,suffix,sizeof(suffix))==0) {
                *state = p->b[8]; p->n = 0; return true;
            }
        }
        memmove(p->b,p->b+1,--p->n);
    }
    return false;
}
