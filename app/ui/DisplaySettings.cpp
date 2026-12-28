#include "DisplaySettings.h"
#include "UITask.h"
#include "TapSettings.h"
#include <stdio.h>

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
