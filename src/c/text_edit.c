#include "text_edit.h"
#include <string.h>
static int bound(int x,int n){return x<0?0:x>n?n:x;}
void te_bind(TextEditMemory *m,uint32_t id,int caret){if(m->file_id!=id){m->file_id=id;m->undo_valid=false;m->selecting=false;m->anchor=caret;}}
void te_range(const TextEditMemory *m,const char *text,int caret,int *a,int *b){int n=(int)strlen(text);*b=bound(caret,n);*a=m->selecting?bound(m->anchor,n):*b;if(*a>*b){int t=*a;*a=*b;*b=t;}}
void te_select(TextEditMemory *m,int caret){if(!m->selecting)m->anchor=caret;m->selecting=!m->selecting;}
void te_all(TextEditMemory *m,const char *text,int *caret){m->anchor=0;m->selecting=true;*caret=(int)strlen(text);}
bool te_copy(TextEditMemory *m,const char *text,int caret){int a,b;te_range(m,text,caret,&a,&b);if(a==b)return false;memcpy(m->clipboard,text+a,(size_t)(b-a));m->clipboard[b-a]=0;return true;}
TEResult te_replace(TextEditMemory *m,char text[2049],int *caret,const char *insert,size_t length,bool backspace){
 int a,b;te_range(m,text,*caret,&a,&b);size_t n=strlen(text);
 if(backspace){length=0;if(a==b&&a>0)a--;}
 if(length>TE_MAX||n-(size_t)(b-a)>TE_MAX-length)return TE_FULL;
 if(a==b&&!length)return TE_UNCHANGED;
 if(length==(size_t)(b-a)&&(!length||!memcmp(text+a,insert,length)))return TE_UNCHANGED;
 memcpy(m->undo,text,n+1);m->undo_caret=bound(*caret,(int)n);m->undo_valid=true;
 /* Undo holds the pre-edit text, so insert may safely alias current text.
  * Clipboard and undo are distinct caller-owned storage. */
 const char *input=insert;
 if(length&&(uintptr_t)insert>=(uintptr_t)text&&(uintptr_t)insert<(uintptr_t)(text+2049))input=m->undo+(insert-text);
 memmove(text+a+length,text+b,n-(size_t)b+1);
 if(length)memmove(text+a,input,length);
 *caret=a+(int)length;m->selecting=false;m->anchor=*caret;return TE_CHANGED;
}
TEResult te_cut(TextEditMemory *m,char text[2049],int *caret){if(!te_copy(m,text,*caret))return TE_UNCHANGED;return te_replace(m,text,caret,"",0,false);}
TEResult te_paste(TextEditMemory *m,char text[2049],int *caret){return te_replace(m,text,caret,m->clipboard,strlen(m->clipboard),false);}
bool te_undo(TextEditMemory *m,char text[2049],int *caret){if(!m->undo_valid)return false;for(size_t i=0;i<2049;i++){char c=text[i];text[i]=m->undo[i];m->undo[i]=c;}int old=*caret;*caret=bound(m->undo_caret,(int)strlen(text));m->undo_caret=old;m->selecting=false;m->anchor=*caret;return true;}
