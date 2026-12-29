#include "NumberInputScreen.h"
#include "UITask.h"
#include <stdio.h>
#include <string.h>

static const int PAD_COLS = 3;
static const int PAD_ROWS = 4;
static const int PAD_X = 20;
static const int PAD_Y = 78;
static const int PAD_W = 280;
static const int PAD_H = 124;
static const int BTN_H = 28;
static const int BTN_Y = 240 - BTN_H - 4;
static const char* PAD_KEYS[PAD_ROWS][PAD_COLS] = {
  {"1", "2", "3"},
  {"4", "5", "6"},
  {"7", "8", "9"},
  {"Del", "0", "OK"}
};

static int padKeyAt(int16_t x, int16_t y) {
  if (x < PAD_X || y < PAD_Y || x >= PAD_X + PAD_W || y >= PAD_Y + PAD_H) return -1;
  const int cw = PAD_W / PAD_COLS;
  const int rh = PAD_H / PAD_ROWS;
  const int col = (x - PAD_X) / cw;
  const int row = (y - PAD_Y) / rh;
  if (col < 0 || col >= PAD_COLS || row < 0 || row >= PAD_ROWS) return -1;
  return row * PAD_COLS + col;
}

static void drawBack(DisplayDriver& display) {
  display.setTextSize(1);
  display.setColor(UIColor::title_txt);
  display.drawRect(8, BTN_Y, display.width() - 16, BTN_H);
  const char* label = "Back";
  const int tw = display.getTextWidth(label);
  display.setCursor(8 + (display.width() - 16 - tw) / 2, BTN_Y + (BTN_H - 19) / 2);
  display.print(label);
}

static bool backHit(int16_t x, int16_t y) {
  return x >= 8 && x < 312 && y >= BTN_Y && y < BTN_Y + BTN_H;
}

static void appendDigit(char* text, size_t text_sz, char digit) {
  size_t n = strlen(text);
  if (n == 1 && text[0] == '0') {
    text[0] = digit;
    text[1] = 0;
    return;
  }
  if (n >= 5 || n + 1 >= text_sz) return;
  text[n] = digit;
  text[n + 1] = 0;
}

void NumberInputScreen::open(const char* seed, const char* header) {
  snprintf(_text, sizeof(_text), "%s", seed ? seed : "");
  snprintf(_header, sizeof(_header), "%s", header ? header : "");
}

int NumberInputScreen::render(DisplayDriver& display) {
  display.setColor(UIColor::title_txt);
  display.setTextSize(1);
  display.setCursor(8, 8);
  display.print(_header);
  display.drawTextEllipsized(8, 36, display.width() - 16, _text[0] ? _text : "0");

  const int cw = PAD_W / PAD_COLS;
  const int rh = PAD_H / PAD_ROWS;
  for (int row = 0; row < PAD_ROWS; row++) {
    for (int col = 0; col < PAD_COLS; col++) {
      const int x = PAD_X + col * cw;
      const int y = PAD_Y + row * rh;
      display.drawRect(x, y, cw, rh);
      const char* label = PAD_KEYS[row][col];
      const int tw = display.getTextWidth(label);
      display.setCursor(x + (cw - tw) / 2, y + (rh - 16) / 2);
      display.print(label);
    }
  }
  drawBack(display);
  return 200;
}

bool NumberInputScreen::handleKey(const char* key) {
  if (!key) return false;
  if (strcmp(key, "Del") == 0) {
    size_t n = strlen(_text);
    if (n > 0) _text[n - 1] = 0;
    return true;
  }
  if (strcmp(key, "OK") == 0) {
    _task->acceptNumberInput(_text);
    return true;
  }
  if (key[0] >= '0' && key[0] <= '9' && key[1] == 0) {
    appendDigit(_text, sizeof(_text), key[0]);
    return true;
  }
  return false;
}

bool NumberInputScreen::handleInput(char c) {
  if (c == KEY_CANCEL || c == KEY_HOME) {
    _task->cancelNumberInput();
    return true;
  }
  if (c == KEY_ENTER || c == KEY_SELECT) {
    return handleKey("OK");
  }
  return false;
}

bool NumberInputScreen::handleTap(int16_t lx, int16_t ly) {
  if (backHit(lx, ly)) {
    _task->cancelNumberInput();
    return true;
  }
  const int key = padKeyAt(lx, ly);
  if (key < 0) return false;
  return handleKey(PAD_KEYS[key / PAD_COLS][key % PAD_COLS]);
}
