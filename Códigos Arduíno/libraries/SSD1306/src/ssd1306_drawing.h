#ifndef SSD1306_DRAWING_H
#define SSD1306_DRAWING_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void ssd1306_draw_pixel(uint8_t col, uint8_t row);
void ssd1306_draw_line(int x0, int y0, int x1, int y1);
void ssd1306_draw_rectangle(uint8_t x, uint8_t y, uint8_t w, uint8_t h);
void ssd1306_draw_rectangle_fill(uint8_t x, uint8_t y, uint8_t w, uint8_t h);
void ssd1306_draw_circle(int x0, int y0, int r);
void ssd1306_draw_circle_fill(int x0, int y0, int r);
void ssd1306_draw_ellipse(int xc, int yc, int rx, int ry);
void ssd1306_draw_ellipse_fill(int xc, int yc, int rx, int ry);
void ssd1306_draw_triangle(int x0, int y0, int x1, int y1, int x2, int y2);
void ssd1306_draw_triangle_fill(int x0, int y0, int x1, int y1, int x2, int y2);

#ifdef __cplusplus
}
#endif

#endif
