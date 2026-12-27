#include "app_v2_fixture.h"
static void reset_terminal(void){fixture_reset(true);term_init(&terminal,&documents,&code_runtime,terminal_date);}
static void type(const char*s){for(;*s;s++)edit(*s);edit('\n');fixture_advance(2000);}
static void font_choice_tests(void){
 for(int style=0;style<2;style++){
  reset_terminal();theme=style;assert(!editor_typeface&&terminal_typeface==1);
  raise_app(5);char before[2049];strcpy(before,note);text_edit.undo_valid=true;strcpy(text_edit.undo,"Undo retained");
  open_theme_chooser();assert(navigation_count()==editor_theme_count()+5);
  assert(theme_row(0).origin.y>=theme_font_button(0).origin.y+theme_font_button(0).size.h);
  assert(theme_footer(2).origin.y+theme_footer(2).size.h<=224);
  fixture_touch(center(theme_font_button(1)));assert(theme_chooser&&editor_typeface==1&&terminal_typeface==1);
  assert(note_advance('i')==7&&note_advance('W')==7&&note_advance('\t')==28);
  draw_app(NULL,5);assert(!strcmp(note,before)&&text_edit.undo_valid&&!strcmp(text_edit.undo,"Undo retained"));
  fixture_touch(center(theme_footer(2)));raise_app(8);open_theme_chooser();fixture_touch(center(theme_font_button(0)));
  assert(theme_chooser&&!terminal_typeface&&editor_typeface==1&&terminal_advance('i')!=terminal_advance('W'));
  cycle((void*)(intptr_t)BUTTON_ID_DOWN,NULL);assert(focus==1&&inside(theme_font_button(1),mouse));
  select_click(NULL,NULL);assert(terminal_typeface==1&&editor_typeface==1);
  cycle((void*)(intptr_t)BUTTON_ID_DOWN,NULL);assert(focus==2&&inside(theme_size_button(0),mouse));
  cycle((void*)(intptr_t)BUTTON_ID_DOWN,NULL);assert(focus==3&&inside(theme_size_button(1),mouse));
  select_click(NULL,NULL);assert(terminal_size==1&&!editor_size);
  cycle((void*)(intptr_t)BUTTON_ID_DOWN,NULL);cycle((void*)(intptr_t)BUTTON_ID_DOWN,NULL);assert(focus==5&&inside(theme_row(0),mouse));
  fixture_touch(center(theme_font_button(0)));draw_app(NULL,8);
  fixture_touch(center(theme_footer(2)));save_now(NULL);Prefs loaded;
  assert(prefs_load(&loaded,note,paint)&&loaded.editor_font==1&&loaded.terminal_font==0);
  fixture_reset(false);assert(editor_typeface==1&&terminal_typeface==0);
  raise_app(2);assert(note_advance('i')!=note_advance('W')); /* Note Pad keeps its original font. */
 }
 puts("Both theme dialogs: independent fonts, button navigation, metrics, safe source/Undo, persistence and bounds passed.");
}

static void font_size_tests(void){
 static const int heights[2][3]={{14,18,24},{14,16,20}},cells[]={7,8,11};
 for(int style=0;style<2;style++){
  reset_terminal();theme=style;raise_app(5);
  strcpy(note,"Wi Wi\nWi Wi\nWi Wi\nWi Wi\nWi Wi\n");char before[2049];strcpy(before,note);
  text_edit.undo_valid=true;strcpy(text_edit.undo,"Size undo");
  open_theme_chooser();assert(theme_footer(2).origin.y+theme_footer(2).size.h<=225);
  assert(theme_row(0).origin.y>=theme_size_button(0).origin.y+theme_size_button(0).size.h);
  for(int mono=0;mono<2;mono++){
   fixture_touch(center(theme_font_button(mono)));
   int previous_width=0;
   for(int size=0;size<3;size++){
    scroll=0;caret=8;fixture_touch(center(theme_size_button(size)));
    assert(theme_chooser&&editor_size==size&&!terminal_size);
    assert(note_height()==heights[mono][size]);
    int width=note_advance('W');assert(width>previous_width);previous_width=width;
    if(mono)assert(width==cells[size]&&note_advance('i')==width);
    GRect r=note_area();GPoint p=note_position(caret);
    assert(p.y==1&&note_hit(GPoint(r.origin.x+p.x,r.origin.y+p.y*note_height()+note_height()/2))==caret);
    draw_app(NULL,5);assert(!strcmp(note,before)&&text_edit.undo_valid&&!strcmp(text_edit.undo,"Size undo"));
   }
  }
  fixture_touch(center(theme_footer(2)));raise_app(8);strcpy(terminal.input,"hel");term_put(&terminal,"WWW iii\n");
  char output[TERM_OUTPUT];strcpy(output,terminal.output);open_theme_chooser();
  for(int mono=0;mono<2;mono++){
   fixture_touch(center(theme_font_button(mono)));
   for(int size=0;size<3;size++){
    fixture_touch(center(theme_size_button(size)));assert(terminal_size==size&&editor_size==2);
    draw_app(NULL,8);assert(terminal_height()==heights[mono][size]&&terminal_prompt_height()==heights[mono][size]+5);
    assert(terminal.measure('\t')==4*terminal.measure(' '));
    if(mono)assert(terminal.measure('i')==cells[size]);
    assert(!strcmp(terminal.input,"hel")&&!strcmp(output,terminal.output));
    frames[8]=GRect(0,18,110,92);keyboard=true;draw_app(NULL,8);keyboard=false;frames[8]=default_frame(8);
   }
  }
  fixture_touch(center(theme_size_button(1)));fixture_touch(center(theme_footer(2)));save_now(NULL);
  fixture_reset(false);assert(editor_size==2&&terminal_size==1);
  raise_app(2);assert(note_height()==14); /* Note Pad keeps its existing size. */
 }
 puts("All sizes in both dialogs: touch controls, line/caret/hit metrics, pager/input, small windows, Undo and persistence passed.");
}

