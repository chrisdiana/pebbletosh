#include "preferences.h"
#include <string.h>
#include <stddef.h>
#ifdef PREFS_TEST
int persist_read_data(uint32_t,void *,size_t);
int persist_write_data(uint32_t,const void *,size_t);
#else
#include <pebble.h>
#endif
#define WIRE 32
static uint32_t get32(const uint8_t *b){return (uint32_t)b[0]|(uint32_t)b[1]<<8|(uint32_t)b[2]<<16|(uint32_t)b[3]<<24;}
static void put32(uint8_t*b,uint32_t n){for(int i=0;i<4;i++)b[i]=(uint8_t)(n>>(8*i));}
static uint32_t hash(const uint8_t*b,size_t n,uint32_t h){while(n--)h=(h^*b++)*16777619u;return h;}
static void normalize(Prefs *p){p->speed=p->speed<1?1:p->speed>3?3:p->speed;p->pattern%=2;p->haptic=!!p->haptic;p->trash&=3;p->theme=p->theme==1;p->ink=p->ink<11?p->ink:1;p->brush=(p->brush==1||p->brush==2||p->brush==3||p->brush==5)?p->brush:1;p->editor_dark=p->editor_dark<11?p->editor_dark:0;p->editor_mono=p->editor_mono==1;p->time12=p->time12==1;p->editor_font=p->editor_font==1;p->terminal_font=p->terminal_font==1;p->editor_size=p->editor_size<3?p->editor_size:0;p->terminal_size=p->terminal_size<3?p->terminal_size:0;p->double_ms=p->double_ms==250?250:p->double_ms==600?600:400;}
static bool read9(int bank,Prefs *p){uint8_t b[WIRE];if(persist_read_data(900+bank,b,WIRE)!=WIRE||(get32(b)<9||get32(b)>14)||get32(b+28)!=hash(b,28,2166136261u))return false;if(get32(b)>=11&&(b[24]>1||b[25]>2))return false;if(get32(b)==12&&(b[26]>1||b[27]>1))return false;if(get32(b)>=13&&(b[26]>5||b[27]>5))return false;if(get32(b)==14&&b[21]>1)return false;memset(p,0,sizeof(*p));p->generation=get32(b+4);p->active_paint_id=get32(b+8);p->speed=b[12];p->pattern=b[13];p->haptic=b[14];p->trash=b[15];p->theme=b[16];p->ink=b[17];p->brush=b[18];p->editor_dark=b[19];p->editor_mono=b[20];p->double_ms=b[22]|(uint16_t)b[23]<<8;p->time12=get32(b)>=10&&b[24]==1;p->mac_wallpaper=get32(b)>=11?b[25]:p->pattern%2;p->editor_font=get32(b)>=12?(b[26]&1):0;p->terminal_font=get32(b)>=12?(b[27]&1):1;p->circle_mark=get32(b)==14?b[21]:0;p->editor_size=get32(b)>=13?b[26]>>1:0;p->terminal_size=get32(b)>=13?b[27]>>1:0;p->bank=bank;normalize(p);return true;}
/* Fixed ARM ABI legacy offsets: v1/2 size1300 hash1296, v3..8
 * size3608 hash3604. Padding bytes participated in the original checksum. */
