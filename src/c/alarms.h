#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#if defined(PBL_SDK_3) || defined(PBL_PLATFORM_EMERY)
#include <pebble.h>
#else
#include <time.h>
#endif
#define ALARM_COUNT 3
#define ALARM_PERSIST_BASE 800
#define ALARM_COOKIE_BASE 0x414c00
/* Sunday bit0, Saturday bit6;127=daily. */
typedef struct { uint8_t hour,minute,days,enabled; int32_t wakeup_id,snooze_id; } Alarm;
typedef struct {
 int32_t (*schedule)(time_t,int32_t);
 void (*cancel)(int32_t);
 bool (*query)(int32_t);
 int (*read_data)(int,void *,size_t);
 int (*write_data)(int,const void *,size_t);
 void (*ring)(int);
 bool (*query_time)(int32_t,time_t *); /* optional; appended for UTC reconciliation */
} AlarmIO;
typedef struct { Alarm alarms[3]; AlarmIO io; int ringing,last_error; } AlarmService;
/* init only loads. Dispatch a launch wakeup event before reconcile. */
void alarms_init(AlarmService *,AlarmIO,time_t now);
void alarms_reconcile(AlarmService *,time_t now);
bool alarms_set(AlarmService *,int slot,int hour,int minute,int days,bool enabled,time_t now);
void alarms_event(AlarmService *,int32_t id,int32_t cookie,time_t now);
bool alarms_snooze(AlarmService *,time_t now);
void alarms_dismiss(AlarmService *);
time_t alarms_next(int hour,int minute,int days,time_t now);
