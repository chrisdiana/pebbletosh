#include "window_geometry.h"
static int clamp_value(int x,int low,int high){return x<low?low:x>high?high:x;}
GSize wg_minimum(int app){static const int16_t sizes[8][2]={{150,132},{162,184},{150,150},{150,148},{176,180},{150,150},{172,198},{170,198}};if(app<0||app>7)app=0;return (GSize){.w=sizes[app][0],.h=sizes[app][1]};}
GRect wg_resize(int app,GRect frame,int width,int height){GSize minimum=wg_minimum(app);width=clamp_value(width,minimum.w,200);height=clamp_value(height,minimum.h,210);return GRect(clamp_value(frame.origin.x,0,200-width),clamp_value(frame.origin.y,18,228-height),width,height);}
GRect wg_close(GRect f){return GRect(f.origin.x+2,f.origin.y+1,18,16);}
GRect wg_zoom(GRect f){return GRect(f.origin.x+f.size.w-20,f.origin.y+1,18,16);}
GRect wg_grip(GRect f){return GRect(f.origin.x+f.size.w-12,f.origin.y+f.size.h-12,11,11);}
GRect wg_maximize(void){return GRect(0,18,200,210);}
GRect wg_scrollbar(GRect v){int width=v.size.w<8?v.size.w:8;if(width<0)width=0;return GRect(v.origin.x+v.size.w-width,v.origin.y,width,v.size.h<0?0:v.size.h);}
GRect wg_thumb(GRect bar,int total,int visible,int offset){
 int height=bar.size.h;if(height<=0)return GRect(bar.origin.x,bar.origin.y,bar.size.w,0);
 if(total<=0||visible>=total)return bar;
 visible=clamp_value(visible,0,total);int thumb=(int)((int64_t)height*visible/total);thumb=clamp_value(thumb,height<12?height:12,height);
 int maximum=total-visible;offset=clamp_value(offset,0,maximum);int y=maximum?(int)((int64_t)(height-thumb)*offset/maximum):0;
 return GRect(bar.origin.x,bar.origin.y+y,bar.size.w,thumb);
}
int wg_scroll_offset(GRect bar,int total,int visible,int mouse_y){
 if(total<=0||visible>=total||bar.size.h<=0)return 0;
 visible=clamp_value(visible,0,total);GRect thumb=wg_thumb(bar,total,visible,0);int travel=bar.size.h-thumb.size.h;
 if(travel<=0)return 0;
 /* Pointer positions correspond to the thumb centre; dragging to either end
  * reaches exact offset bounds, including a minimum-size thumb. */
 int relative=clamp_value(mouse_y-bar.origin.y-thumb.size.h/2,0,travel);
 return (int)((int64_t)relative*(total-visible)/travel);
}
