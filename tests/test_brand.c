#include <stdio.h>
#include "pebble.h"
#include <assert.h>
#include <string.h>
#define THEME_MACOS9 1
static int circle_mark=1;
static int theme,current,raster[16][16];
static void color(GContext*c,GColor v){(void)c;current=v;}
static void pixel(GContext*c,GPoint p){(void)c;assert(p.x>=0&&p.x<16&&p.y>=0&&p.y<16);raster[p.y][p.x]=current;}
#define graphics_context_set_stroke_color color
#define graphics_draw_pixel pixel
#include "../src/c/brand.inc"
int main(void){
 for(int size=12;size<=16;size+=4)for(theme=0;theme<2;theme++){
  memset(raster,-1,sizeof raster);draw_brand_sized(NULL,0,0,size);
  for(int y=0;y<size;y++)for(int x=0;x<size;x++){
   assert(raster[y][x]==raster[y][size-1-x]);
   assert((raster[y][x]>=0)==(raster[size-1-y][x]>=0));
   if(!theme&&raster[y][x]>=0)assert(raster[y][x]==GColorBlack||raster[y][x]==GColorWhite);
  }
  if(theme){int colors[6]={GColorGreen,GColorYellow,GColorFromRGB(255,170,170),GColorRed,GColorPurple,GColorCobaltBlue};for(int y=0;y<size;y++)assert(raster[y][size/2]==colors[y*6/size]);}
  if(!theme){
   int whites=0,blacks=0,light_white=0,dark_white=0;
   for(int y=0;y<size;y++)for(int x=0;x<size;x++){
    whites+=raster[y][x]==GColorWhite;blacks+=raster[y][x]==GColorBlack;
    if(raster[y][x]==GColorWhite){if(y<size/2)light_white++;else dark_white++;}
   }
   assert(whites>0&&blacks>0&&light_white>dark_white);
   /* Every white stripe is one connected span, never two eye-like holes. */
   for(int y=0;y<size;y++){
    int runs=0;bool white=false;
    for(int x=0;x<size;x++){
     bool next=raster[y][x]==GColorWhite;
     if(next&&!white)runs++;
     white=next;
    }
    assert(runs<=1);
   }
   /* White bands must stay enclosed, including diagonal shoulder gaps. */
   for(int y=0;y<size;y++)for(int x=0;x<size;x++)if(raster[y][x]==GColorWhite)
    for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
     assert(y+dy>=0&&y+dy<size&&x+dx>=0&&x+dx<size);
     assert(raster[y+dy][x+dx]>=0);
    }
   if(size==12){
    static const char*approved[]={
     "....####....","..###  ###..",".##########.",".#        #.",
     "############","#          #","############","############",
     ".#        #.",".##########.","..########..","....####...."};
    for(int y=0;y<size;y++)for(int x=0;x<size;x++)
     assert(raster[y][x]==(approved[y][x]=='.'?-1:approved[y][x]=='#'?GColorBlack:GColorWhite));
   }
  }
  assert(raster[0][0]==-1&&raster[size/2][0]>=0&&raster[size/2][size-1]>=0);
 }
 circle_mark=0;
 static const char*original[]={
 "        XX    ","       XXX    ","       XX     ","   XXX  XXX   ",
 "  XXXXXXXXXX  "," XXXXXXXXXXXX "," XXXXXXXXXXX  ","XXXXXXXXXX    ",
 "XXXXXXXXXX    ","XXXXXXXXXXX   ","XXXXXXXXXXXXX "," XXXXXXXXXXXX ",
 " XXXXXXXXXXX  ","  XXXXXXXXX   ","   XXXX XXX   ","    XX   XX   "};
 for(int size=12;size<=16;size+=4)for(theme=0;theme<2;theme++){
  memset(raster,-1,sizeof raster);draw_brand_sized(NULL,0,0,size);
  int ink=0;for(int y=0;y<size;y++)for(int x=0;x<size;x++){
   int sy=y*15/(size-1),sx=x*15/(size-1);
   bool expected=sx>0&&sx<15&&original[sy][sx-1]=='X';
   assert((raster[y][x]>=0)==expected);
   if(expected){ink++;if(!theme)assert(raster[y][x]==GColorBlack);}
  }
  assert(ink>size*size/3);
  if(theme){int bands[]={GColorGreen,GColorYellow,GColorOrange,GColorRed,GColorPurple,GColorCobaltBlue};
   for(int b=0;b<6;b++){int pixels=0;for(int y=0;y<size;y++)for(int x=0;x<size;x++)pixels+=raster[y][x]==bands[b];assert(pixels>0);}
  }
 }

 puts("Both icon choices, original Apple raster, unchanged circle and color bands passed.");
}
