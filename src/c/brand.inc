/* Original full-circle Pebbletosh mark: symmetric 16-pixel silhouette. */
static void draw_brand_at(GContext*c,int ax,int ay){
 static const uint8_t inset[16]={5,3,2,1,1,0,0,0,0,0,0,1,1,2,3,5};
 const GColor bands[]={GColorGreen,GColorYellow,GColorFromRGB(255,170,170),GColorRed,GColorPurple,GColorCobaltBlue};
 for(int y=0;y<16;y++){
  graphics_context_set_stroke_color(c,theme==THEME_MACOS9?bands[y*6/16]:GColorBlack);
  for(int x=inset[y];x<16-inset[y];x++)graphics_draw_pixel(c,GPoint(ax+x,ay+y));
 }
 graphics_context_set_stroke_color(c,GColorBlack);
}
