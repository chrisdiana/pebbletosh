#include "alarms.h"
#include <string.h>
static bool valid(int h,int m,int d){return h>=0&&h<24&&m>=0&&m<60&&d>0&&d<=127;}
/* Calendar arithmetic is performed in local civil time, not86400-second days.
 * mktime normalizes DST gaps; ambiguous times use system tm_isdst=-1 policy. */
time_t alarms_next(int h,int m,int days,time_t now){
 if(!valid(h,m,days))return (time_t)-1;
 struct tm *base=localtime(&now);if(!base)return (time_t)-1;struct tm today=*base;
 for(int delta=0;delta<8;delta++){
  struct tm date=today;date.tm_mday+=delta;date.tm_hour=12;date.tm_min=0;date.tm_sec=0;date.tm_isdst=-1;
  if(mktime(&date)==(time_t)-1)continue;
  if(!(days&(1<<date.tm_wday)))continue;
  date.tm_hour=h;date.tm_min=m;date.tm_sec=0;date.tm_isdst=-1;
  time_t when=mktime(&date);if(when>now)return when;
 }return (time_t)-1;
}
static bool save(AlarmService *s,int slot){return s->io.write_data(ALARM_PERSIST_BASE+slot,&s->alarms[slot],sizeof(Alarm))==(int)sizeof(Alarm);}
static void cancel(AlarmService *s,int32_t id){if(id>=0)s->io.cancel(id);}
static bool schedule(AlarmService *s,int slot,time_t now){
 Alarm *a=&s->alarms[slot];time_t next=alarms_next(a->hour,a->minute,a->days,now);
 int32_t id=next==(time_t)-1?-4:s->io.schedule(next,ALARM_COOKIE_BASE+slot);
 if(id<0){a->enabled=0;a->wakeup_id=-1;s->last_error=id;save(s,slot);return false;}
 a->wakeup_id=id;
 if(!save(s,slot)){cancel(s,id);a->wakeup_id=-1;a->enabled=0;s->last_error=-100;return false;}
 s->last_error=0;return true;
}
void alarms_init(AlarmService *s,AlarmIO io,time_t now){
 (void)now;memset(s,0,sizeof(*s));s->io=io;s->ringing=-1;
 for(int i=0;i<3;i++){
  Alarm *a=&s->alarms[i];a->hour=7;a->days=127;a->wakeup_id=a->snooze_id=-1;
  Alarm stored;
  if(io.read_data(ALARM_PERSIST_BASE+i,&stored,sizeof(stored))==(int)sizeof(stored)&&valid(stored.hour,stored.minute,stored.days)&&stored.enabled<=1)*a=stored;

 }
}
void alarms_reconcile(AlarmService *s,time_t now){
 for(int i=0;i<ALARM_COUNT;i++){
  Alarm *a=&s->alarms[i];
  if(a->snooze_id>=0&&!s->io.query(a->snooze_id))a->snooze_id=-1;
  if(a->enabled){
   bool exists=a->wakeup_id>=0&&s->io.query(a->wakeup_id);
   time_t actual=0,expected=alarms_next(a->hour,a->minute,a->days,now);
   bool mismatch=exists&&s->io.query_time&&s->io.query_time(a->wakeup_id,&actual)&&actual!=expected;
   if(!exists||mismatch){if(mismatch)cancel(s,a->wakeup_id);a->wakeup_id=-1;schedule(s,i,now);}
  }
 }
}
bool alarms_set(AlarmService *s,int slot,int h,int m,int days,bool enabled,time_t now){
 if(slot<0||slot>=3||!valid(h,m,days)){s->last_error=-4;return false;}
 Alarm old=s->alarms[slot],next=old;s->last_error=0;
 if(enabled&&old.enabled&&old.hour==h&&old.minute==m&&old.days==days&&old.wakeup_id>=0&&s->io.query(old.wakeup_id))return true;
 next.hour=h;next.minute=m;next.days=days;next.enabled=enabled;next.wakeup_id=next.snooze_id=-1;
 if(enabled){
  time_t when=alarms_next(h,m,days,now);
  next.wakeup_id=when==(time_t)-1?-4:s->io.schedule(when,ALARM_COOKIE_BASE+slot);
  if(next.wakeup_id<0){s->last_error=next.wakeup_id;return false;}
 }
 s->alarms[slot]=next;
 if(!save(s,slot)){
  cancel(s,next.wakeup_id);s->alarms[slot]=old;s->last_error=-100;
  if(!save(s,slot)){
   /* Storage could not restore the prior durable record. Disable and cancel
    * every known event rather than claiming a working enabled alarm. */
   cancel(s,old.wakeup_id);cancel(s,old.snooze_id);
   s->alarms[slot].enabled=0;s->alarms[slot].wakeup_id=s->alarms[slot].snooze_id=-1;
   save(s,slot);s->last_error=-101;
  }
  return false;
 }
 cancel(s,old.wakeup_id);cancel(s,old.snooze_id);return true;
}
void alarms_event(AlarmService *s,int32_t id,int32_t cookie,time_t now){
 if(cookie<ALARM_COOKIE_BASE||cookie>=ALARM_COOKIE_BASE+3)return;
 int slot=cookie-ALARM_COOKIE_BASE;
 Alarm *a=&s->alarms[slot];
 if(id<0||(id!=a->wakeup_id&&id!=a->snooze_id))return;
 if(id==a->wakeup_id&&!a->enabled)return;
 if(id==a->snooze_id)a->snooze_id=-1;
 else {cancel(s,a->wakeup_id);a->wakeup_id=-1;if(a->enabled)schedule(s,slot,now);}
 save(s,slot);s->ringing=slot;s->io.ring(slot);
}
bool alarms_snooze(AlarmService *s,time_t now){
 if(s->ringing<0)return false;
 int slot=s->ringing;Alarm *a=&s->alarms[slot];
 cancel(s,a->snooze_id);a->snooze_id=s->io.schedule(now+300,ALARM_COOKIE_BASE+slot);
 if(a->snooze_id<0){s->last_error=a->snooze_id;a->snooze_id=-1;return false;}
 if(!save(s,slot)){cancel(s,a->snooze_id);a->snooze_id=-1;s->last_error=-100;return false;}
 s->ringing=-1;return true;
}
void alarms_dismiss(AlarmService *s){s->ringing=-1;}
