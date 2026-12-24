/* Original full-circle Pebbletosh mark with color or monochrome bands. */
static void draw_brand_sized(GContext*c,int ax,int ay,int size){
 static const uint8_t inset[16]={5,3,2,1,1,0,0,0,0,0,0,1,1,2,3,5};
 static const uint8_t menu_inset[12]={4,2,1,1,0,0,0,0,1,1,2,4};
 const uint8_t *edge=size==12?menu_inset:inset;
 const GColor bands[]={GColorGreen,GColorYellow,GColorFromRGB(255,170,170),GColorRed,GColorPurple,GColorCobaltBlue};
 for(int y=0;y<size;y++){
  graphics_context_set_stroke_color(c,theme==THEME_MACOS9?bands[y*6/size]:GColorBlack);
  for(int x=edge[y];x<size-edge[y];x++){
   if(theme!=THEME_MACOS9){
    /* Horizontal line screens become denser through six light-to-dark bands. */
    static const uint8_t screen[2][4]={{0,2,1,3},{4,6,5,7}};
    int mirrored=x<size/2?x:size-1-x;
    bool outline=y==0||y==size-1||x==edge[y]||x==size-edge[y]-1;
    bool ink=outline||screen[y&1][mirrored&3]<(y*6/size)*8/5;
    graphics_context_set_stroke_color(c,ink?GColorBlack:GColorWhite);
   }
   graphics_draw_pixel(c,GPoint(ax+x,ay+y));
  }
 }
 graphics_context_set_stroke_color(c,GColorBlack);
}
static void draw_brand_at(GContext*c,int ax,int ay){draw_brand_sized(c,ax,ay,16);}
/* 12px mark centered in the 18px menu bar, retaining six color bands. */
static void draw_menu_brand(GContext*c){draw_brand_sized(c,7,3,12);}
