#include "time_format.h"
#ifndef CLOCK_TIME12
#define CLOCK_TIME12 false
#endif
/* Private Clock UI; included once by main after its drawing helpers. */
#include "alarms.h"
#include "world_time.h"
#ifndef CLOCK_EXTRAS_RING_CALLBACK
#define CLOCK_EXTRAS_RING_CALLBACK clock_alarm_ring
#endif
static AlarmService clock_alarms;
static int clock_page,clock_city,clock_edit=-1;
static Alarm clock_draft;
static char clock_status[64];
static AppTimer *clock_ring_timer;
static void clock_ring_repeat(void *unused){(void)unused;clock_ring_timer=NULL;if(clock_alarms.ringing>=0){
#ifdef PBL_PLATFORM_EMERY
vibes_double_pulse();
#else
vibes_short_pulse();
#endif
clock_ring_timer=app_timer_register(3000,clock_ring_repeat,NULL);}}
static void clock_ring_stop(void){if(clock_ring_timer)app_timer_cancel(clock_ring_timer);clock_ring_timer=NULL;
#ifdef PBL_PLATFORM_EMERY
vibes_cancel();
#endif
}
static void clock_alarm_ring(int slot){(void)slot;clock_page=2;clock_edit=-1;raise_app(7);clock_ring_stop();clock_ring_repeat(NULL);redraw();}
static void clock_extras_init_io(AlarmIO io,time_t now,int32_t launch_id,int32_t cookie){alarms_init(&clock_alarms,io,now);if(launch_id>=0)alarms_event(&clock_alarms,launch_id,cookie,now);alarms_reconcile(&clock_alarms,now);}
#ifdef PBL_PLATFORM_EMERY
static int32_t clock_schedule(time_t when,int32_t cookie){return wakeup_schedule(when,cookie,true);}
static void clock_cancel(int32_t id){wakeup_cancel(id);}
static bool clock_query(int32_t id){return wakeup_query(id,NULL);}
static bool clock_query_time(int32_t id,time_t *when){return wakeup_query(id,when);}
static int clock_read(int key,void *out,size_t n){return persist_read_data(key,out,n);}
static int clock_write(int key,const void *in,size_t n){return persist_write_data(key,in,n);}
static void clock_wakeup(WakeupId id,int32_t cookie){alarms_event(&clock_alarms,id,cookie,time(NULL));redraw();}
static void clock_extras_init(void){AlarmIO io={clock_schedule,clock_cancel,clock_query,clock_read,clock_write,CLOCK_EXTRAS_RING_CALLBACK,clock_query_time};int32_t id=-1,cookie=0;wakeup_service_subscribe(clock_wakeup);if(launch_reason()==APP_LAUNCH_WAKEUP)wakeup_get_launch_event(&id,&cookie);clock_extras_init_io(io,time(NULL),id,cookie);}
#else
static int32_t clock_schedule(time_t when,int32_t cookie){(void)when;(void)cookie;return -3;}
static void clock_cancel(int32_t id){(void)id;}
static bool clock_query(int32_t id){(void)id;return false;}
static bool clock_query_time(int32_t id,time_t *when){(void)id;(void)when;return false;}
static int clock_read(int key,void *out,size_t n){(void)key;(void)out;(void)n;return -1;}
static int clock_write(int key,const void *in,size_t n){(void)key;(void)in;return (int)n;}
static void clock_extras_init(void){AlarmIO io={clock_schedule,clock_cancel,clock_query,clock_read,clock_write,CLOCK_EXTRAS_RING_CALLBACK,clock_query_time};clock_extras_init_io(io,time(NULL),-1,0);}
#endif
static void clock_extras_shutdown(void){clock_ring_stop();}
static GRect clock_control(int i){GRect b=body(7);int x=b.origin.x,y=b.origin.y,w=b.size.w;
 if(clock_alarms.ringing>=0)return GRect(x+4+(i%2)*(w/2),y+108,w/2-8,26);
 if(i<3)return GRect(x+i*w/3,y,w/3,19);
 i-=3;
 if(clock_edit>=0){if(i<4)return GRect(x+4+i*(w-8)/4,y+48,(w-12)/4,22);i-=4;if(i<7)return GRect(x+4+(i%4)*(w-8)/4,y+78+(i/4)*24,(w-12)/4,22);i-=7;if(i==0)return GRect(x+4,y+128,w-8,20);return GRect(x+4+(i-1)*w/2,y+151,w/2-8,22);}
 if(clock_page==1)return GRect(x+2,y+23+i*20,w-4,19);
 return GRect(x+3,y+27+i*35,w-6,31);
}
static int clock_extras_count(void){if(clock_alarms.ringing>=0)return 2;if(clock_edit>=0)return 17;return clock_page==1?9:clock_page==2?6:3;}
static GPoint clock_extras_target(int focus){GRect r=clock_control(focus);return GPoint(r.origin.x+r.size.w/2,r.origin.y+r.size.h/2);}
static bool clock_extras_back(void){if(clock_alarms.ringing>=0){alarms_dismiss(&clock_alarms);clock_ring_stop();redraw();return true;}if(clock_edit>=0){clock_edit=-1;redraw();return true;}if(clock_page){clock_page=0;redraw();return true;}return false;}
static bool clock_extras_click(GPoint mouse){int hit=-1;for(int i=0;i<clock_extras_count();i++)if(inside(clock_control(i),mouse)){hit=i;break;}if(hit<0)return clock_page!=0||clock_edit>=0;
 if(clock_alarms.ringing>=0){if(hit==0){if(alarms_snooze(&clock_alarms,time(NULL)))clock_ring_stop();else snprintf(clock_status,sizeof clock_status,"Snooze failed (%d)",clock_alarms.last_error);}else{alarms_dismiss(&clock_alarms);clock_ring_stop();}redraw();return true;}
 if(hit<3){clock_page=hit;clock_edit=-1;clock_status[0]=0;redraw();return true;}
 hit-=3;
 if(clock_edit>=0){if(hit<4){if(hit<2)clock_draft.hour=(clock_draft.hour+(hit==0?23:1))%24;else clock_draft.minute=(clock_draft.minute+(hit==2?59:1))%60;}else if(hit<11)clock_draft.days^=1<<(hit-4);else if(hit==11)clock_draft.enabled=!clock_draft.enabled;else if(hit==12){if(alarms_set(&clock_alarms,clock_edit,clock_draft.hour,clock_draft.minute,clock_draft.days,clock_draft.enabled,time(NULL))){clock_edit=-1;clock_status[0]=0;}else snprintf(clock_status,sizeof clock_status,"Not saved: error %d",clock_alarms.last_error);}else clock_edit=-1;
 }else if(clock_page==1)clock_city=hit;else if(clock_page==2){clock_edit=hit;clock_draft=clock_alarms.alarms[hit];clock_status[0]=0;}redraw();return true;
}
/* Returns true when world/alarm/dialog replaced local analog contents.
 * Local face must start below the19px tabs. */
