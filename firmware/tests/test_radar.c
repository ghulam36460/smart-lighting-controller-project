#include "radar.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t frame[] = {0xfd,0xfc,0xfb,0xfa,13,0,2,0xaa,0,0,0,0,0,0,0,0,0,0x55,0,4,3,2,1};
static int feed(radar_parser *p,const uint8_t *b,unsigned n,uint8_t *state) {
    int count=0; for(unsigned i=0;i<n;++i) count+=radar_feed(p,b[i],state); return count;
}
int main(void) {
    radar_parser p={0}; uint8_t s=99;
    for(unsigned i=0;i<4;++i) {
        frame[8]=i;
        assert(!feed(&p,frame,9,&s));
        assert(feed(&p,frame+9,sizeof(frame)-9,&s)==1 && s==i);
    }
    uint8_t bad[sizeof(frame)];
    const unsigned fields[]={4,6,7,8,17,18,22};
    for(unsigned i=0;i<sizeof(fields)/sizeof(fields[0]);++i) {
        memcpy(bad,frame,sizeof(frame)); bad[fields[i]]=0xff;
        assert(!feed(&p,bad,sizeof(bad),&s));
        assert(feed(&p,frame,sizeof(frame),&s)==1 && s==3);
    }
    assert(!feed(&p,frame,19,&s)); // truncated frame followed immediately by a good header
    assert(feed(&p,frame,sizeof(frame),&s)==1);
    memcpy(bad,frame,sizeof(frame)); memcpy(bad+9,frame+19,4);
    assert(feed(&p,bad,sizeof(bad),&s)==1); // embedded footer bytes are not a delimiter
    unsigned x=1;
    for(unsigned i=0;i<100000;++i) { x=x*1664525u+1013904223u; (void)radar_feed(&p,(uint8_t)(x>>24),&s); }
    assert(feed(&p,frame,sizeof(frame),&s)==1);
    puts("PASS: LD2410C states 0–3, split/back-to-back reports, 7 malformed-field cases, truncation recovery, embedded footer, 100000 noise bytes (ASan/UBSan).");
}
