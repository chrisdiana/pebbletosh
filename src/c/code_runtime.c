#include "code_runtime.h"
#include "vendor/elk.h"
#include <string.h>
#include <math.h>
static void append(CodeRuntime *r, const char *s, size_t n) {
  static const char notice[] = "\n[output truncated]\n";
  if (r->truncated) return;
  size_t available = sizeof(r->output) - 1 - r->output_len;
  if (n > available) {
    size_t reserve = sizeof(notice)-1;
    size_t keep = sizeof(r->output)-1-reserve;
    if (r->output_len > keep) r->output_len = keep;
    else { size_t take = keep-r->output_len; if (take > n) take=n;
      memcpy(r->output+r->output_len,s,take); r->output_len+=take; }
    memcpy(r->output+r->output_len,notice,reserve); r->output_len+=reserve;
    r->truncated=true;
  } else { memcpy(r->output+r->output_len,s,n); r->output_len+=n; }
  r->output[r->output_len]=0;
}
static void value(CodeRuntime *r, jsval_t v) {
  int type=js_type(v);
  if (type==JS_STR) { size_t n=0; const char *s=js_getstr(r->js,v,&n); append(r,s,n); }
  else { const char *s=type==JS_PRIV ? "[object]" : js_str(r->js,v); append(r,s,strlen(s)); }
}
static jsval_t print_value(struct js *js, jsval_t *args, int count) {
  CodeRuntime *r=js_getuserdata(js);
  for (int i=0;i<count;i++) { if(i) append(r," ",1); value(r,args[i]); }
  append(r,"\n",1); return js_mkundef();
}
static bool number(jsval_t v,int low,int high,int16_t *out) {
  if(js_type(v)!=JS_NUM)return false;
  double n=js_getnum(v);if(!isfinite(n)||n<low||n>high)return false;
  *out=(int16_t)n;return true;
}
static jsval_t draw(struct js *js,jsval_t *a,int count,int type) {
  CodeRuntime *r=js_getuserdata(js); CRGfxCommand c;
  memset(&c,0,sizeof(c));c.type=(uint8_t)type;c.color=type==CR_GFX_CLEAR?0:1;
  int expected=type==CR_GFX_CLEAR?0:(type==CR_GFX_CIRCLE||type==CR_GFX_TEXT)?3:4;
  if(count<expected||count>expected+1)return js_mkerr(js,"gfx argument count");
  if(type!=CR_GFX_CLEAR) {
    if(!number(a[0],-256,256,&c.x)||!number(a[1],-256,256,&c.y))return js_mkerr(js,"gfx coordinate range");
    if(type==CR_GFX_TEXT) {
      if(js_type(a[2])!=JS_STR)return js_mkerr(js,"gfx text needs string");
      size_t length;const char *text=js_getstr(js,a[2],&length);
      if(length>CR_GFX_TEXT_MAX)length=CR_GFX_TEXT_MAX;
      memcpy(c.text,text,length);c.text[length]=0;
    } else {
      int low=type==CR_GFX_LINE?-256:0;
      if(!number(a[2],low,256,&c.w))return js_mkerr(js,"gfx size range");
      if(type!=CR_GFX_CIRCLE&&!number(a[3],low,256,&c.h))return js_mkerr(js,"gfx size range");
    }
  }
  if(count>expected){int16_t color;if(!number(a[expected],0,10,&color))return js_mkerr(js,"gfx color range");c.color=(uint8_t)color;}
  if(type==CR_GFX_CLEAR)r->command_count=0;
  if(r->command_count>=CR_GFX_MAX)return js_mkerr(js,"gfx command limit");
  r->commands[r->command_count++]=c;r->scene_revision++;return js_mkundef();
}
#define DRAW_FN(name,type) static jsval_t name(struct js *js,jsval_t *a,int n){return draw(js,a,n,type);}
DRAW_FN(gfx_clear,CR_GFX_CLEAR)
DRAW_FN(gfx_rect,CR_GFX_RECT)
DRAW_FN(gfx_circle,CR_GFX_CIRCLE)
DRAW_FN(gfx_line,CR_GFX_LINE)
DRAW_FN(gfx_text,CR_GFX_TEXT)
static jsval_t gfx_start(struct js *js,jsval_t *a,int n) {
  (void)a;if(n)return js_mkerr(js,"gfx.start takes no args");
  ((CodeRuntime *)js_getuserdata(js))->animating=true;return js_mkundef();
}
static jsval_t gfx_stop(struct js *js,jsval_t *a,int n) {
  (void)a;if(n)return js_mkerr(js,"gfx.stop takes no args");
  ((CodeRuntime *)js_getuserdata(js))->animating=false;return js_mkundef();
}
void cr_start(CodeRuntime *r, const char *source, size_t length) {
  memset(r,0,sizeof(*r));
  r->js=js_create(r->heap.bytes,sizeof(r->heap.bytes));
  if (!r->js) { r->error=true; return; }
  js_setuserdata(r->js,r);
#if defined(__arm__) || defined(__thumb__)
  /* Native Emery app stack is4096 bytes; reserve1296 for dispatch/callbacks.
   * https://github.com/coredevices/PebbleOS/blob/main/pebble/src/process_management/app_manager.c */
  js_setmaxcss(r->js,2800);
#else
  /* Host sanitizers use substantially larger C frames. */
  js_setmaxcss(r->js,131072);
#endif
  js_set(r->js,js_glob(r->js),"print",js_mkfun(print_value));
  jsval_t console=js_mkobj(r->js);
  js_set(r->js,console,"log",js_mkfun(print_value));
  js_set(r->js,js_glob(r->js),"console",console);
  jsval_t gfx=js_mkobj(r->js);
  js_set(r->js,gfx,"clear",js_mkfun(gfx_clear));
  js_set(r->js,gfx,"rect",js_mkfun(gfx_rect));
  js_set(r->js,gfx,"circle",js_mkfun(gfx_circle));
  js_set(r->js,gfx,"line",js_mkfun(gfx_line));
  js_set(r->js,gfx,"text",js_mkfun(gfx_text));
  js_set(r->js,gfx,"start",js_mkfun(gfx_start));
  js_set(r->js,gfx,"stop",js_mkfun(gfx_stop));
  js_set(r->js,js_glob(r->js),"gfx",gfx);
  js_begin(r->js,source,length); r->running=true;
}
bool cr_step(CodeRuntime *r) {
  if (!r->running) return false;
  bool frame=r->script_done;
  if(frame)js_begin(r->js,"frame();",8);
  bool done=false;jsval_t v=js_step(r->js,&done);
  if(js_type(v)==JS_ERR){r->error=true;r->animating=false;value(r,v);append(r,"\n",1);}
  else if(done&&!frame&&js_type(v)!=JS_UNDEF){value(r,v);append(r,"\n",1);}
  if(done)r->script_done=true;
  r->running=!r->error&&(!r->script_done||r->animating);return r->running;
}
void cr_stop(CodeRuntime *r){r->running=false;r->animating=false;}

void cr_continue(CodeRuntime*r,const char*s,size_t n){
 if(!r->js){cr_start(r,s,n);return;}
 r->output_len=0;r->output[0]=0;r->error=r->truncated=r->script_done=r->animating=false;r->command_count=0;
 js_repl_begin(r->js,s,n);r->running=true;
}
