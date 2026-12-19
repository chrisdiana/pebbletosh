#define _POSIX_C_SOURCE 200809L
#include "../src/c/alarms.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static time_t event_times[100];static Alarm disk[3];static bool saved[3],events[100];static int nextid=1,failure,rings,write_failures;static time_t lastwhen;
static int32_t schedule(time_t when,int32_t cookie){assert(cookie>=ALARM_COOKIE_BASE&&cookie<ALARM_COOKIE_BASE+3);lastwhen=when;if(failure)return failure;events[nextid]=true;event_times[nextid]=when;return nextid++;}
static void cancel(int32_t id){if(id>=0&&id<100)events[id]=false;}
static bool query(int32_t id){return id>=0&&id<100&&events[id];}
static bool query_time(int32_t id,time_t *when){if(!query(id))return false;*when=event_times[id];return true;}
static int read_data(int key,void *out,size_t n){int slot=key-800;if(!saved[slot])return -1;memcpy(out,&disk[slot],n);return (int)n;}
static int write_data(int key,const void *in,size_t n){int slot=key-800;if(write_failures){write_failures--;return -1;}memcpy(&disk[slot],in,n);saved[slot]=true;return (int)n;}
static void ring(int slot){assert(slot>=0&&slot<3);rings++;}
static time_t civil(int year,int month,int day,int hour,int minute){struct tm t={0};t.tm_year=year-1900;t.tm_mon=month-1;t.tm_mday=day;t.tm_hour=hour;t.tm_min=minute;t.tm_isdst=-1;return mktime(&t);}
int main(void){
 setenv("TZ","America/New_York",1);tzset();
 AlarmService s;AlarmIO io={schedule,cancel,query,read_data,write_data,ring,query_time};time_t now=civil(2026,3,7,12,0);
 alarms_init(&s,io,now);assert(s.ringing==-1&&!s.alarms[0].enabled);
 assert(alarms_set(&s,0,7,30,127,true,now));assert(s.alarms[0].enabled);assert(lastwhen==civil(2026,3,8,7,30));
 int id=s.alarms[0].wakeup_id;assert(query(id));AlarmService restored;alarms_init(&restored,io,now);assert(restored.alarms[0].wakeup_id==id);
 events[id]=false;alarms_event(&s,id,ALARM_COOKIE_BASE,lastwhen);assert(rings==1&&s.ringing==0&&s.alarms[0].enabled);assert(query(s.alarms[0].wakeup_id));
 time_t wake=lastwhen;assert(alarms_snooze(&s,wake));assert(lastwhen==wake+300&&s.ringing==-1);int snooze=s.alarms[0].snooze_id;events[snooze]=false;alarms_event(&s,snooze,ALARM_COOKIE_BASE,lastwhen);assert(rings==2&&s.ringing==0);alarms_dismiss(&s);assert(s.ringing==-1);
 failure=-8;assert(!alarms_set(&s,1,8,0,127,true,now));assert(!s.alarms[1].enabled&&s.last_error==-8);failure=-7;assert(!alarms_set(&s,1,8,0,127,true,now));failure=0;
 assert(!alarms_set(&s,1,24,0,127,true,now));assert(!alarms_set(&s,1,8,0,0,true,now));assert(alarms_set(&s,0,7,30,127,false,now));assert(!s.alarms[0].enabled);
 now=civil(2026,3,8,7,29)+45;assert(alarms_next(7,30,127,now)==civil(2026,3,8,7,30));
 assert(alarms_next(7,30,2,civil(2026,3,7,12,0))==civil(2026,3,9,7,30));
 assert(alarms_next(7,30,127,civil(2026,10,31,12,0))==civil(2026,11,1,7,30));
 /* Invalid/duplicate event IDs must not ring or reschedule. */
 int prior_rings=rings;alarms_event(&s,999,ALARM_COOKIE_BASE,now);assert(rings==prior_rings);
 assert(alarms_set(&s,2,9,0,127,true,now));Alarm prior=s.alarms[2];
 failure=-8;assert(!alarms_set(&s,2,10,0,127,true,now));assert(!memcmp(&prior,&s.alarms[2],sizeof prior)&&query(prior.wakeup_id));failure=0;
 write_failures=1;assert(!alarms_set(&s,2,10,0,127,true,now));assert(!memcmp(&prior,&s.alarms[2],sizeof prior)&&query(prior.wakeup_id));assert(!memcmp(&prior,&disk[2],sizeof prior));
 /* Fire while closed: init retains expired ID until launch dispatch. */
 events[prior.wakeup_id]=false;AlarmService startup;alarms_init(&startup,io,now);assert(startup.alarms[2].wakeup_id==prior.wakeup_id);
 alarms_event(&startup,prior.wakeup_id,ALARM_COOKIE_BASE+2,now);assert(startup.ringing==2);int after=rings;
 alarms_event(&startup,prior.wakeup_id,ALARM_COOKIE_BASE+2,now);assert(rings==after);
 alarms_reconcile(&startup,now);assert(query(startup.alarms[2].wakeup_id));
 failure=-7;assert(!alarms_snooze(&startup,now)&&startup.ringing==2);failure=0;
 write_failures=2;assert(!alarms_set(&startup,2,11,0,127,true,now));assert(!startup.alarms[2].enabled&&startup.last_error==-101);
 /* Re-anchor after a local timezone change while closed; snooze stays UTC. */
 assert(alarms_set(&startup,1,9,0,127,true,now));int old_id=startup.alarms[1].wakeup_id;time_t old_utc=event_times[old_id];
 startup.ringing=1;assert(alarms_snooze(&startup,now));int absolute=startup.alarms[1].snooze_id;time_t absolute_time=event_times[absolute];
 setenv("TZ","Europe/London",1);tzset();alarms_reconcile(&startup,now);
 assert(startup.alarms[1].wakeup_id!=old_id&&!query(old_id));assert(event_times[startup.alarms[1].wakeup_id]!=old_utc);assert(startup.alarms[1].snooze_id==absolute&&event_times[absolute]==absolute_time);
 int current=startup.alarms[1].wakeup_id;event_times[current]+=3600;alarms_reconcile(&startup,now);assert(startup.alarms[1].wakeup_id!=current&&!query(current));
 printf("Alarm=%zu AlarmService=%zu Worldtime tables checked separately\n",sizeof(Alarm),sizeof(AlarmService));puts("alarm tests passed");}
