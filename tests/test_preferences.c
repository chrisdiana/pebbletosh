#include "../src/c/preferences.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static unsigned char disk[1000][256],raw[3608];static int sizes[1000],fail;static char note[513];static uint8_t paint[3072];
int persist_read_data(uint32_t k,void*out,size_t n){if(!sizes[k])return -1;if(n>(size_t)sizes[k])n=sizes[k];memcpy(out,disk[k],n);return n;}
int persist_write_data(uint32_t k,const void*in,size_t n){if(fail)return -1;memcpy(disk[k],in,n);sizes[k]=n;return n;}
static void put(int at,uint32_t n){for(int i=0;i<4;i++)raw[at+i]=n>>(8*i);}
static void legacy(int v,int bank,int gen){int color=v>=3,n=color?3608:1300,f=color?3593:1289;memset(raw,0,sizeof raw);put(0,v);put(4,gen);memcpy(raw+8,"legacy",7);memset(raw+521,color?0x12:0x55,color?3072:768);raw[f]=3;raw[f+4]=1;if(color){raw[3598]=5;raw[3599]=1;raw[3600]=0x58;raw[3601]=2;raw[3602]=3;raw[3603]=v==5?2:v==6?5:10;}else{raw[1294]=0x58;raw[1295]=2;}uint32_t h=2166136261u;for(int i=0;i<n-4;i++)h=(h^raw[i])*16777619u;put(n-4,h);int base=(color?200:100)+bank*(color?32:16);for(int off=0;off<n;off+=256){int len=n-off;if(len>256)len=256;persist_write_data(base+off/256,raw+off,len);}}
static void checksum_bank(int bank){uint32_t h=2166136261u;for(int j=0;j<28;j++)h=(h^disk[900+bank][j])*16777619u;for(int j=0;j<4;j++)disk[900+bank][28+j]=h>>(8*j);}
static void font_preferences_tests(void){
 memset(sizes,0,sizeof sizes);Prefs p={0},loaded;p.bank=-1;p.speed=p.brush=1;p.terminal_font=1;
 for(int editor=0;editor<2;editor++)for(int terminal=0;terminal<2;terminal++){
  p.editor_font=editor;p.terminal_font=terminal;assert(prefs_save(&p));
  assert(prefs_load(&loaded,note,paint)&&loaded.editor_font==editor&&loaded.terminal_font==terminal);
 }
 int bank=p.bank;disk[900+bank][26]=6;checksum_bank(bank);
 assert(prefs_load(&loaded,note,paint)&&loaded.editor_font==1&&loaded.terminal_font==0);
 Prefs before=loaded;loaded.editor_font=2;before=loaded;assert(!prefs_save(&loaded)&&!memcmp(&loaded,&before,sizeof loaded));
 /* A v11 record may have arbitrary padding in the future font bytes. */
 memset(sizes,0,sizeof sizes);p.bank=-1;p.editor_font=1;p.terminal_font=0;assert(prefs_save(&p));bank=p.bank;
 disk[900+bank][0]=11;disk[900+bank][26]=disk[900+bank][27]=255;checksum_bank(bank);
 assert(prefs_load(&loaded,note,paint)&&loaded.editor_font==0&&loaded.terminal_font==1);
 assert(prefs_save(&loaded)&&disk[900+loaded.bank][0]==14);
 puts("Font preferences: independent choices, v11 defaults, v12 roundtrip and invalid-bank fallback passed.");
}

static void font_size_preferences_tests(void){
 memset(sizes,0,sizeof sizes);Prefs p={0},q;p.bank=-1;p.speed=p.brush=1;p.editor_font=1;
 for(int e=0;e<3;e++)for(int t=0;t<3;t++){
  p.editor_size=e;p.terminal_size=t;assert(prefs_save(&p));
  assert(prefs_load(&q,note,paint)&&q.editor_font==1&&!q.terminal_font&&q.editor_size==e&&q.terminal_size==t);
  assert(disk[900+p.bank][26]==(1|(e<<1))&&disk[900+p.bank][27]==(t<<1));
 }
 int bank=p.bank;disk[900+bank][27]=6;checksum_bank(bank);
 assert(prefs_load(&q,note,paint)&&q.editor_size==2&&q.terminal_size==1);
 q.editor_size=3;Prefs before=q;assert(!prefs_save(&q)&&!memcmp(&q,&before,sizeof q));
 /* v12 had only typeface bits; keep both families and use original sizes. */
 memset(sizes,0,sizeof sizes);p.bank=-1;p.editor_size=p.terminal_size=0;assert(prefs_save(&p));bank=p.bank;disk[900+bank][0]=12;checksum_bank(bank);
 assert(prefs_load(&q,note,paint)&&q.editor_font==1&&!q.terminal_font&&!q.editor_size&&!q.terminal_size);
 puts("Font sizes: independent indices, v12 migration, v13 packed roundtrip and invalid-bank fallback passed.");
}

