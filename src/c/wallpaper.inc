/* Flat Mac OS9 reference background; Pebble64-color quantization is85/85/170. */
static void draw_desktop_wallpaper(GContext*c,GRect screen){
 if(theme==THEME_MACOS9&&mac_wallpaper==2){
  graphics_context_set_fill_color(c,GColorFromRGB(99,99,156));graphics_fill_rect(c,screen,0,GCornerNone);
 }else{
  graphics_context_set_fill_color(c,theme==THEME_MACOS9?GColorCadetBlue:GColorWhite);graphics_fill_rect(c,screen,0,GCornerNone);
  graphics_context_set_stroke_color(c,theme==THEME_MACOS9?GColorCobaltBlue:GColorBlack);
  int selected=theme==THEME_MACOS9?mac_wallpaper:pattern;
  for(int y=19;y<screen.size.h;y+=theme==THEME_MACOS9?(selected?12:8):(selected?4:2))for(int x=(y%4)?0:2;x<screen.size.w;x+=theme==THEME_MACOS9?12:4)graphics_draw_pixel(c,GPoint(x,y));
 }
 graphics_context_set_stroke_color(c,GColorBlack);
}
