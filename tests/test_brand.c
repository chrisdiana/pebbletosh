#include <stdio.h>
#include "pebble.h"
#include <assert.h>
#include <string.h>
#define THEME_MACOS9 1
static int theme,current,raster[16][16];
static void color(GContext*c,GColor v){(void)c;current=v;}
static void pixel(GContext*c,GPoint p){(void)c;assert(p.x>=0&&p.x<16&&p.y>=0&&p.y<16);raster[p.y][p.x]=current;}
#define graphics_context_set_stroke_color color
#define graphics_draw_pixel pixel
#include "../src/c/brand.inc"
int main(void){
 for(theme=0;theme<2;theme++){
  memset(raster,-1,sizeof raster);draw_brand_at(NULL,0,0);
  for(int y=0;y<16;y++)for(int x=0;x<16;x++){
   assert(raster[y][x]==raster[y][15-x]);
   assert((raster[y][x]>=0)==(raster[15-y][x]>=0));
   if(!theme&&raster[y][x]>=0)assert(raster[y][x]==GColorBlack);
  }
  if(theme){int colors[6]={GColorGreen,GColorYellow,GColorFromRGB(255,170,170),GColorRed,GColorPurple,GColorCobaltBlue};for(int y=0;y<16;y++)assert(raster[y][8]==colors[y*6/16]);}
  assert(raster[0][0]==-1&&raster[7][0]>=0&&raster[7][15]>=0);
 }
 puts("Brand rendering passed.");
}
