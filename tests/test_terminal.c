#include "text_fs.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned char disk[4096][256];
static int sizes[4096], fail = -1;
bool persist_exists(uint32_t k) {
  assert(k < 4096);
  return sizes[k] > 0;
}
int persist_read_data(uint32_t k, void *p, size_t n) {
  assert(k < 4096);
  if (sizes[k] < (int)n && k>=3500)
    return -1;
  if (sizes[k] != (int)n && k<3500)
    return -1;
  memcpy(p, disk[k], n);
  return (int)n;
}
int persist_write_data(uint32_t k, const void *p, size_t n) {
  assert(k < 4096 && n <= 256);
  if (fail == 0)
    return -1;
  if (fail > 0)
    fail--;
  memcpy(disk[k], p, n);
  sizes[k] = (int)n;
  return (int)n;
}
int persist_delete(uint32_t k) {
  if (fail == 0)
    return -1;
  if (fail > 0)
    fail--;
  sizes[k] = 0;
  return 0;
}
static void reset(void) {
  memset(sizes, 0, sizeof(sizes));
  memset(disk, 0, sizeof(disk));
  fail = -1;
}
static void text(TextFS *fs, uint32_t id, const char *want) {
  const char *p;
  assert(tf_content(fs, id, &p) == TF_OK && !strcmp(p, want));
}
static void put32(unsigned char *p, uint32_t v) {
  for (int i = 0; i < 4; i++)
    p[i] = (unsigned char)(v >> (8 * i));
}

#include "terminal.h"
static Terminal term;
static TextFS fs;
static CodeRuntime runtime;
static void date(char*out,size_t n){snprintf(out,n,"25 Dec 2026 10:00 AM\n");}
static void drain(void){unsigned loops=0;while(term.busy){if(term.waiting)term_confirm(&term,true);if(term.pager)term_page(&term);term_step(&term,100);assert(++loops<500);}}
static void command(const char*s){assert(strlen(s)<TERM_INPUT);strcpy(term.input,s);term_submit(&term);drain();}
static void clear_output(void){term.output[0]=0;term.output_len=0;term.truncated=false;}
static void expect(const char*s,const char*answer){clear_output();command(s);if(!strstr(term.output,answer)){fprintf(stderr,"Command %s: got <%s>, wanted <%s>\n",s,term.output,answer);assert(0);}}
static const TextFile* file(const char*p){const TextFile*f=NULL;assert(tf_lookup(&fs,p,&f)==TF_OK);return f;}

static int glyph(char c){(void)c;return 10;}
static void complete(const char *input,const char *want){
 strcpy(term.input,input);term_complete(&term);
 if(strcmp(term.input,want)){fprintf(stderr,"Tab <%s>: got <%s>, wanted <%s>\n",input,term.input,want);assert(0);}
}
static void completion_tests(void){
 reset();tf_init(&fs);term_init(&term,&fs,&runtime,date);
 command("mkdir Work");command("mkdir Workspace");
 uint32_t work=file("Work")->id,id;
 assert(tf_create(&fs,"hello.js","",0,&id)==TF_OK);
 assert(tf_create(&fs,"hello.txt","",0,&id)==TF_OK);
 assert(tf_create(&fs,"hello world.txt","",0,&id)==TF_OK);
 assert(tf_create(&fs,"world.txt","",0,&id)==TF_OK);
 assert(tf_create(&fs,"he's.txt","",0,&id)==TF_OK);
 assert(tf_create(&fs,"hidden.txt","",0,&id)==TF_OK);tf_by_id(&fs,id)->flags=TF_FLAG_TRASH;
 assert(tf_create(&fs,"semi;colon.txt","",0,&id)==TF_OK);
 assert(tf_create_node(&fs,work,TF_TEXT,"note one.txt","",0,&id)==TF_OK);
 fs.cache_id=777;clear_output();
 complete("slee","sleep ");complete("hel","help ");complete("","");
 assert(strstr(term.output,"help")&&strstr(term.output,"mkdir"));clear_output();
 complete("c","c");assert(strstr(term.output,"cat")&&strstr(term.output,"clear"));
 complete("ls | hel","ls | help ");complete("false && pw","false && pwd ");
 complete("echo 'a;b' ; sle","echo 'a;b' ; sleep ");
 complete("cat wor","cat world.txt ");complete("cat hell","cat hello");
 assert(strstr(term.output,"hello.js")&&strstr(term.output,"hello.txt"));
 complete("cat 'hello w","cat hello\\ world.txt ");
 complete("cat Work/no","cat Work/note\\ one.txt ");
 complete("cat /Work/no","cat /Work/note\\ one.txt ");
 complete("cd W","cd Work");complete("cd wor","cd wor");
 complete("cat hid","cat hid");complete("cat missing/no","cat missing/no");
 complete("echo ok > wor","echo ok > world.txt ");complete("> wor","> world.txt ");complete("cd > wor","cd > world.txt ");
 complete("cat he\\'","cat he\\'s.txt ");complete("cat sem","cat semi\\;colon.txt ");
 assert(fs.cache_id==777);
 strcpy(term.input,"cat semi\\;colon.txt ");term_submit(&term);drain();assert(!term.status);
 term.cwd=work;complete("cat no","cat note\\ one.txt ");
 complete("cat ../wor","cat ../world.txt ");term.cwd=0;
 complete("cat World","cat World");complete("echo \\","echo \\");
 memset(term.input,' ',190);term.input[190]='w';term.input[191]=0;
 char before[TERM_INPUT];strcpy(before,term.input);assert(!term_complete(&term)&&!strcmp(before,term.input));
 strcpy(term.input,"he");term.busy=true;assert(!term_complete(&term)&&!strcmp(term.input,"he"));term.busy=false;
 term.repl=true;complete("let n=1;","let n=1;    ");term.repl=false;
 /* Completion uses only the catalog; execution above may invalidate the cache. */
 unsigned seed=19;const char chars[]=" abcdefgh./'\\\";|&><";
 for(int i=0;i<500;i++){
  seed=seed*1664525u+1013904223u;unsigned n=seed%TERM_INPUT;
  for(unsigned j=0;j<n;j++){seed=seed*1664525u+1013904223u;term.input[j]=chars[seed%(sizeof chars-1)];}
  term.input[n]=0;term_complete(&term);assert(strlen(term.input)<TERM_INPUT);
 }
 puts("Tab completion: commands, paths, ambiguity, quotes, operators, bounds and REPL indentation passed.");
}

