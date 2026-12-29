#include "OptionSelectionScreen.h"
#include "UITask.h"
#include <stdio.h>
#include <string.h>

static const int TITLE_H = 32;
static const int ROW_H = 40;
static const int ROW_Y0 = TITLE_H + 8;
static const int BTN_H = 28;
static const int BTN_Y = 240 - BTN_H - 4;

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

void OptionSelectionScreen::open(const char* header, const char* const* options,
                                uint8_t count, uint8_t selected) {
  snprintf(_header, sizeof(_header), "%s", header ? header : "");
  _count = count > 4 ? 4 : count;
  for (uint8_t i = 0; i < _count; i++) {
    _options[i] = options ? options[i] : "";
  }
  _sel = selected < _count ? selected : 0;
}

int OptionSelectionScreen::render(DisplayDriver& display) {
  display.setColor(UIColor::title_bkg);
  display.fillRect(0, 0, display.width(), TITLE_H);
  display.setColor(UIColor::title_txt);
  display.setTextSize(1);
  display.drawTextCentered(display.width() / 2, 8, _header);

  for (uint8_t i = 0; i < _count; i++) {
    const int y = ROW_Y0 + i * ROW_H;
    if (i == _sel) {
      display.setColor(UIColor::primary_txt);
      display.fillRect(0, y, display.width(), ROW_H);
      display.setColor(UIColor::window_bkg);
    } else {
      display.setColor(UIColor::primary_txt);
    }
    display.setCursor(12, y + (ROW_H - 16) / 2);
    display.print(_options[i] ? _options[i] : "");
  }

  drawBack(display);
  return 500;
}

bool OptionSelectionScreen::handleInput(char c) {
  if (c == KEY_CANCEL || c == KEY_HOME) {
    _task->cancelOptionInput();
    return true;
  }
  if (c == KEY_UP && _sel > 0) {
    _sel--;
    return true;
  }
  if (c == KEY_DOWN && _sel + 1 < _count) {
    _sel++;
    return true;
  }
  if (c == KEY_ENTER || c == KEY_SELECT) {
    _task->acceptOptionInput(_sel);
    return true;
  }
  return false;
}

bool OptionSelectionScreen::handleTap(int16_t lx, int16_t ly) {
  if (backHit(lx, ly) || ly < TITLE_H) {
    _task->cancelOptionInput();
    return true;
  }
  if (ly >= ROW_Y0 && ly < ROW_Y0 + _count * ROW_H) {
    _sel = (uint8_t)((ly - ROW_Y0) / ROW_H);
    _task->acceptOptionInput(_sel);
    return true;
  }
  return false;
}