static bool clock_extras_draw(GContext *c){GRect b=body(7);char label[64];
 if(clock_alarms.ringing>=0){text(c,"Alarm",GRect(b.origin.x+8,b.origin.y+28,b.size.w-16,22));format_time(label,sizeof label,clock_alarms.alarms[clock_alarms.ringing].hour,clock_alarms.alarms[clock_alarms.ringing].minute,CLOCK_TIME12);text(c,label,GRect(b.origin.x+8,b.origin.y+58,b.size.w-16,22));button(c,clock_control(0),"Snooze 5m",false);button(c,clock_control(1),"Dismiss",false);text(c,clock_status,GRect(b.origin.x+4,b.origin.y+142,b.size.w-8,30));return true;}
 const char *tabs[]={"Time","World","Alarms"};for(int i=0;i<3;i++)button(c,clock_control(i),tabs[i],clock_page==i);
 if(clock_edit>=0){char stamp[16];format_time(stamp,sizeof stamp,clock_draft.hour,clock_draft.minute,CLOCK_TIME12);snprintf(label,sizeof label,"Alarm %d  %s",clock_edit+1,stamp);text(c,clock_status[0]?clock_status:label,GRect(b.origin.x+4,b.origin.y+24,b.size.w-8,20));const char *adjust[]={"H -","H +","M -","M +"};for(int i=0;i<4;i++)button(c,clock_control(3+i),adjust[i],false);const char *days[]={"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};for(int i=0;i<7;i++)button(c,clock_control(7+i),days[i],clock_draft.days&(1<<i));button(c,clock_control(14),clock_draft.enabled?"Enabled":"Disabled",clock_draft.enabled);button(c,clock_control(15),"Save",false);button(c,clock_control(16),"Cancel",false);return true;}
 if(clock_page==1){time_t now=time(NULL);for(int i=0;i<6;i++){WorldTime w;if(world_time(i,now,&w)){char stamp[16];format_time(stamp,sizeof stamp,w.local.tm_hour,w.local.tm_min,CLOCK_TIME12);snprintf(label,sizeof label,"%s %s",wt_name(i),stamp);}else snprintf(label,sizeof label,"%s Unavailable",wt_name(i));button(c,clock_control(3+i),label,clock_city==i);}WorldTime selected;if(world_time(clock_city,now,&selected)){snprintf(label,sizeof label,"%04d-%02d-%02d UTC%+d:%02d",selected.local.tm_year+1900,selected.local.tm_mon+1,selected.local.tm_mday,selected.offset_minutes/60,selected.offset_minutes<0?(-selected.offset_minutes)%60:selected.offset_minutes%60);text(c,label,GRect(b.origin.x+3,b.origin.y+146,b.size.w-6,28));}return true;}
 if(clock_page==2){for(int i=0;i<3;i++){Alarm *a=&clock_alarms.alarms[i];char stamp[16];format_time(stamp,sizeof stamp,a->hour,a->minute,CLOCK_TIME12);snprintf(label,sizeof label,"%d %s %s",i+1,stamp,a->enabled?"On":"Off");button(c,clock_control(3+i),label,false);}if(clock_alarms.last_error)snprintf(label,sizeof label,"Schedule error %d",clock_alarms.last_error);else snprintf(label,sizeof label,"Local time - edit an alarm");text(c,label,GRect(b.origin.x+4,b.origin.y+140,b.size.w-8,32));return true;}return false;
}