static void root_destination_tests(void){reset();tf_init(&fs);term_init(&term,&fs,&runtime,date);command("mkdir Work");command("echo Hello > Work/a.txt");uint32_t id=file("Work/a.txt")->id;command("cp Work/a.txt /");assert(!term.status&&file("a.txt")->id!=id);command("rm a.txt");command("mv Work/a.txt /");assert(!term.status&&file("a.txt")->id==id);command("mkdir /");assert(term.status);command("open /");assert(term.open_id==UINT32_MAX);term.open_id=0;}
static void durable_tests(void){
 for(int failures=0;failures<6;failures++){
 reset();tf_init(&fs);term_init(&term,&fs,&runtime,date);command("echo Old > keep.txt");assert(!term.status);uint32_t id=file("keep.txt")->id;
 fail=failures;command("echo Bad > keep.txt");assert(term.status);fail=-1;text(&fs,id,"Old\n");TextFS loaded;tf_init(&loaded);assert(tf_load(&loaded)==TF_OK);text(&loaded,id,"Old\n");
 }
 reset();tf_init(&fs);term_init(&term,&fs,&runtime,date);command("mkdir Work");command("echo Hello > Work/a.txt");command("cp Work/a.txt copy.txt");TextFS loaded;tf_init(&loaded);assert(tf_load(&loaded)==TF_OK);const TextFile*f;assert(tf_lookup(&loaded,"Work/a.txt",&f)==TF_OK);text(&loaded,f->id,"Hello\n");assert(tf_lookup(&loaded,"copy.txt",&f)==TF_OK);text(&loaded,f->id,"Hello\n");
 command("js");command("let saved=42;");command(":save saved.js");tf_init(&loaded);assert(tf_load(&loaded)==TF_OK&&tf_lookup(&loaded,"saved.js",&f)==TF_OK);text(&loaded,f->id,"let saved=42;\n");command(":exit");
 puts("Terminal durable catalog reload and failures during catalog publication preserve original files.");
}
static void boundary_tests(void){
 reset();tf_init(&fs);term_init(&term,&fs,&runtime,date);
 static char full[2049];memset(full,'W',2048);full[2048]=0;uint32_t id;assert(tf_create(&fs,"full.txt",full,2048,&id)==TF_OK);
 expect("cat full.txt | wc -c","2048 ");command("echo too >> full.txt");assert(term.status);text(&fs,id,full);
 term.measure=glyph;term.page_width=30;term.page_lines=2;
 strcpy(term.input,"more full.txt");term_submit(&term);term_step(&term,100);assert(term.pager&&term.page_pos==6);
 unsigned pages=1;while(term.pager){unsigned old=term.page_pos;term_page(&term);assert(term.page_pos>old&&term.page_pos-old<=6);assert(++pages<400);}assert(term.page_pos==2048);drain();assert(!term.status);
 expect("false | echo okay && echo next","okay\nnext\n");
 expect("js 'print(1); print(2);' | head -n 1","1\n");
 command("echo keep > protected.txt");command("js 'for(;;){}' > protected.txt");assert(term.status);text(&fs,file("protected.txt")->id,"keep\n");
 command("js");command("let v=9;");char padding[183];memset(padding,'a',182);padding[0]=padding[1]='/';padding[182]=0;command(padding);unsigned previous=term.source_len;
 assert(previous%256>150);padding[140]=0;strcpy(term.input,padding);fail=1;assert(!term_submit(&term));assert(term.source_len==previous&&!strcmp(term.input,padding));fail=-1;term_submit(&term);drain();expect("v;","9\n");
 command("let f=function(a){");assert(term.multiline);command("return a+1;");assert(term.multiline);command("};");assert(!term.multiline);expect("f(v);","10\n");command(":clear");assert(!term.output_len&&term.repl);expect("v;","9\n");command(":exit");
 expect("help rm","rm [-r]");
 char flags[180]="wc -";memset(flags+4,'c',100);strcpy(flags+104," full.txt");expect(flags,"2048 ");
 command("mkdir A");command("mkdir A/B");command("echo value > A/B/x.txt");
 strcpy(term.input,"rm -r A");term_submit(&term);term_step(&term,100);assert(term.waiting);term_confirm(&term,true);term_step(&term,100);assert(term.remove_mask&&term.busy);term_stop(&term);assert(!term.remove_mask&&!term.busy);assert(tf_lookup(&fs,"A",NULL)==TF_OK);
 command("rm -r A");assert(tf_lookup(&fs,"A",NULL)==TF_NOT_FOUND);
 command("cat missing/../protected.txt");assert(term.status);
 /* Random lexical inputs cannot execute mutations and stay bounded under ASan. */
 unsigned random=7;const char chars[]="ab'\";|&><\\ ()012";
 for(int n=0;n<1500;n++){char input[100]="echo ";unsigned len=(unsigned)n%90;for(unsigned i=0;i<len;i++){random=random*1664525u+1013904223u;input[5+i]=chars[random%(sizeof chars-1)];}input[5+len]=0;strcpy(term.input,input);term_submit(&term);unsigned ticks=0;while(term.busy){if(term.waiting)term_confirm(&term,false);else term_step(&term,100);assert(++ticks<100);} }
 puts("Terminal bounds, exact pagination, pipeline status, staged-write failure, scratch retry and lexical fuzz passed.");
}
int main(void){
 reset();tf_init(&fs);term_init(&term,&fs,&runtime,date);
 expect("echo 'a > b'","a > b\n");
 command("echo Hello > one.txt");assert(!term.status);text(&fs,file("one.txt")->id,"Hello\n");
 command("echo World >> one.txt");text(&fs,file("one.txt")->id,"Hello\nWorld\n");
 expect("cat < one.txt | head -n 1","Hello\n");
 expect("cat one.txt | tail -n 1","World\n");
 expect("cat one.txt | wc -lwc","2 2 12 ");
 expect("head -n 0 one.txt","");assert(!term.status);
 expect("false && echo BAD ; echo GOOD","GOOD\n");assert(!strstr(term.output,"\nBAD\n"));
 expect("true && echo PASS","PASS\n");
 expect("echo 'bad' | | cat","Missing command");
 command("mkdir made ;");assert(tf_lookup(&fs,"made",NULL)==TF_NOT_FOUND);
 command("mkdir Work");command("cp one.txt Work/two.txt");assert(!term.status);text(&fs,file("Work/two.txt")->id,"Hello\nWorld\n");
 command("cd Work");expect("pwd","/Work\n");command("cd");assert(!term.cwd);
 uint32_t id=file("Work/two.txt")->id;command("mv Work/two.txt three.txt");assert(!term.status);assert(file("three.txt")->id==id);
 command("echo Keep > old.txt");fail=0;command("echo Lose > old.txt");assert(term.status);fail=-1;text(&fs,file("old.txt")->id,"Keep\n");
 command("echo Replacement > old.txt");text(&fs,file("old.txt")->id,"Replacement\n");
 command("cat one.txt > one.txt");text(&fs,file("one.txt")->id,"Hello\nWorld\n");
 command("js");assert(term.repl);command("let x=4;");assert(!term.status);expect("x+3;","7\n");
 command("let twice=function(a){return a*2;};");expect("twice(x);","8\n");
 command("for (;;) {}");assert(term.status);expect("x+1;","5\n");
 command(":save session.js");assert(!term.status);assert(file("session.js")->length>0);command(":exit");assert(!term.repl);
 expect("js '2+3;'","5\n");
 expect("more one.txt","World\n");
 strcpy(term.input,"sleep 30 ; echo NEVER");term_submit(&term);term_step(&term,100);assert(term.busy&&term.wait_ms);term_stop(&term);assert(!term.busy&&!term.wait_ms);
 command("rm three.txt old.txt");assert(tf_lookup(&fs,"three.txt",NULL)==TF_NOT_FOUND);assert(tf_lookup(&fs,"old.txt",NULL)==TF_NOT_FOUND);
 command("mkdir Work/Sub");command("cp one.txt Work/Sub/copy.txt");command("rm Work");assert(term.status);command("rm -r Work");assert(!term.status&&tf_lookup(&fs,"Work",NULL)==TF_NOT_FOUND);
 strcpy(term.input,"echo overwrite > one.txt");term_submit(&term);term_step(&term,100);assert(term.waiting);term_confirm(&term,false);text(&fs,file("one.txt")->id,"Hello\nWorld\n");
 expect("date","25 Dec 2026");
 completion_tests();
 durable_tests();
 root_destination_tests();
 boundary_tests();
 printf("Terminal=%zu bytes. Parser, files, streams, chaining, REPL and failures passed.\n",sizeof term);
}
