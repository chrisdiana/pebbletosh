#include "../src/c/text_edit.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static TextEditMemory m;
static char text[2049];
int main(void){int caret=0,a,b;te_bind(&m,1,0);strcpy(text,"hello world");caret=11;te_select(&m,caret);caret=6;te_range(&m,text,caret,&a,&b);assert(a==6&&b==11);assert(te_copy(&m,text,caret));assert(!strcmp(m.clipboard,"world"));assert(te_cut(&m,text,&caret)==TE_CHANGED);assert(!strcmp(text,"hello ")&&caret==6);assert(te_undo(&m,text,&caret)&&!strcmp(text,"hello world")&&caret==6);assert(te_undo(&m,text,&caret)&&!strcmp(text,"hello "));assert(te_paste(&m,text,&caret)==TE_CHANGED&&!strcmp(text,"hello world"));
 te_all(&m,text,&caret);assert(te_replace(&m,text,&caret,"\t\n",2,false)==TE_CHANGED&&!strcmp(text,"\t\n"));assert(te_undo(&m,text,&caret)&&!strcmp(text,"hello world"));
 te_bind(&m,1,caret);assert(m.undo_valid);te_bind(&m,2,caret);assert(!m.undo_valid&&!m.selecting&&!strcmp(m.clipboard,"world"));
 text[0]=0;caret=0;assert(!te_copy(&m,text,caret));assert(te_replace(&m,text,&caret,"",0,true)==TE_UNCHANGED);
 memset(m.clipboard,'x',2048);m.clipboard[2048]=0;assert(te_paste(&m,text,&caret)==TE_CHANGED&&strlen(text)==2048);assert(te_replace(&m,text,&caret,"z",1,false)==TE_FULL&&strlen(text)==2048&&caret==2048);assert(te_undo(&m,text,&caret)&&!text[0]);assert(te_undo(&m,text,&caret)&&strlen(text)==2048);
 te_all(&m,text,&caret);assert(te_replace(&m,text,&caret,"a",1,false)==TE_CHANGED&&!strcmp(text,"a"));
 m.selecting=true;m.anchor=-100;caret=100;te_range(&m,text,caret,&a,&b);assert(a==0&&b==1);
 m.selecting=false;caret=1;assert(te_replace(&m,text,&caret,"",0,true)==TE_CHANGED&&!text[0]);
 strcpy(text,"abcd");caret=4;assert(te_replace(&m,text,&caret,text+1,2,false)==TE_CHANGED&&!strcmp(text,"abcdbc"));
 printf("TextEditMemory=%zu\n",sizeof(m));puts("text edit tests passed");}
