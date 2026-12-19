#include "../src/c/code_runtime.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static CodeRuntime runtime;
static void run(const char *s) {
  cr_start(&runtime,s,strlen(s));
  unsigned steps=0;
  while(cr_step(&runtime)) assert(++steps<100);
}
int main(void) {
  cr_start(&runtime,"print(1); print(2);",19);
  assert(cr_step(&runtime)); assert(!strcmp(runtime.output,"1\n"));
  cr_stop(&runtime); assert(!cr_step(&runtime)); assert(!strcmp(runtime.output,"1\n"));
  run("let x=2; print(x+3); x*4"); assert(!runtime.error); assert(!strcmp(runtime.output,"5\n8\n"));
  run("let f=function(a){return a*2;}; console.log(f(6));"); assert(!runtime.error); assert(!strcmp(runtime.output,"12\n"));
  run("let sum=0; for(let i=0;i<5;i++){sum+=i;} print(sum);"); assert(!runtime.error); assert(!strcmp(runtime.output,"10\n"));
  run("for (;;) {}"); assert(runtime.error); assert(strstr(runtime.output,"operation limit"));
  run("let f=function(){return f();}; f();"); assert(runtime.error); assert(strstr(runtime.output,"stack"));
  run("let x=\"a\"; for(let i=0;i<20;i++){x=x+x;} print(x);"); assert(runtime.error); assert(strstr(runtime.output,"oom"));
  run("let x=;"); assert(runtime.error);
  run("let o={self:null}; o.self=o; print(o);"); assert(!runtime.error); assert(!strcmp(runtime.output,"[object]\n"));
  run("for(let i=0;i<200;i++){print(\"abcdefghijklmnoabcdefghijklmnoabcdefghijklmnoabcdefghijklmnoabcdefghijklmno\");}"); assert(runtime.truncated); assert(strstr(runtime.output,"[output truncated]"));
  run("print(1.25, 2e2, true, null);"); assert(!runtime.error); assert(!strcmp(runtime.output,"1.25 200 true null\n"));
  run("print(7);"); assert(!runtime.error); assert(!strcmp(runtime.output,"7\n"));
  run("gfx.clear(); gfx.rect(1,2,3,4,5); gfx.circle(4,5,6); gfx.line(-2,0,128,96); gfx.text(0,1,\"abcdefghijklmnopqrstuvwxyz\");");
  assert(!runtime.error && runtime.command_count==5);
  assert(runtime.commands[0].color==0 && runtime.commands[1].color==5);
  assert(runtime.commands[2].w==6 && runtime.commands[3].w==128);
  assert(strlen(runtime.commands[4].text)==23);
  run("gfx.rect(1,2,-1,4);");assert(runtime.error);
  run("gfx.rect(1e400,2,1,4);");assert(runtime.error);
  run("gfx.clear(11);");assert(runtime.error);
  run("gfx.text(0,0,42);");assert(runtime.error);
  char many[1024]="";for(int i=0;i<33;i++)strcat(many,"gfx.rect(0,0,1,1);");run(many);assert(runtime.error && runtime.command_count==32);
  const char *animation="let t=0; let frame=function(){gfx.clear(); gfx.rect(t%100,1,4,4); t++; if(t===1000){gfx.stop();}}; gfx.start();";
  cr_start(&runtime,animation,strlen(animation));
  unsigned frames=0;while(cr_step(&runtime))assert(++frames<1010);
  assert(!runtime.error && !runtime.animating && runtime.command_count==2 && frames>=1000);
  cr_start(&runtime,"gfx.start();",12);assert(cr_step(&runtime));assert(!cr_step(&runtime));assert(runtime.error && !runtime.animating);
  const char *badframe="let frame=function(){for(;;){}}; gfx.start();";
  cr_start(&runtime,badframe,strlen(badframe));while(!runtime.script_done)cr_step(&runtime);
  assert(!cr_step(&runtime) && runtime.error);
  run("gfx.rect(1,1,2,2);");cr_stop(&runtime);assert(runtime.command_count==1);
  run("print(1);");assert(runtime.command_count==0);
  printf("CodeRuntime=%zu command=%zu\n",sizeof(CodeRuntime),sizeof(CRGfxCommand));
  puts("runtime tests passed");
}
