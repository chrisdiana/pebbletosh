/* Original 1-bit sprite art; constant masks, no allocation while drawing. */
#include "toaster_art.h"
typedef struct { int16_t x,y; uint8_t speed,phase; } ToasterActor;
static ToasterActor toaster_actors[6];
static void toaster_reset(void){
 static const int16_t x[]={20,130,65,155,135,30},y[]={-17,45,115,185,-1,183};
 for(int i=0;i<6;i++)toaster_actors[i]=(ToasterActor){x[i],y[i],(uint8_t)(1+i%3),(uint8_t)(i%4)};
}
static void toaster_step(void){
 for(int i=0;i<6;i++){ToasterActor*a=&toaster_actors[i];a->x-=a->speed;a->y+=a->speed;a->phase=(a->phase+1)%4;
  if(a->x < -48 || a->y > 244){a->x=220+(i%3)*19;a->y=-30+(i*43)%160;}
 }
}
static void toaster_sprite(GContext*c,const ToasterSprite*s,int x,int y){
 x+=s->ox;y+=s->oy;
 graphics_context_set_fill_color(c,GColorBlack);
 for(int row=0;row<s->height;row++){uint16_t span=s->span[row];if(span)graphics_fill_rect(c,GRect(x+(span&31),y+row,span>>5,1),0,GCornerNone);}
 graphics_context_set_fill_color(c,GColorWhite);
 for(int row=0;row<s->height;row++){
  uint32_t bits=s->white[row];
  for(int col=0;col<s->width;){
   if(!(bits&(1u<<col))){col++;continue;}
   int left=col;while(col<s->width&&(bits&(1u<<col)))col++;
   graphics_fill_rect(c,GRect(x+left,y+row,col-left,1),0,GCornerNone);
  }
 }
}
static void toaster_draw(GContext*c){
 graphics_context_set_fill_color(c,GColorBlack);graphics_fill_rect(c,GRect(0,0,200,228),0,GCornerNone);
 for(int i=0;i<6;i++){
  ToasterActor*a=&toaster_actors[i];
  if(i>=4){toaster_sprite(c,&toaster_bread,a->x,a->y);continue;}
  toaster_sprite(c,toaster_far[a->phase],a->x,a->y);
  toaster_sprite(c,&toaster_chrome,a->x,a->y);
  toaster_sprite(c,toaster_near[a->phase],a->x,a->y);
 }
}
