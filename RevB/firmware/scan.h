#include <stdint.h>
static inline uint16_t state_word(unsigned index) {
    unsigned a = index/13, c = (a+2+index%13)&15;
    return a | (((a+1)&15)<<4) | (c<<8) | (((c+1)&15)<<12);
}
// Each of 100 phase bins contains the sum of eight 12-bit samples.
static inline int fold(const uint16_t *raw, uint16_t *out) {
    int flags=0;
    for(int j=0;j<200;j++){
        unsigned total=0;
        for(int k=0;k<8;k++){
            unsigned s=raw[200*k+j];
            if(s & 0x8000) flags|=1;
            s &= 4095;
            if(s<32 || s>4063) flags|=2;
            total+=s;
        }
        out[j]=total;
    }
    return flags;
}
