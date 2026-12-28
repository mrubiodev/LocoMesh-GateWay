#pragma once
#include <stdint.h>
#include <string>
#include <vector>
#define TFT_BLACK 0
#define TFT_CYAN 1
#define TFT_GREEN 2
#define TFT_YELLOW 3
#define TFT_RED 4
#define TFT_WHITE 5
#define TFT_ORANGE 6
struct MCUFRIEND_kbv {
  struct Rect { int x,y,w,h; };
  std::vector<Rect> fills;
  std::vector<std::string> texts;
  void fillRect(int x,int y,int w,int h,uint16_t) { fills.push_back({x,y,w,h}); }
  void drawRect(int,int,int,int,uint16_t) {}
  void setTextSize(int) {}
  void setTextColor(uint16_t) {}
  void setCursor(int,int) {}
  void print(const char* s) { texts.emplace_back(s); }
};
