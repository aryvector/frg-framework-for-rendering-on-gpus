#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
// Image size of x -> x ^ (x * c) over all 2^32 x, for the odd constant of Step 5's case 5 and, as a control, the even one.
//     cl /nologo /O2 odd.c && odd > odd.out      (in a shell where cl runs: a VS Developer prompt; about 3 minutes)
static uint64_t image(uint32_t c){
  uint8_t* seen = calloc(1u<<29,1); uint64_t n=0;
  uint32_t x=0; do { uint32_t y = x ^ (x*c); if(!(seen[y>>3]&(1u<<(y&7)))){seen[y>>3]|=1u<<(y&7);++n;} } while(++x);
  free(seen); return n;
}
int main(){ printf("odd 0x6c50b47d: %llu distinct of 2^32\n",(unsigned long long)image(0x6c50b47du));
            printf("even 0x6c50b47c: %llu distinct of 2^32\n",(unsigned long long)image(0x6c50b47cu)); }
