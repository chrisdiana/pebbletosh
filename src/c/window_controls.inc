#include "window_geometry.h"
static GRect window_restore[N];
static bool window_zoom[N];
static int resize_app=-1,scroll_app=-1;
static int resize_latched_app=-1;
static GPoint resize_anchor;
static GRect resize_frame;
static GRect window_scrollbar(int app){GRect b=body(app);if(app==0)return GRect(b.origin.x+b.size.w-8,b.origin.y+24,8,b.size.h>36?b.size.h-36:0);int saved=text_view;text_view=app;GRect area=note_area();text_view=saved;return GRect(b.origin.x+b.size.w-8,area.origin.y,8,area.size.h>8?area.size.h-8:0);}
static int window_next_line(int app,const char *text,int start,int width){
 if(!(app==5&&code_output_view)){int next=note_next_line(start);return next>start?next:text[start]?start+1:start;}
 int index=start,used=0;
 while(text[index]){if(text[index]=='\n')return index+1;int advance=note_advance(text[index]);if(used+advance>width)return index>start?index:index+1;used+=advance;index++;}return index;
}
static void window_scroll_info(int app,int *total,int *visible,int *offset){
 if(app==0){*total=finder_count();*visible=finder_visible();*offset=finder_scroll;return;}
 int saved=text_view;text_view=app;GRect area=note_area();const char *text=app==5&&code_output_view?code_runtime.output:note;
 int length=(int)strlen(text),byte=app==5&&code_output_view?output_scroll:scroll,start=0;
 *total=1;*offset=0;*visible=(area.size.h-(app==5&&code_output_view?19:0))/note_height();if(*visible<1)*visible=1;
 while(start<length){int next=window_next_line(app,text,start,area.size.w);if(next>=length&&text[length-1]!='\n')break;if(next<=byte)(*offset)++;(*total)++;start=next;}
 text_view=saved;
}
static void window_scroll_to(int app,int y){
 int total,visible,offset;window_scroll_info(app,&total,&visible,&offset);offset=wg_scroll_offset(window_scrollbar(app),total,visible,y);
 if(app==0)finder_scroll=offset;
 else {int saved=text_view;text_view=app;GRect area=note_area();const char *text=app==5&&code_output_view?code_runtime.output:note;int start=0;while(offset-->0&&text[start])start=window_next_line(app,text,start,area.size.w);if(app==5&&code_output_view)output_scroll=start;else scroll=start;text_view=saved;}redraw();
}
static void window_draw_controls(GContext*c,int app){
 GRect f=frames[app],close=wg_close(f),zoom=wg_zoom(f),grip=wg_grip(f);
 GRect cb=GRect(close.origin.x+3,close.origin.y+2,12,12),zb=GRect(zoom.origin.x+3,zoom.origin.y+2,12,12);
 GColor control_fill=theme==THEME_MACOS9?GColorLightGray:GColorWhite;
 panel(c,cb,control_fill,theme==THEME_MACOS9);panel(c,zb,control_fill,theme==THEME_MACOS9);
 graphics_context_set_stroke_color(c,GColorBlack);graphics_draw_rect(c,GRect(zb.origin.x+3,zb.origin.y+3,8,8));graphics_draw_line(c,GPoint(zb.origin.x+3,zb.origin.y+4),GPoint(zb.origin.x+10,zb.origin.y+4));
 if(resize_latched_app==app){panel(c,grip,theme==THEME_MACOS9?GColorCobaltBlue:GColorBlack,false);graphics_context_set_stroke_color(c,GColorWhite);}
 for(int i=0;i<3;i++)graphics_draw_line(c,GPoint(grip.origin.x+3+i*3,grip.origin.y+10),GPoint(grip.origin.x+10,grip.origin.y+3+i*3));
}
static void window_draw_scrollbar(GContext*c,int app){if(app!=0&&app!=2&&app!=5)return;GRect bar=window_scrollbar(app);int total,visible,offset;window_scroll_info(app,&total,&visible,&offset);panel(c,bar,GColorWhite,false);GRect thumb=wg_thumb(bar,total,visible,offset);panel(c,thumb,theme==THEME_MACOS9?GColorLightGray:GColorBlack,theme==THEME_MACOS9);}
static void window_zoom_toggle(int app){if(app<0||app>=N)return;if(window_zoom[app])frames[app]=wg_resize(app,window_restore[app],window_restore[app].size.w,window_restore[app].size.h);else{window_restore[app]=frames[app];frames[app]=wg_maximize();}window_zoom[app]=!window_zoom[app];redraw();}
static bool window_control_action(int app,GPoint point,bool dbl){
 if(resize_latched_app>=0){if(dbl){resize_latched_app=-1;resize_app=scroll_app=-1;redraw();}return true;}
 if(app<0||app>=N)return false;
 if(dbl&&inside(wg_grip(frames[app]),point)){resize_latched_app=app;resize_app=scroll_app=-1;resize_anchor=point;resize_frame=frames[app];window_zoom[app]=false;redraw();return true;}
 if(inside(wg_close(frames[app]),point)){if(top()!=app)raise_app(app);close_app();return true;}
 if(inside(wg_zoom(frames[app]),point)){if(!dbl)window_zoom_toggle(app);return true;}
 if((app==0||app==2||app==5)&&inside(window_scrollbar(app),point)){window_scroll_to(app,point.y);return true;}return false;
}
static bool window_control_click(int app,GPoint point){return window_control_action(app,point,false);}
static bool window_hold_control(int app){if(resize_latched_app>=0)return true;if(app<0||app>=N)return false;if(inside(wg_grip(frames[app]),mouse)){resize_app=app;scroll_app=-1;resize_anchor=mouse;resize_frame=frames[app];window_zoom[app]=false;return true;}if((app==0||app==2||app==5)&&inside(window_scrollbar(app),mouse)){scroll_app=app;resize_app=-1;window_scroll_to(app,mouse.y);return true;}return false;}
static bool window_motion_control(void){int app=resize_latched_app>=0?resize_latched_app:resize_app;if(app>=0){frames[app]=wg_resize(app,resize_frame,resize_frame.size.w+mouse.x-resize_anchor.x,resize_frame.size.h+mouse.y-resize_anchor.y);redraw();return true;}if(scroll_app>=0){window_scroll_to(scroll_app,mouse.y);return true;}return false;}
static void window_cancel_control(void){resize_app=scroll_app=-1;}

static void window_mode_cancel(void){resize_latched_app=-1;window_cancel_control();redraw();}
