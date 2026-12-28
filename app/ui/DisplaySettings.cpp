#include "DisplaySettings.h"
#include "UITask.h"
#include "TapSettings.h"
#include <stdio.h>
#include <string.h>

static const int SET_TITLE_H = 32;
static const int SET_ROW_H = 48;
static const int SET_ROW_Y0 = SET_TITLE_H + 4;
static const int SET_BTN_H = 28;
static const int SET_BTN_Y = 240 - SET_BTN_H - 4;
static const int SET_ROW_COUNT = 4;

static int settingsListBottom() {
  return SET_BTN_Y - 4;
}

static int settingsVisibleRows() {
  int vis = (settingsListBottom() - SET_ROW_Y0) / SET_ROW_H;
  return vis < 1 ? 1 : vis;
}

static int clampSettingsScroll(int scroll) {
  int maxs = SET_ROW_COUNT - settingsVisibleRows();
  if (maxs < 0) maxs = 0;
  if (scroll < 0) return 0;
  if (scroll > maxs) return maxs;
  return scroll;
}

static const char* keepDisplayLabel(KeepDisplayOn mode) {
  switch (mode) {
    case KEEP_DISPLAY_BLE: return "BLE";
    case KEEP_DISPLAY_USB_BLE: return "USB+BLE";
    case KEEP_DISPLAY_NEVER: return "NEVER";
    default: return "USB";
  }
}

static const char* previewMessagesLabel(PreviewMessages mode) {
  switch (mode) {
    case PREVIEW_ALWAYS: return "ALWAYS";
    case PREVIEW_NEVER: return "NEVER";
    default: return "NOT CONNECTED";
  }
}

static void drawValueBox(DisplayDriver& display, int right, int y, const char* value) {
  display.setTextSize(1);
  const int tw = display.getTextWidth(value);
  const int pad_x = 8;
  const int bw = tw + pad_x * 2;
  const int bh = 26;
  const int bx = right - bw;
  display.setColor(UIColor::title_txt);
  display.drawRect(bx, y, bw, bh);
  display.setCursor(bx + pad_x, y + (bh - 16) / 2);
  display.print(value);
}

static void drawSettingsBack(DisplayDriver& display) {
  display.setTextSize(1);
  display.setColor(UIColor::title_txt);
  display.drawRect(8, SET_BTN_Y, display.width() - 16, SET_BTN_H);
  const char* label = "Back";
  const int tw = display.getTextWidth(label);
  display.setCursor(8 + (display.width() - 16 - tw) / 2, SET_BTN_Y + (SET_BTN_H - 19) / 2);
  display.print(label);
}

static bool backHit(int16_t x, int16_t y) {
  return x >= 8 && x < 312 && y >= SET_BTN_Y && y < SET_BTN_Y + SET_BTN_H;
}

void DisplaySettingsScreen::open() {
  _scroll = 0;
}

int DisplaySettingsScreen::render(DisplayDriver& display) {
  TapSettings& settings = _task->settings();
  display.setColor(UIColor::title_bkg);
  display.fillRect(0, 0, display.width(), SET_TITLE_H);
  display.setColor(UIColor::title_txt);
  display.setTextSize(1);
  display.drawTextCentered(display.width() / 2, 8, "Display settings");

  const int visible = settingsVisibleRows();
  _scroll = clampSettingsScroll(_scroll);
  const bool scrollable = SET_ROW_COUNT > visible;
  const int scroll_gutter = scrollable ? 8 : 0;

  struct Row {
    const char* label;
    const char* helper;
    char value[20];
  } rows[4];

  rows[0].label = "Auto turn off Display after";
  rows[0].helper = "0 = always on";
  snprintf(rows[0].value, sizeof(rows[0].value), "%lu s",
           (unsigned long)settings.autoOffDelay());

  rows[1].label = "Keep Display on";
  rows[1].helper = "while power or a phone is connected";
  snprintf(rows[1].value, sizeof(rows[1].value), "%s",
           keepDisplayLabel(settings.keepDisplayOn()));

  rows[2].label = "Preview new Messages";
  rows[2].helper = "";
  snprintf(rows[2].value, sizeof(rows[2].value), "%s",
           previewMessagesLabel(settings.previewMessages()));

  rows[3].label = "Show Clock";
  rows[3].helper = "";
  snprintf(rows[3].value, sizeof(rows[3].value), "%s",
           settings.showClock() ? "On" : "Off");

  for (int row = 0; row < visible; row++) {
    const int i = _scroll + row;
    if (i >= SET_ROW_COUNT) break;
    const int y = SET_ROW_Y0 + row * SET_ROW_H;
    display.setTextSize(1);
    const int value_w = display.getTextWidth(rows[i].value) + 16;
    const int label_w = display.width() - 24 - value_w - scroll_gutter;
    display.setColor(UIColor::primary_txt);
    display.drawTextEllipsized(8, y + 4, label_w > 8 ? label_w : 8, rows[i].label);
    if (rows[i].helper[0]) {
      display.setColor(UIColor::secondary_txt);
      display.setTextSize(0);
      display.drawTextEllipsized(8, y + 24, label_w > 8 ? label_w : 8, rows[i].helper);
    }
    drawValueBox(display, display.width() - 8 - scroll_gutter, y + 10, rows[i].value);
    display.setColor(UIColor::secondary_txt);
    display.fillRect(8, y + SET_ROW_H - 2, display.width() - 16 - scroll_gutter, 1);
  }

  if (scrollable) {
    const int track_x = display.width() - 5;
    const int track_h = visible * SET_ROW_H;
    display.setColor(UIColor::secondary_txt);
    display.fillRect(track_x, SET_ROW_Y0, 3, track_h);
    int maxs = SET_ROW_COUNT - visible;
    int thumb_h = (track_h * visible) / SET_ROW_COUNT;
    if (thumb_h < 3) thumb_h = 3;
    int thumb_y = SET_ROW_Y0 + ((track_h - thumb_h) * _scroll) / maxs;
    display.setColor(UIColor::primary_txt);
    display.fillRect(track_x, thumb_y, 4, thumb_h);
  }

  drawSettingsBack(display);
  return 500;
}

