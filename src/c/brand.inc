/* Original full-circle Pebbletosh mark: symmetric 16-pixel silhouette. */
static void draw_brand_sized(GContext*c,int ax,int ay,int size){
 static const uint8_t inset[16]={5,3,2,1,1,0,0,0,0,0,0,1,1,2,3,5};
 static const uint8_t menu_inset[12]={4,2,1,1,0,0,0,0,1,1,2,4};
 const uint8_t *edge=size==12?menu_inset:inset;
 const GColor bands[]={GColorGreen,GColorYellow,GColorFromRGB(255,170,170),GColorRed,GColorPurple,GColorCobaltBlue};
 for(int y=0;y<size;y++){
  graphics_context_set_stroke_color(c,theme==THEME_MACOS9?bands[y*6/size]:GColorBlack);
  for(int x=edge[y];x<size-edge[y];x++)graphics_draw_pixel(c,GPoint(ax+x,ay+y));
 }
 graphics_context_set_stroke_color(c,GColorBlack);
}
static void draw_brand_at(GContext*c,int ax,int ay){draw_brand_sized(c,ax,ay,16);}
/* 12px mark centered in the 18px menu bar, retaining six color bands. */
static void draw_menu_brand(GContext*c){draw_brand_sized(c,7,3,12);}
