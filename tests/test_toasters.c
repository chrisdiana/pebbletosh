#include "pebble.h"
#include <stdio.h>
#include <string.h>
#ifndef GCornersAll
#define GCornersAll 15
#endif
static void mono_color(GContext*c,GColor color){(void)c;assert(color==GColorWhite||color==GColorBlack);}
#define graphics_context_set_fill_color mono_color
#define graphics_context_set_stroke_color mono_color
#include "../src/c/toasters.inc"
static void art_valid(const ToasterSprite*s){assert(s->width>0&&s->width<=32&&s->height>0);unsigned white=0,black=0;for(int r=0;r<s->height;r++){unsigned left=s->span[r]&31,count=s->span[r]>>5;assert(left+count<=s->width);uint32_t mask=count==32?UINT32_MAX:count?((1u<<count)-1u)<<left:0;assert(!(s->white[r]&~mask));white+=s->white[r]!=0;black+=(mask&~s->white[r])!=0;}assert(white&&black);}
static uint32_t pose_hash(int phase){uint32_t h=2166136261u;const ToasterSprite*s=toaster_near[phase];for(int y=-8;y<64;y++)for(int x=-8;x<64;x++){int col=x-s->ox,row=y-s->oy;bool white=col>=0&&col<s->width&&row>=0&&row<s->height&&((s->white[row]>>col)&1);h=(h^white)*16777619u;}return h;}
int main(void){art_valid(&toaster_chrome);art_valid(&toaster_bread);for(int p=0;p<4;p++){art_valid(toaster_near[p]);art_valid(toaster_far[p]);}assert(pose_hash(0)!=pose_hash(2));toaster_reset();ToasterActor first[6];memcpy(first,toaster_actors,sizeof first);assert(sizeof toaster_actors<100);toaster_step();for(int i=0;i<6;i++){assert(toaster_actors[i].x==first[i].x-first[i].speed);assert(toaster_actors[i].y==first[i].y+first[i].speed);assert(toaster_actors[i].phase==(first[i].phase+1)%4);}for(int i=0;i<3;i++)toaster_step();for(int i=0;i<6;i++)assert(toaster_actors[i].phase==first[i].phase);toaster_actors[0].x=-1000;toaster_step();assert(toaster_actors[0].x==220);toaster_actors[1].y=1000;toaster_step();assert(toaster_actors[1].y<160);GContext c;toaster_draw(&c);for(int i=0;i<10000;i++)toaster_step();toaster_reset();assert(!memcmp(first,toaster_actors,sizeof first));printf("toasters state=%zu bytes\n",sizeof toaster_actors);}
