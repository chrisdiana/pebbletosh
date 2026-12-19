#include "render_plan.h"
static int maximum(int a,int b){return a>b?a:b;}
static int minimum(int a,int b){return a<b?a:b;}
static bool same(GRect a,GRect b){return a.origin.x==b.origin.x&&a.origin.y==b.origin.y&&a.size.w==b.size.w&&a.size.h==b.size.h;}
static bool contains_bounds(GRect outer,int left,int top,int right,int bottom){return outer.size.w>0&&outer.size.h>0&&outer.origin.x<=left&&outer.origin.y<=top&&(int)outer.origin.x+outer.size.w>=right&&(int)outer.origin.y+outer.size.h>=bottom;}
bool render_window_covered(const GRect *frames,const int *stack,int count,int index,GRect screen){
 if(!frames||!stack||index<0||index>=count)return false;
 GRect lower=frames[stack[index]];
 /* Conservative bounding rectangle includes the2px right/bottom shadow. */
 int left=maximum(lower.origin.x,screen.origin.x),top=maximum(lower.origin.y,screen.origin.y);
 int right=minimum((int)lower.origin.x+lower.size.w+2,(int)screen.origin.x+screen.size.w);
 int bottom=minimum((int)lower.origin.y+lower.size.h+2,(int)screen.origin.y+screen.size.h);
 if(right<=left||bottom<=top)return true;
 for(int i=index+1;i<count;i++){GRect higher=frames[stack[i]];if(same(lower,higher)||contains_bounds(higher,left,top,right,bottom))return true;}
 return false;
}
bool render_desktop_covered(const GRect *frames,const int *stack,int count,GRect screen,int menu_height){
 if(!frames||!stack)return false;
 int top=screen.origin.y+maximum(menu_height,0),bottom=screen.origin.y+screen.size.h;
 if(top>=bottom)return true;
 for(int i=0;i<count;i++)if(contains_bounds(frames[stack[i]],screen.origin.x,top,screen.origin.x+screen.size.w,bottom))return true;
 return false;
}
