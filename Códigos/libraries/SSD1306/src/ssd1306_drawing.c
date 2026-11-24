#include "ssd1306_drawing.h"
#include "ssd1306_core.h"
#include <stdlib.h>

void ssd1306_draw_pixel(uint8_t col, uint8_t row) {
  uint8_t page = row / SSD1306_PAGE_HEIGHT;
  uint8_t page_offset = row % SSD1306_PAGE_HEIGHT;

  ssd1306_set_column_data(col, page, page_offset, 0x01);
}

void ssd1306_draw_line(int x0, int y0, int x1, int y1) {
  int dx = abs(x1 - x0);
  int sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0);
  int sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;

  while (1) {
    ssd1306_draw_pixel(x0, y0);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) {
      err += dy;
      x0 += sx;
    }
    if (e2 <= dx) {
      err += dx;
      y0 += sy;
    }
  }
}

void ssd1306_draw_rectangle(uint8_t x, uint8_t y, uint8_t w, uint8_t h) {
  ssd1306_draw_line(x, y, x + w - 1, y);
  ssd1306_draw_line(x, y + h - 1, x + w - 1, y + h - 1);
  ssd1306_draw_line(x, y, x, y + h - 1);
  ssd1306_draw_line(x + w - 1, y, x + w - 1, y + h - 1);
}

void ssd1306_draw_rectangle_fill(uint8_t x, uint8_t y, uint8_t w, uint8_t h) {
  for (uint8_t i = 0; i < h; i++) {
    ssd1306_draw_line(x, y + i, x + w - 1, y + i);
  }
}

static void circle_points(int x0, int y0, int r, void (*plot)(int, int, int, int)) {
  int x = r;
  int y = 0;
  int err = 0;

  while (x >= y) {
    plot(x0, y0, x, y);

    y++;
    err += 1 + 2 * y;
    if (2 * (err - x) + 1 > 0) {
      x--;
      err += 1 - 2 * x;
    }
  }
}

static void plot_circle_octants(int x0, int y0, int x, int y) {
  ssd1306_draw_pixel(x0 + x, y0 + y);
  ssd1306_draw_pixel(x0 + y, y0 + x);
  ssd1306_draw_pixel(x0 - y, y0 + x);
  ssd1306_draw_pixel(x0 - x, y0 + y);
  ssd1306_draw_pixel(x0 - x, y0 - y);
  ssd1306_draw_pixel(x0 - y, y0 - x);
  ssd1306_draw_pixel(x0 + y, y0 - x);
  ssd1306_draw_pixel(x0 + x, y0 - y);
}

static void plot_circle_spans(int x0, int y0, int x, int y) {
  ssd1306_draw_line(x0 - x, y0 + y, x0 + x, y0 + y);
  ssd1306_draw_line(x0 - x, y0 - y, x0 + x, y0 - y);
  ssd1306_draw_line(x0 - y, y0 + x, x0 + y, y0 + x);
  ssd1306_draw_line(x0 - y, y0 - x, x0 + y, y0 - x);
}

void ssd1306_draw_circle(int x0, int y0, int r) {
  circle_points(x0, y0, r, plot_circle_octants);
}

void ssd1306_draw_circle_fill(int x0, int y0, int r) {
  circle_points(x0, y0, r, plot_circle_spans);
}

static void plot_ellipse_points(int xc, int yc, int x, int y) {
  ssd1306_draw_pixel(xc + x, yc + y);
  ssd1306_draw_pixel(xc - x, yc + y);
  ssd1306_draw_pixel(xc + x, yc - y);
  ssd1306_draw_pixel(xc - x, yc - y);
}

static void plot_ellipse_spans(int xc, int yc, int x, int y) {
  ssd1306_draw_line(xc - x, yc + y, xc + x, yc + y);
  ssd1306_draw_line(xc - x, yc - y, xc + x, yc - y);
}

static void ellipse_points(int xc, int yc, int rx, int ry, void (*plot)(int, int, int, int)) {
  if (ry == 0) {
    ssd1306_draw_line(xc - rx, yc, xc + rx, yc);
    return;
  }

  long rx2 = (long)rx * rx;
  long ry2 = (long)ry * ry;
  long two_rx2 = 2 * rx2;
  long two_ry2 = 2 * ry2;
  int x = 0;
  int y = ry;
  long px = 0;
  long py = two_rx2 * y;
  long p;

  plot(xc, yc, x, y);

  p = 4 * ry2 - 4 * rx2 * ry + rx2;
  while (px < py) {
    x++;
    px += two_ry2;
    if (p < 0) {
      p += 4 * ry2 + 4 * px;
    } else {
      y--;
      py -= two_rx2;
      p += 4 * ry2 + 4 * px - 4 * py;
    }
    plot(xc, yc, x, y);
  }

  p = ry2 * (4 * (long)x * x + 4 * x + 1) + 4 * rx2 * (y - 1) * (y - 1) - 4 * rx2 * ry2;
  while (y > 0) {
    y--;
    py -= two_rx2;
    if (p > 0) {
      p += 4 * rx2 - 4 * py;
    } else {
      x++;
      px += two_ry2;
      p += 4 * rx2 - 4 * py + 4 * px;
    }
    plot(xc, yc, x, y);
  }
}

void ssd1306_draw_ellipse(int xc, int yc, int rx, int ry) {
  ellipse_points(xc, yc, rx, ry, plot_ellipse_points);
}

void ssd1306_draw_ellipse_fill(int xc, int yc, int rx, int ry) {
  ellipse_points(xc, yc, rx, ry, plot_ellipse_spans);
}

void ssd1306_draw_triangle(int x0, int y0, int x1, int y1, int x2, int y2) {
  ssd1306_draw_line(x0, y0, x1, y1);
  ssd1306_draw_line(x1, y1, x2, y2);
  ssd1306_draw_line(x2, y2, x0, y0);
}

static void swap_int(int *a, int *b) {
  int t = *a;
  *a = *b;
  *b = t;
}

void ssd1306_draw_triangle_fill(int x0, int y0, int x1, int y1, int x2, int y2) {
  if (y0 > y1) {
    swap_int(&y0, &y1);
    swap_int(&x0, &x1);
  }
  if (y1 > y2) {
    swap_int(&y1, &y2);
    swap_int(&x1, &x2);
  }
  if (y0 > y1) {
    swap_int(&y0, &y1);
    swap_int(&x0, &x1);
  }

  if (y0 == y2) {
    return;
  }

  for (int y = y0; y <= y2; y++) {
    int xa = x0 + (y - y0) * (x2 - x0) / (y2 - y0);
    int xb;
    if (y < y1) {
      xb = x0 + (y - y0) * (x1 - x0) / (y1 - y0);
    } else if (y2 != y1) {
      xb = x1 + (y - y1) * (x2 - x1) / (y2 - y1);
    } else {
      xb = x1;
    }

    if (xa > xb) swap_int(&xa, &xb);
    ssd1306_draw_line(xa, y, xb, y);
  }
}