static void logo_option_ui_tests(void){
 reset_terminal();theme=THEME_MACOS9;raise_app(4);cp_click(cp_target(0));
 fixture_touch(cp_target(5));assert(circle_mark);save_now(NULL);
 fixture_reset(false);assert(circle_mark&&editor_typeface==0&&terminal_typeface==1);
 theme=THEME_SYSTEM3;raise_app(4);fixture_touch(cp_target(6));assert(!circle_mark);save_now(NULL);
 fixture_reset(false);assert(!circle_mark);
 puts("Both native control panels retain the fallback icon across restart.");
}
int main(void){
 logo_option_ui_tests();
 font_choice_tests();
 font_size_tests();
 for(int style=0;style<2;style++){
  reset_terminal();theme=style;menu=0;
  assert(!strcmp(menu_label(5),"Code Editor"));assert(!strcmp(menu_label(6),"Terminal"));assert(!strcmp(menu_label(9),"Screensaver"));assert(!strcmp(menu_label(10),"Exit"));assert(!menu_label(11));
  for(int i=0;menu_label(i);i++)assert(strcmp(menu_label(i),"System Disk"));
  menu_action(0,6);menu=-1;assert(top()==8);uint32_t old_id=active_file_id;char old_note[2049];strcpy(old_note,note);
  keyboard=true;strcpy(terminal.input,"hel");edit('\t');assert(!strcmp(terminal.input,"help ")&&active_file_id==old_id&&!strcmp(note,old_note));terminal.input[0]=0;type("help");assert(strstr(terminal.output,"mkdir")&&active_file_id==old_id&&!strcmp(note,old_note));
  text_edit.undo_valid=true;strcpy(text_edit.undo,"Preserved undo");char rename[80];snprintf(rename,sizeof rename,"mv '%s' renamed.txt",active_filename());type(rename);assert(text_edit.undo_valid&&!strcmp(text_edit.undo,"Preserved undo")&&active_file_id==old_id);
  type("mkdir Work");const TextFile*f;assert(tf_lookup(&documents,"Work",&f)==TF_OK);
  type("echo Hello > Work/test.txt");assert(tf_lookup(&documents,"Work/test.txt",&f)==TF_OK);
  const char*data;assert(tf_content(&documents,f->id,&data)==TF_OK&&!strcmp(data,"Hello\n"));
  type("js");assert(terminal.repl);type("let n=7;");type("n+2;");assert(strstr(terminal.output,"9\n"));
  type(":clear");assert(terminal.repl&&!terminal.output_len);type("n;");assert(strstr(terminal.output,"7\n"));
  type(":exit");type("rm Work/test.txt");assert(terminal.waiting&&confirm_action==20&&!terminal_timer);fixture_touch(GPoint(50,137));assert(!terminal.busy&&tf_lookup(&documents,"Work/test.txt",&f)==TF_OK);
  type("rm Work/test.txt");fixture_touch(GPoint(140,137));fixture_advance(1000);assert(tf_lookup(&documents,"Work/test.txt",&f)==TF_NOT_FOUND);
  type("sleep 30 ; echo NEVER");assert(terminal.busy&&terminal_timer);back(0,0);assert(!terminal.busy&&!terminal_timer&&top()==8);
  type("js \"gfx.rect(1,1,2,2,5);\"");assert(terminal.graphics);draw_app(NULL,8);terminal.graphics=false;
  type("sleep 30");saver_focus(false);assert(!terminal.busy&&!terminal_timer);
  for(int i=0;i<N;i++)frames[i]=default_frame(i);raise_app(0);folder=1;assert(finder_count()==N-1);selection=7;open_selected();assert(top()==8);
  draw_app(NULL,8);assert(terminal.measure('i')==terminal.measure('W')&&terminal.measure(' ')==7&&terminal.measure('\t')==28);keyboard=true;draw_app(NULL,8);frames[8]=GRect(0,18,110,92);draw_app(NULL,8);
 }
 puts("Terminal native controller: menu order, keyboard isolation, files, REPL, confirmation and Stop passed.");
}
