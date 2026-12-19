#include "app_v2_fixture.h"
static GPoint destination_point(uint32_t id) {
  for (int i = 0; i < move_count(); i++)
    if (move_destination(i) == id)
      return move_target(i);
  assert(false);
  return GPoint(0, 0);
}
static void test_folder_text_controllers(void) {
  fixture_reset(true);
  fixture_finder(0);
  file_command_action(FC_FOLDER);
  assert(name_dialog == 4);
  strcpy(filename, "Work");
  assert(commit_filename());
  uint32_t work = directory_id;
  assert(folder == 2 && work);
  fixture_touch(center(finder_parent()));
  assert(directory_id == 0 && folder == 2);
  fixture_finder(work);
  uint32_t sub = fixture_name(4, 0, "Sub");
  assert(directory_id == sub);
  fixture_finder(work);
  uint32_t text = fixture_name(1, 0, "same.txt");
  assert(top() == 2 && active_file_id == text);
  edit('A');
  assert(flush_document());
  fixture_finder(0);
  uint32_t root_text = fixture_name(2, 0, "same.txt");
  assert(active_file_id == root_text && top() == 2);
  fixture_finder(0);
  begin_filename(1, 0);
  strcpy(filename, "same.txt");
  assert(!commit_filename() && name_dialog == 1);
  assert(fixture_lookup("same.txt") == root_text);
  name_dialog = 0;
  keyboard = false;
  message[0] = 0;
  fixture_finder(work);
  uint32_t renamed = fixture_name(3, text, "renamed.js");
  assert(renamed == text && active_file_id == text && top() == 5 &&
         !strcmp(note, "A"));
  uint32_t copy = fixture_name(6, text, "copy.js");
  assert(copy != text && active_file_id == copy && !strcmp(note, "A"));
  fixture_finder(0);
  begin_move(work);
  move_dialog_click(destination_point(sub));
  assert(move_dialog && file_by_id(work)->parent == 0);
  assert(message[0]);
  message[0] = 0;
  assert(move_dialog_back());
  assert(open_document(copy, 5));
  raise_app(5);
  uint32_t revision = active_file_revision;
  begin_move(copy);
  move_dialog_click(destination_point(0));
  assert(!move_dialog && file_by_id(copy)->parent == 0 &&
         active_file_revision == revision + 1 && !strcmp(note, "A"));
  assert(fixture_lookup("copy.js") == copy);
  begin_filename(3, copy);
  strcpy(filename, "blocked.js");
  file_by_id(copy)->revision++;
  assert(!commit_filename() && file_by_id(copy)->id == copy &&
         !strcmp(file_by_id(copy)->name, "copy.js"));
  name_dialog = 0;
  keyboard = false;
  message[0] = 0;
  active_file_revision = file_by_id(copy)->revision;
  puts("Folder/new text/JS/rename/duplicate/move controllers preserve IDs, "
       "paths and conflicts.");
}
static void save_pixel(unsigned value) {
  memset(paint, 0, PAINT_BYTES);
  pixel_set(paint, 11, 9, value);
  paint_dirty = true;
  assert(flush_paint());
}
static void confirm_paint_delete(uint32_t id) {
  fixture_finder(0);
  if (file_by_id(id)->flags & TF_FLAG_TRASH)
    folder = 3;
  selection = fixture_row(id);
  assert(selection >= 0);
  request_delete();
  assert(confirm_action == 4);
  fixture_touch(GPoint(140, 137));
  assert(!confirm_action);
}
static void test_multiple_paintings(void) {
  fixture_reset(true);
  uint32_t original = active_paint_id;
  assert(original);
  fixture_finder(0);
  uint32_t red = fixture_name(5, 0, "Red.paint");
  assert(top() == 3 && active_paint_id == red);
  save_pixel(3);
  fixture_finder(0);
  uint32_t blue = fixture_name(5, 0, "Blue.paint");
  save_pixel(7);
  assert(open_painting(red) && pixel_get(paint, 11, 9) == 3);
  raise_app(3);
  uint32_t copy = fixture_name(6, red, "Copy.paint");
  assert(active_paint_id == copy && pixel_get(paint, 11, 9) == 3);
  assert(open_painting(blue) && pixel_get(paint, 11, 9) == 7);
  assert(open_painting(original) && pixel_get(paint, 11, 9) == 0);
  assert(kind_count(TF_PAINT) == 4);
  confirm_paint_delete(copy);
  assert(file_by_id(copy)->flags & TF_FLAG_TRASH);
  fixture_finder(0);
  folder = 3;
  selection = fixture_row(copy);
  restore_selected_paint();
  assert(!(file_by_id(copy)->flags & TF_FLAG_TRASH));
  confirm_paint_delete(copy);
  confirm_paint_delete(copy);
  assert(!file_by_id(copy));
  assert(open_painting(red));
  raise_app(3);
  uint32_t saved = fixture_name(7, red, "Saved.paint");
  assert(saved != red && pixel_get(paint, 11, 9) == 3 &&
         kind_count(TF_PAINT) == 4);
  assert(open_painting(blue));
  save_now(NULL);
  fixture_reset(false);
  assert(open_painting(red) && pixel_get(paint, 11, 9) == 3);
  assert(open_painting(blue) && pixel_get(paint, 11, 9) == 7);
  assert(open_painting(saved) && pixel_get(paint, 11, 9) == 3);
  puts("Four independent paintings persist, reopen, duplicate, Save As, trash, "
       "restore and permanently delete.");
}
static void test_failed_operations_keep_ram(void) {
  fixture_reset(true);
  fixture_finder(0);
  uint32_t current = fixture_name(5, 0, "Current.paint");
  save_pixel(4);
  fixture_finder(0);
  uint32_t target = fixture_name(5, 0, "Target.paint");
  save_pixel(8);
  assert(open_painting(current));
  raise_app(3);
  unsigned char snapshot[PAINT_BYTES];
  memcpy(snapshot, paint, sizeof(snapshot));
  TextFile *f = file_by_id(target);
  int slot = (int)(f - documents.files);
  storage[TF_PAYLOAD_BASE + slot * 48 + f->bank * 12][0] ^= 1;
  assert(!open_painting(target));
  assert(active_paint_id == current);
  assert(!memcmp(snapshot, paint, sizeof(snapshot)));
  storage[TF_PAYLOAD_BASE + slot * 48 + f->bank * 12][0] ^=
      1; /* Repair target so the next error is catalog I/O. */
  message[0] = 0;
  pixel_set(paint, 1, 1, 2);
  paint_dirty = true;
  int windows = count;
  fail_after = 12; /* Painting payload succeeds, catalog publication fails. */
  writes = 0;
  close_app();
  assert(!paint_dirty && documents_dirty);
  assert(count == windows && top() == 3);
  message[0] = 0;
  close_app();
  assert(count == windows && top() == 3);
  fail_after = -1;
  puts("Corrupt opens and repeated failed-save close attempts retain current "
       "painting and window.");
}
static void test_corrupt_text_open_keeps_editor(void) {
  fixture_reset(true);
  fixture_finder(0);
  uint32_t current = fixture_name(1, 0, "Current.txt");
  edit('A');
  edit('B');
  assert(flush_document());
  fixture_finder(0);
  uint32_t target = fixture_name(1, 0, "Target.txt");
  edit('Z');
  assert(flush_document());
  assert(open_document(current, 2));
  raise_app(2);
  edit('C');
  assert(flush_document());
  TextEditMemory previous = text_edit;
  int previous_caret = caret;
  uint32_t previous_revision = active_file_revision;
  TextFile *f = file_by_id(target);
  int slot = (int)(f - documents.files);
  storage[TF_PAYLOAD_BASE + slot * 48 + f->bank * 12][0] ^= 1;
  assert(!open_document(target, 2));
  assert(active_file_id == current &&
         active_file_revision == previous_revision && !strcmp(note, "ABC"));
  assert(caret == previous_caret &&
         !memcmp(&previous, &text_edit, sizeof(previous)));
  message[0] = 0;
  assert(open_document(current, 2));
  assert(!strcmp(note, "ABC"));
  puts("Corrupt text opens preserve active document, caret and Undo; cache "
       "remains safe on retry.");
}
static void test_paint_staging_stops_vm(void){
 fixture_reset(true);uint32_t id=fixture_name(5,0,"Arena.paint");save_pixel(6);
 const char *source="print('kept');gfx.clear(0);gfx.rect(1,2,3,4,5);let frame=function(){gfx.clear(0);};gfx.start();";cr_start(&code_runtime,source,strlen(source));for(int n=0;n<100&&!code_runtime.script_done;n++)cr_step(&code_runtime);assert(code_runtime.running&&code_runtime.command_count);char output[CR_OUTPUT_SIZE];strcpy(output,code_runtime.output);uint8_t commands=code_runtime.command_count;
 assert(open_painting(id));assert(!code_runtime.running&&!code_runtime.js&&!code_timer&&pixel_get(paint,11,9)==6);assert(!strcmp(output,code_runtime.output)&&code_runtime.command_count==commands);assert(!cr_step(&code_runtime));
 cr_start(&code_runtime,"print(42);",10);for(int n=0;n<100&&code_runtime.running;n++)cr_step(&code_runtime);assert(!code_runtime.error&&strstr(code_runtime.output,"42"));
}
int main(void) {
  test_paint_staging_stops_vm();
  test_folder_text_controllers();
  test_multiple_paintings();
  test_failed_operations_keep_ram();
  test_corrupt_text_open_keeps_editor();
  puts("Document UI v2 integration tests passed.");
  return 0;
}
