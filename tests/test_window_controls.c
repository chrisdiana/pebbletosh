#include "pebble.h"
#include <string.h>
#include <stdio.h>
#define N 8
#define THEME_MACOS9 1
static int theme;
static GRect frames[N];static GPoint mouse;static int text_view=2,finder_scroll,scroll,output_scroll,active=2,closed;static bool fail_close;static char note[2049];static bool code_output_view;static struct {char output[1024];}code_runtime;
static GRect body(int app){GRect f=frames[app];return GRect(f.origin.x+4,f.origin.y+20,f.size.w-8,f.size.h-24);}
static GRect note_area(void){GRect b=body(text_view);return GRect(b.origin.x+2,b.origin.y+20,b.size.w-4,b.size.h-22);}
static int finder_count(void){return 30;}static int finder_visible(void){return 4;}
static int note_height(void){return 14;}
static int note_advance(char c){(void)c;return 6;}
static int note_next_line(int index){int used=0,width=note_area().size.w;while(note[index]){if(note[index]=='\n')return index+1;if(used+6>width)return index;used+=6;index++;}return index;}

static int top(void){return active;}static void raise_app(int app){active=app;}static void close_app(void){if(!fail_close)closed++;}
static void redraw(void){}
static bool inside(GRect r,GPoint p){return p.x>=r.origin.x&&p.y>=r.origin.y&&p.x<r.origin.x+r.size.w&&p.y<r.origin.y+r.size.h;}
static GColor panel_colors[4];static bool panel_bevels[4];static int panels;
static void panel(GContext*c,GRect r,GColor color,bool bevel){(void)c;(void)r;if(panels<4){panel_colors[panels]=color;panel_bevels[panels]=bevel;}panels++;}
#include "window_controls.inc"
static GPoint center(GRect r){return GPoint(r.origin.x+r.size.w/2,r.origin.y+r.size.h/2);}
int main(void){for(int i=0;i<N;i++)frames[i]=wg_resize(i,GRect(10,25,180,198),180,198);GRect initial=frames[2];assert(window_control_click(2,center(wg_zoom(frames[2]))));assert(frames[2].size.w==200&&window_zoom[2]);assert(window_control_click(2,center(wg_zoom(frames[2]))));assert(!memcmp(&frames[2],&initial,sizeof initial));fail_close=true;assert(window_control_click(2,center(wg_close(frames[2]))));assert(!closed);fail_close=false;window_control_click(2,center(wg_close(frames[2])));assert(closed==1);
mouse=center(wg_grip(frames[2]));assert(window_hold_control(2));mouse.x-=100;mouse.y-=100;assert(window_motion_control());assert(frames[2].size.w==150&&frames[2].size.h==150);window_cancel_control();assert(!window_motion_control());GRect bar=window_scrollbar(0);mouse=GPoint(bar.origin.x+2,bar.origin.y+bar.size.h-1);assert(window_control_click(0,mouse)&&finder_scroll==26);assert(window_hold_control(0));mouse.y=bar.origin.y;assert(window_motion_control()&&finder_scroll==0);window_cancel_control();memset(note,'x',1000);note[1000]=0;bar=window_scrollbar(2);assert(window_control_click(2,GPoint(bar.origin.x+1,bar.origin.y+bar.size.h-1)));assert(scroll>0);int total,visible,offset;
memset(note,'\n',200);note[200]=0;scroll=0;window_scroll_info(2,&total,&visible,&offset);assert(total==201&&total>visible);
bar=window_scrollbar(2);window_scroll_to(2,bar.origin.y+bar.size.h);window_scroll_info(2,&total,&visible,&offset);assert(offset==total-visible&&scroll==offset);
strcpy(note,"fits");scroll=0;window_scroll_info(2,&total,&visible,&offset);assert(total==1&&total<=visible);
memset(note,'x',200);note[200]=0;frames[2].size.w=150;window_scroll_info(2,&total,&visible,&offset);int narrow=total;frames[2].size.w=200;window_scroll_info(2,&total,&visible,&offset);assert(total<narrow);
code_output_view=true;memset(code_runtime.output,'\n',200);code_runtime.output[200]=0;output_scroll=0;window_scroll_info(5,&total,&visible,&offset);assert(total==201);bar=window_scrollbar(5);window_scroll_to(5,bar.origin.y+bar.size.h);window_scroll_info(5,&total,&visible,&offset);assert(offset==total-visible&&output_scroll==offset);
theme=THEME_MACOS9;panels=0;window_draw_controls(NULL,2);assert(panels==2&&panel_colors[0]==GColorLightGray&&panel_colors[1]==GColorLightGray&&panel_bevels[0]&&panel_bevels[1]);
theme=0;panels=0;window_draw_controls(NULL,2);assert(panels==2&&panel_colors[0]==GColorWhite&&panel_colors[1]==GColorWhite&&!panel_bevels[0]&&!panel_bevels[1]);
window_draw_scrollbar(NULL,2);/* Double-tap latch survives Liftoff's generic drag cancellation. */
frames[2]=wg_resize(2,GRect(0,18,170,170),170,170);GPoint grip=center(wg_grip(frames[2]));mouse=grip;assert(window_control_action(2,grip,true)&&resize_latched_app==2);window_cancel_control();assert(resize_latched_app==2);mouse=GPoint(grip.x+1000,grip.y+1000);assert(window_motion_control());assert(frames[2].size.w==200&&frames[2].size.h==210);int closes=closed;assert(window_control_action(2,center(wg_close(frames[2])),false)&&closed==closes);assert(window_control_action(-1,GPoint(100,100),true)&&resize_latched_app==-1);assert(!window_motion_control());
/* Zoom's first tap acts; its double-tap second event does not flip back. */
window_zoom[2]=false;GRect before=frames[2];window_control_action(2,center(wg_zoom(frames[2])),false);assert(window_zoom[2]);window_control_action(2,center(wg_zoom(frames[2])),true);assert(window_zoom[2]);window_zoom_toggle(2);assert(!window_zoom[2]&&!memcmp(&frames[2],&before,sizeof before));
mouse=center(wg_grip(frames[2]));assert(window_control_action(2,mouse,true));window_mode_cancel();assert(resize_latched_app==-1&&resize_app==-1&&scroll_app==-1);assert(window_hold_control(2));mouse=GPoint(-1000,-1000);assert(window_motion_control());assert(frames[2].size.w==150&&frames[2].size.h==150);window_cancel_control();
puts("window controls tests passed");}
