#include "../src/c/syntax.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void check(const char *s,const char *needle,unsigned role) {
 uint8_t roles[2050]; memset(roles,99,sizeof roles); size_t n=strlen(s); syntax_highlight(s,n,roles+1); assert(roles[0]==99 && roles[n+1]==99);
 size_t off=(size_t)(strstr(s,needle)-s); for(size_t i=0;i<strlen(needle);i++)assert(roles[off+i+1]==role);
}
int main(void) {
 check("let letter=12.5e-2;","let",SYNTAX_KEYWORD);
 check("let letter=12.5e-2;","letter",SYNTAX_DEFAULT);
 check("let letter=12.5e-2;","12.5e-2",SYNTAX_NUMBER);
 check("console.log (2)","log",SYNTAX_FUNCTION);
 check("// let \nprint(1)","// let ",SYNTAX_COMMENT);
 check("/* a\nb */ let","/* a\nb */",SYNTAX_COMMENT);
 check("'a\\'b' + 1","'a\\'b'",SYNTAX_STRING);
 check("let s=\"unterminated\\","\"unterminated\\",SYNTAX_STRING);
 check("/* partial","/* partial",SYNTAX_COMMENT);
 const char *samples[]={"/","'","\"","`","0x","1e+","/*","//","$x(",".5","1e-4"};
 for(size_t j=0;j<sizeof(samples)/sizeof(samples[0]);j++) for(size_t n=0;n<=strlen(samples[j]);n++){uint8_t r[32];syntax_highlight(samples[j],n,r);}
 puts("syntax tests passed");
}
