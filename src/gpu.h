#pragma once
#include <stdint.h>

#define SCREEN_W 320
#define SCREEN_H 240
#define WHITE   0xfff9df
#define INK     0x13122e
#define YELLOW  0xffdf30
#define ORANGE  0xff7635
#define RED     0xff4350
#define MINT    0x53fabe
#define AQUA    0x60eaff
#define GREY    0xb6c8ef
#define PINK    0xff80bd
#define NORMAL  0x808080

enum Font { SMALL, BOLD, BIG };
enum Page { FONT_PAGE, CAST_PAGE, CARS_PAGE, DECOR_PAGE, FX_PAGE,
            SKY1_PAGE, SKY2_PAGE, MID1_PAGE, MID2_PAGE, STREET_PAGE };

void video_init(void);
void present(void);
void load_page(int page, const uint32_t *data, int height);
void title_load(void);
void title_draw(unsigned tick);
void box(int x, int y, int w, int h, int color);
void shade(int x, int y, int w, int h, int color);
void line(int x, int y, int x1, int y1, int color);
void sprite(int page, int x, int y, int u, int v, int w, int h, int tint);
void stretch(int page, int x, int y, int width, int height,
             int u, int v, int w, int h, int tint);
int text_width(const char *s, enum Font face);
void text(int x, int y, const char *s, int color, enum Font face);
void center(int x, int y, const char *s, int color, enum Font face);
void headline(int x, int y, const char *s, int color);
void sparkle(int x, int y, int size, int color);
