#include "ssd1306_core.h"
#include "ssd1306_drawing.h"
#include <stdint.h>
#include <WString.h>

#pragma once

class SSD1306 {
public:
  SSD1306();
  SSD1306(ssd1306_height_t ssd1306_height);
  void init();
  void clear();
  void setFont(const font_t *font);
  void setScale(uint8_t scale);
  void setCaret(uint8_t col, uint8_t row);
  void print(char c);
  void print(const __FlashStringHelper *fstr);
  void print(const char *str);
  void print(int val);
  void print(float val, uint8_t decimals = 2);
  void print(bool val);
  void drawPixel(uint8_t col, uint8_t row);
  void drawLine(int x0, int y0, int x1, int y1);
  void drawRectangle(uint8_t x, uint8_t y, uint8_t w, uint8_t h);
  void drawRectangleFill(uint8_t x, uint8_t y, uint8_t w, uint8_t h);
  void drawCircle(int x0, int y0, int r);
  void drawCircleFill(int x0, int y0, int r);
  void drawEllipse(int xc, int yc, int rx, int ry);
  void drawEllipseFill(int xc, int yc, int rx, int ry);
  void drawTriangle(int x0, int y0, int x1, int y1, int x2, int y2);
  void drawTriangleFill(int x0, int y0, int x1, int y1, int x2, int y2);
  void update(void);

private:
};