static void logo_preferences_tests(void){
 memset(sizes,0,sizeof sizes);Prefs p={0},q;p.bank=-1;p.speed=p.brush=1;p.editor_font=1;p.terminal_font=1;p.editor_size=2;p.terminal_size=1;
 for(int mark=0;mark<2;mark++){
  p.circle_mark=mark;assert(prefs_save(&p));assert(prefs_load(&q,note,paint)&&q.circle_mark==mark&&q.editor_size==2&&q.terminal_size==1);
 }
 int bank=p.bank;disk[900+bank][21]=2;checksum_bank(bank);
 assert(prefs_load(&q,note,paint)&&!q.circle_mark);
 q.circle_mark=2;Prefs unchanged=q;assert(!prefs_save(&q)&&!memcmp(&q,&unchanged,sizeof q));
 memset(sizes,0,sizeof sizes);p.bank=-1;p.circle_mark=1;assert(prefs_save(&p));bank=p.bank;disk[900+bank][0]=13;disk[900+bank][21]=255;checksum_bank(bank);
 assert(prefs_load(&q,note,paint)&&!q.circle_mark&&q.editor_font==1&&q.editor_size==2&&q.terminal_size==1);
 puts("Menu icon: v13 migration defaults to Apple, v14 choice persists, invalid banks fall back safely.");
}

int main(void){Prefs p;for(int v=1;v<=8;v++){memset(sizes,0,sizeof sizes);legacy(v,0,3);assert(prefs_load(&p,note,paint)&&p.source_legacy&&p.generation==3);assert(!p.time12&&p.mac_wallpaper==p.pattern);assert(!strcmp(note,"legacy")&&p.double_ms==600);assert(paint[0]==(v>=3?0x12:0x01));assert(p.editor_dark==(v<5?0:v==5?1:v==6?5:10));assert(p.editor_mono==(v==8));assert(prefs_save(&p));note[0]='Q';paint[0]=9;assert(prefs_load(&p,note,paint)&&!p.source_legacy&&note[0]=='Q'&&paint[0]==9);}
memset(sizes,0,sizeof sizes);legacy(8,0,10);legacy(8,1,11);disk[232][12]^=1;assert(prefs_load(&p,note,paint)&&p.generation==10);assert(prefs_save(&p));uint32_t gen=p.generation;p.speed=2;fail=1;assert(!prefs_save(&p)&&p.generation==gen);fail=0;Prefs loaded;assert(prefs_load(&loaded,note,paint)&&loaded.speed==3);assert(prefs_save(&p));assert(prefs_load(&loaded,note,paint)&&loaded.speed==2);disk[901][0]^=1;assert(prefs_load(&loaded,note,paint)&&loaded.speed==3);p.time12=1;assert(prefs_save(&p));assert(prefs_load(&loaded,note,paint)&&loaded.time12);
/* Old v9 padding is ignored even if nonzero and checksum-valid. */
int bank=loaded.bank;disk[900+bank][0]=9;disk[900+bank][24]=1;uint32_t h=2166136261u;for(int j=0;j<28;j++)h=(h^disk[900+bank][j])*16777619u;for(int j=0;j<4;j++)disk[900+bank][28+j]=h>>(8*j);assert(prefs_load(&loaded,note,paint)&&!loaded.time12);
/* Version10 byte25 was padding, even with noise and a valid checksum. */
memset(sizes,0,sizeof sizes);memset(&p,0,sizeof p);p.bank=-1;p.speed=1;p.brush=1;p.pattern=1;p.time12=1;p.mac_wallpaper=2;assert(prefs_save(&p));bank=p.bank;disk[900+bank][0]=10;disk[900+bank][25]=255;h=2166136261u;for(int j=0;j<28;j++)h=(h^disk[900+bank][j])*16777619u;for(int j=0;j<4;j++)disk[900+bank][28+j]=h>>(8*j);assert(prefs_load(&loaded,note,paint)&&loaded.mac_wallpaper==1&&loaded.time12);
for(int wallpaper=0;wallpaper<3;wallpaper++){loaded.mac_wallpaper=wallpaper;assert(prefs_save(&loaded));Prefs check;assert(prefs_load(&check,note,paint)&&check.mac_wallpaper==wallpaper&&check.time12);}
/* Invalid checksum-valid v11 fields fall back to the prior valid bank. */
bank=loaded.bank;disk[900+bank][25]=3;h=2166136261u;for(int j=0;j<28;j++)h=(h^disk[900+bank][j])*16777619u;for(int j=0;j<4;j++)disk[900+bank][28+j]=h>>(8*j);assert(prefs_load(&p,note,paint)&&p.mac_wallpaper==1);
disk[900+bank][25]=2;disk[900+bank][24]=2;h=2166136261u;for(int j=0;j<28;j++)h=(h^disk[900+bank][j])*16777619u;for(int j=0;j<4;j++)disk[900+bank][28+j]=h>>(8*j);assert(prefs_load(&p,note,paint)&&p.mac_wallpaper==1);
Prefs unchanged=p;p.mac_wallpaper=2;unchanged=p;fail=1;assert(!prefs_save(&p)&&!memcmp(&p,&unchanged,sizeof p));fail=0;p.mac_wallpaper=3;unchanged=p;assert(!prefs_save(&p)&&!memcmp(&p,&unchanged,sizeof p));
font_preferences_tests();font_size_preferences_tests();logo_preferences_tests();printf("Prefs=%zu bytes;wire=32 bytes\n",sizeof(Prefs));puts("preferences tests passed");}
