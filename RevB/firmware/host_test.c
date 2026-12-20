#include <stdio.h>
#include <assert.h>
#include "scan.h"
int main(){uint16_t x[1600],y[200];for(int i=0;i<1600;i++)x[i]=100+i%200;
assert(!fold(x,y));for(int i=0;i<200;i++)assert(y[i]==8*(100+i));
x[0]=0x8000;assert(fold(x,y)==3); for(int j=0;j<208;j++)printf("%u\n",state_word(j));}
