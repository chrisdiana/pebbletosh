#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define TE_MAX 2048
typedef enum { TE_UNCHANGED, TE_CHANGED, TE_FULL } TEResult;
typedef struct { char clipboard[2049],undo[2049];uint32_t file_id;int anchor,undo_caret;bool selecting,undo_valid; } TextEditMemory;
void te_bind(TextEditMemory *,uint32_t file_id,int caret);
void te_range(const TextEditMemory *,const char *text,int caret,int *a,int *b);
void te_select(TextEditMemory *,int caret);
void te_all(TextEditMemory *,const char *text,int *caret);
bool te_copy(TextEditMemory *,const char *text,int caret);
TEResult te_replace(TextEditMemory *,char text[2049],int *caret,const char *insert,size_t length,bool backspace);
TEResult te_cut(TextEditMemory *,char text[2049],int *caret);
TEResult te_paste(TextEditMemory *,char text[2049],int *caret);
bool te_undo(TextEditMemory *,char text[2049],int *caret);
