#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
static inline void format_time(char*out,size_t n,int hour,int minute,bool twelve){if(twelve)snprintf(out,n,"%d:%02d %s",hour%12?hour%12:12,minute,hour<12?"AM":"PM");else snprintf(out,n,"%02d:%02d",hour,minute);}
