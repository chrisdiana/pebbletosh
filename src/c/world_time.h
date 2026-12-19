#pragma once
#include <stdbool.h>
#include <stdint.h>
#if defined(PBL_SDK_3) || defined(PBL_PLATFORM_EMERY)
#include <pebble.h>
#else
#include <time.h>
#endif
#define WT_START 1767225600u
#define WT_END 2145916800u
typedef struct { struct tm local; int16_t offset_minutes; } WorldTime;
int wt_count(void);
const char *wt_name(int city);
bool world_time(int city,time_t epoch,WorldTime *out);
