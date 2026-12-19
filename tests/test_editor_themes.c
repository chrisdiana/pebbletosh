#include "../src/c/editor_themes.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
static double channel(int v) { double c=v/3.0; return c<=0.04045?c/12.92:pow((c+0.055)/1.055,2.4); }
static double light(unsigned c) { return .2126*channel((c>>4)&3)+.7152*channel((c>>2)&3)+.0722*channel(c&3); }
int main(void) {
 assert(et_count()==11);
 for(int i=0;i<et_count();i++) {
  assert(strlen(et_name(i))>0); unsigned bg=et_color(i,0); int distinct=0;
  for(int r=1;r<8;r++) {unsigned fg=et_color(i,r);assert((fg&192)==192);assert(fg!=bg);double a=light(fg),b=light(bg);double ratio=(fmax(a,b)+.05)/(fmin(a,b)+.05);assert(ratio>=(r==5?3:4.5));if(fg!=et_color(i,1))distinct++;}
  assert(distinct>=2);
  for(int j=0;j<i;j++)assert(strcmp(et_name(i),et_name(j)));
 }
 assert(!strcmp(et_name(-1),"Paper"));assert(et_color(99,99)==et_color(0,1));puts("theme tests passed");
}
