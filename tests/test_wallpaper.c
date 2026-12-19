#include <pebble.h>
#include <assert.h>
#include <stdio.h>
enum {THEME_SYSTEM3,THEME_MACOS9};static int theme,pattern;static uint8_t mac_wallpaper;static int fills,pixels;static bool mono;static GColor last_fill;
static void wp_color(GContext*c,GColor a){(void)c;if(mono)assert(a==GColorWhite||a==GColorBlack);}
static void wp_fill(GContext*c,GRect r,int a,int b){(void)c;(void)a;(void)b;assert(r.origin.x>=0&&r.origin.y>=0&&r.origin.x+r.size.w<=200&&r.origin.y+r.size.h<=228&&r.size.w>0&&r.size.h>0);fills++;}
static void wp_pixel(GContext*c,GPoint p){(void)c;assert(p.x>=0&&p.x<200&&p.y>=18&&p.y<228);pixels++;}
static void wp_fill_color(GContext*c,GColor color){last_fill=color;wp_color(c,color);}
#define graphics_context_set_fill_color wp_fill_color
#define graphics_context_set_stroke_color wp_color
#define graphics_fill_rect wp_fill
#define graphics_draw_pixel wp_pixel
#include "../src/c/wallpaper.inc"
int main(void){theme=THEME_MACOS9;mac_wallpaper=2;draw_desktop_wallpaper(NULL,GRect(0,0,200,228));assert(fills==1&&!pixels&&last_fill==GColorFromRGB(85,85,170));assert(last_fill==214);int runs=fills;for(int kind=0;kind<2;kind++){mac_wallpaper=kind;fills=pixels=0;draw_desktop_wallpaper(NULL,GRect(0,0,200,228));assert(fills==1&&pixels>100);}mono=true;theme=THEME_SYSTEM3;for(int p=0;p<2;p++)for(int mac=0;mac<3;mac++){pattern=p;mac_wallpaper=mac;fills=pixels=0;draw_desktop_wallpaper(NULL,GRect(0,0,200,228));assert(fills==1&&pixels>0);}printf("Wallpaper tests: %d flat background fill, no bitmap.\n",runs);}
