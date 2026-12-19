#include "pebble.h"
#include <stdio.h>
#include <string.h>
static GRect body(int app){(void)app;return GRect(10,20,172,198);}
static bool inside(GRect r,GPoint p){return p.x>=r.origin.x&&p.y>=r.origin.y&&p.x<r.origin.x+r.size.w&&p.y<r.origin.y+r.size.h;}
static void raise_app(int app){(void)app;}
static void redraw(void){}
static void text(GContext*c,const char*s,GRect r){(void)c;(void)s;(void)r;}
static void button(GContext*c,GRect r,const char*s,bool active){(void)c;(void)r;(void)s;(void)active;}
#include "clock_extras.inc"
int main(void){clock_extras_init();assert(clock_extras_count()==3);assert(!clock_extras_draw(NULL));assert(clock_extras_click(clock_extras_target(1)));assert(clock_page==1&&clock_extras_count()==9&&clock_extras_draw(NULL));assert(clock_extras_click(clock_extras_target(8))&&clock_city==5);assert(clock_extras_back()&&clock_page==0);assert(clock_extras_click(clock_extras_target(2)));assert(clock_extras_click(clock_extras_target(3)));assert(clock_edit==0&&clock_extras_count()==17);assert(clock_extras_click(clock_extras_target(4))&&clock_draft.hour==8);clock_draft.enabled=1;assert(clock_extras_click(clock_extras_target(15)));assert(clock_edit==0&&clock_status[0]);assert(clock_extras_back()&&clock_edit==-1);clock_alarms.ringing=0;assert(clock_extras_count()==2&&clock_extras_draw(NULL));assert(clock_extras_back()&&clock_alarms.ringing==-1);clock_extras_shutdown();puts("clock extras tests passed");}
