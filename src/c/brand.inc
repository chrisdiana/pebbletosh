/* Selectable compact menu/About marks; retain the approved circle fallback. */
static void draw_brand_sized(GContext*c,int ax,int ay,int size){
 static const uint8_t inset[16]={5,3,2,1,1,0,0,0,0,0,0,1,1,2,3,5};
 static const uint8_t menu_inset[12]={4,2,1,1,0,0,0,0,1,1,2,4};
 const uint8_t *edge=size==12?menu_inset:inset;
 static const uint16_t apple12[]={0x18,0x38,0x30,0x1fc,0x3fe,0x3fc,0x7f8,0x7f8,0x7fe,0x3fc,0x1f8,0xc8};
 static const uint16_t apple16[]={0x60,0xe0,0xc0,0xe70,0x1ff8,0x3ffc,0x3ff8,0x7fe0,0x7fe0,0x7ff0,0x7ffc,0x3ffc,0x3ff8,0x1ff0,0xf70,0x630};
 const uint16_t *apple=size==12?apple12:apple16;
 const GColor bands[]={GColorGreen,GColorYellow,(circle_mark?GColorFromRGB(255,170,170):GColorOrange),GColorRed,GColorPurple,GColorCobaltBlue};
 for(int y=0;y<size;y++){
  int sy=y*16/size;
  int band=circle_mark?y*6/size:sy<5?0:sy<7?1:sy<9?2:sy<11?3:sy<13?4:5;
  graphics_context_set_stroke_color(c,theme==THEME_MACOS9?bands[band]:GColorBlack);
  for(int x=0;x<size;x++){
   if(circle_mark?(x<edge[y]||x>=size-edge[y]):!(apple[y]&(1u<<(size-1-x))))continue;
   if(circle_mark&&theme!=THEME_MACOS9){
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
/* Restore the original Apple placement; retain the compact circle unchanged. */
static void draw_menu_brand(GContext*c){draw_brand_sized(c,circle_mark?7:5,circle_mark?3:1,circle_mark?12:16);}
