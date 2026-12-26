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
    /* Continuous stripes avoid isolated eye-like dots at menu size.
     * Match the approved 12px preview, scaling its rows for About. */
    int row=y*12/size;
    bool white=row==1||row==3||row==5||row==8;
    /* Join each expanding shoulder to the row above, enclosing stripes. */
    bool shoulder=y>0&&(x<=edge[y-1]||x>=size-edge[y-1]-1);
    bool outline=y==0||y==size-1||x==edge[y]||x==size-edge[y]-1||shoulder;
    bool ink=outline||!white;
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