static bool legacy_valid(int base,bool color,uint32_t *version,uint32_t *gen){
 uint8_t b[256];unsigned total=color?3608:1300,hash_at=total-4;uint32_t h=2166136261u,stored=0;
 for(unsigned off=0;off<total;off+=256){unsigned n=total-off;if(n>256)n=256;if(persist_read_data(base+off/256,b,n)!=(int)n)return false;
  if(!off){*version=get32(b);*gen=get32(b+4);if(color?(*version<3||*version>8):(*version<1||*version>2))return false;}
  for(unsigned i=0;i<n;i++){
   unsigned at=off+i;if(at<hash_at)h=(h^b[i])*16777619u;else stored|=(uint32_t)b[i]<<(8*(at-hash_at));
   if(color&&at>=521&&at<3593&&((b[i]&15)>=11||(b[i]>>4)>=11))return false;
   if(color&&at==3598&&b[i]>=11)return false;
   if(color&&at==3602&&*version!=3&&b[i]!=1&&b[i]!=2&&b[i]!=3&&b[i]!=5)return false;
  }
 }return h==stored;
}
static bool range(int base,unsigned at,void *out,unsigned count){uint8_t b[256];uint8_t *dest=out;while(count){unsigned inner=at%256,take=256-inner;if(take>count)take=count;int n=persist_read_data(base+at/256,b,256);if(n<(int)(inner+take))return false;memcpy(dest,b+inner,take);at+=take;dest+=take;count-=take;}return true;}
bool prefs_load(Prefs *p,char note[513],uint8_t paint[3072]){
 Prefs a,b;bool va=read9(0,&a),vb=read9(1,&b);if(va||vb){*p=vb&&(!va||b.generation>a.generation)?b:a;return true;}
 memset(p,0,sizeof(*p));p->bank=-1;p->terminal_font=1;p->speed=1;p->ink=1;p->brush=1;p->double_ms=400;
 int selected=-1;bool color=false;uint32_t best=0,version=0;
 for(int kind=1;kind>=0&&selected<0;kind--){for(int bank=0;bank<2;bank++){uint32_t v,g;int base=(kind?200:100)+bank*(kind?32:16);if(legacy_valid(base,kind!=0,&v,&g)&&(selected<0||g>best)){selected=base;color=kind!=0;best=g;version=v;}}}
 if(selected<0)return false;
 uint8_t fields[12]={0};unsigned start=color?3593:1289;
 if(!range(selected,8,note,513)||!range(selected,start,fields,color?11:7))return false;
 note[512]=0;
 if(color){if(!range(selected,521,paint,3072))return false;}
 else {uint8_t packed[256];for(unsigned off=0;off<768;off+=256){if(!range(selected,521+off,packed,256))return false;for(unsigned i=0;i<256;i++){unsigned at=(off+i)*4;for(unsigned j=0;j<4;j++)paint[at+j]=((packed[i]>>(j*2))&1)|(((packed[i]>>(j*2+1))&1)<<4);}}}
 p->generation=best;p->source_legacy=true;p->mac_wallpaper=fields[1]%2;p->speed=fields[0];p->pattern=fields[1];p->haptic=fields[2];p->trash=fields[3];p->theme=version==1?0:fields[4];
 if(color){p->ink=fields[5];p->editor_mono=version>=8&&fields[6]==1;p->double_ms=fields[7]|(uint16_t)fields[8]<<8;p->brush=version==3?1:fields[9];p->editor_dark=version<5?0:version==5?!!fields[10]:fields[10]<(version==6?6:11)?fields[10]:0;}
 else p->double_ms=fields[5]|(uint16_t)fields[6]<<8;
 normalize(p);return true;
}
bool prefs_save(Prefs *p){if(p->mac_wallpaper>2||p->time12>1||p->editor_font>1||p->terminal_font>1||p->editor_size>2||p->terminal_size>2||p->circle_mark>1)return false;uint8_t b[WIRE]={0};Prefs next=*p;normalize(&next);next.generation++;int bank=p->bank==0?1:0;put32(b,14);put32(b+4,next.generation);put32(b+8,next.active_paint_id);b[12]=next.speed;b[13]=next.pattern;b[14]=next.haptic;b[15]=next.trash;b[16]=next.theme;b[17]=next.ink;b[18]=next.brush;b[19]=next.editor_dark;b[20]=next.editor_mono;b[21]=next.circle_mark;b[24]=next.time12;b[25]=next.mac_wallpaper;b[26]=next.editor_font|(next.editor_size<<1);b[27]=next.terminal_font|(next.terminal_size<<1);b[22]=(uint8_t)next.double_ms;b[23]=(uint8_t)(next.double_ms>>8);put32(b+28,hash(b,28,2166136261u));if(persist_write_data(900+bank,b,WIRE)!=WIRE)return false;Prefs verify;if(!read9(bank,&verify)||verify.generation!=next.generation)return false;*p=verify;return true;}
