#include "app_v2_fixture.h"
static void launch(void){menu=0;fixture_touch(center(menu_row(0,MENU_APPS+1)));assert(saver_active&&saver_timer&&menu==-1&&!tap_timer);}
static void saver_menu_tests(int style){
 fixture_reset(true);theme=style;menu=0;
 assert(!strcmp(menu_label(MENU_APPS+1),"Screensaver")&&!strcmp(menu_label(MENU_APPS+2),"Exit")&&!menu_label(MENU_APPS+3));
 assert(menu_enabled(0,MENU_APPS+1));GRect last=menu_row(0,MENU_APPS+2);assert(last.origin.y+last.size.h<=228);
 strcpy(note,"Protected note contents");document_dirty=true;pixel_set(paint,17,21,5);paint_dirty=true;assert(flush_document()&&flush_paint());
 memset(undo,0x11,sizeof undo);undo_valid=true;strcpy(text_edit.clipboard,"Protected clipboard");strcpy(text_edit.undo,"Protected text Undo");text_edit.undo_valid=true;
 unsigned char painting[PAINT_BYTES],saved_undo[PAINT_BYTES],catalog[sizeof documents.files];char saved[2049];GRect f[N];
 memcpy(painting,paint,sizeof paint);memcpy(saved_undo,undo,sizeof undo);memcpy(catalog,documents.files,sizeof catalog);memcpy(f,frames,sizeof f);strcpy(saved,note);TextEditMemory saved_edit=text_edit;int selected=selection;
 launch();fixture_advance(500);
 TouchEvent e={.type=TouchEvent_Touchdown,.x=50,.y=50};touch(&e,0);assert(!saver_active&&saver_consuming&&!saver_timer);e.type=TouchEvent_PositionUpdate;e.x=100;touch(&e,0);e.type=TouchEvent_Liftoff;touch(&e,0);
 assert(!saver_consuming&&!about_dialog&&!strcmp(note,saved)&&!memcmp(f,frames,sizeof f));assert(!memcmp(saved_undo,undo,sizeof undo)&&!memcmp(&saved_edit,&text_edit,sizeof text_edit));assert(!memcmp(painting,paint,sizeof paint)&&!memcmp(catalog,documents.files,sizeof catalog)&&selection==selected&&undo_valid);
 launch();select_click(0,0);assert(!saver_active&&menu==-1);
 launch();back(0,0);assert(!saver_active&&menu==-1);
 menu=0;focus=MENU_APPS;cycle((ClickRecognizerRef)(intptr_t)BUTTON_ID_DOWN,0);assert(focus==MENU_APPS+1);select_click(0,0);assert(saver_active);saver_focus(false);assert(!saver_active&&!saver_timer);
 launch();app_alarm_ring(0);assert(!saver_active&&!saver_timer);clock_alarms.ringing=-1;
 launch();disappear(NULL);assert(!saver_active&&!saver_timer);
 timer_fail_ms=125;menu_action(0,MENU_APPS+1);assert(!saver_active&&!saver_timer);
 launch();timer_fail_ms=125;fixture_advance(125);assert(!saver_active&&!saver_timer);
 menu_action(0,0);assert(about_dialog);fixture_touch(GPoint(99,69));assert(!about_dialog&&!saver_active);
}
int main(void){saver_menu_tests(THEME_SYSTEM3);saver_menu_tests(THEME_MACOS9);puts("Screensaver menu order, touch/button launch, dismissal, lifecycle and data preservation passed.");}