static void applyRow(UITask* task, int row) {
  if (!task) return;
  TapSettings& settings = task->settings();
  if (row == 0) {
    task->openAutoOffEditor();
    return;
  }
  if (row == 1) {
    task->openKeepDisplayOnPicker();
    return;
  }
  if (row == 2) {
    task->openPreviewMessagesPicker();
    return;
  }
  if (row == 3) {
    settings.toggleShowClock();
  }
}

bool DisplaySettingsScreen::handleInput(char c) {
  if (c == KEY_CANCEL || c == KEY_HOME) {
    _task->gotoHomeScreen();
    return true;
  }
  if (c == KEY_UP) {
    _scroll = clampSettingsScroll(_scroll - 1);
    return true;
  }
  if (c == KEY_DOWN) {
    _scroll = clampSettingsScroll(_scroll + 1);
    return true;
  }
  return false;
}

bool DisplaySettingsScreen::handleTap(int16_t lx, int16_t ly) {
  if (backHit(lx, ly) || ly < SET_TITLE_H) {
    _task->gotoHomeScreen();
    return true;
  }
  const int visible = settingsVisibleRows();
  if (ly >= SET_ROW_Y0 && ly < SET_ROW_Y0 + visible * SET_ROW_H && ly < settingsListBottom()) {
    const int row = (ly - SET_ROW_Y0) / SET_ROW_H;
    const int i = clampSettingsScroll(_scroll) + row;
    if (i >= 0 && i < SET_ROW_COUNT) applyRow(_task, i);
    return true;
  }
  return false;
}

static const int PAD_COLS = 3;
static const int PAD_ROWS = 4;
static const int PAD_X = 20;
static const int PAD_Y = 78;
static const int PAD_W = 280;
static const int PAD_H = 124;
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
  drawSettingsBack(display);
  return 200;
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

static const int OPT_ROW_H = 40;
static const int OPT_ROW_Y0 = SET_TITLE_H + 8;

void OptionSelectionInputScreen::open(const char* header, const char* const* options,
                                      uint8_t count, uint8_t selected) {
  snprintf(_header, sizeof(_header), "%s", header ? header : "");
  _count = count > 4 ? 4 : count;
  for (uint8_t i = 0; i < _count; i++) {
    _options[i] = options ? options[i] : "";
  }
  _sel = selected < _count ? selected : 0;
}

int OptionSelectionInputScreen::render(DisplayDriver& display) {
  display.setColor(UIColor::title_bkg);
  display.fillRect(0, 0, display.width(), SET_TITLE_H);
  display.setColor(UIColor::title_txt);
  display.setTextSize(1);
  display.drawTextCentered(display.width() / 2, 8, _header);

  for (uint8_t i = 0; i < _count; i++) {
    const int y = OPT_ROW_Y0 + i * OPT_ROW_H;
    if (i == _sel) {
      display.setColor(UIColor::primary_txt);
      display.fillRect(0, y, display.width(), OPT_ROW_H);
      display.setColor(UIColor::window_bkg);
    } else {
      display.setColor(UIColor::primary_txt);
    }
    display.setCursor(12, y + (OPT_ROW_H - 16) / 2);
    display.print(_options[i] ? _options[i] : "");
  }

  drawSettingsBack(display);
  return 500;
}

bool OptionSelectionInputScreen::handleInput(char c) {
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

bool OptionSelectionInputScreen::handleTap(int16_t lx, int16_t ly) {
  if (backHit(lx, ly) || ly < SET_TITLE_H) {
    _task->cancelOptionInput();
    return true;
  }
  if (ly >= OPT_ROW_Y0 && ly < OPT_ROW_Y0 + _count * OPT_ROW_H) {
    _sel = (uint8_t)((ly - OPT_ROW_Y0) / OPT_ROW_H);
    _task->acceptOptionInput(_sel);
    return true;
  }
  return false;
}
