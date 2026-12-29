#include "DisplaySettingsScreen.h"
#include "UITask.h"
#include "TapSettings.h"
#include <stdio.h>

static const int SET_TITLE_H = 32;
static const int SET_ROW_H = 48;
static const int SET_ROW_Y0 = SET_TITLE_H + 4;
static const int SET_BTN_H = 28;
static const int SET_BTN_Y = 240 - SET_BTN_H - 4;
static const int SET_TOTAL_ROWS = 4;

static int settingsListBottom() {
  return SET_BTN_Y - 4;
}

// Rows that fit in the settings window, not the total setting count.
static int settingsVisibleRowsCount() {
  int visibleRowsCount = (settingsListBottom() - SET_ROW_Y0) / SET_ROW_H;
  return visibleRowsCount < 1 ? 1 : visibleRowsCount;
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
  _settingsList.scrollToTop();
}

int DisplaySettingsScreen::render(DisplayDriver& display) {
  TapSettings& settings = _task->settings();
  display.setColor(UIColor::title_bkg);
  display.fillRect(0, 0, display.width(), SET_TITLE_H);
  display.setColor(UIColor::title_txt);
  display.setTextSize(1);
  display.drawTextCentered(display.width() / 2, 8, "Display settings");

  const int visibleRowsCount = settingsVisibleRowsCount();
  _settingsList.setViewport(SET_TOTAL_ROWS, visibleRowsCount, SET_ROW_H, SET_ROW_Y0);
  const int scrollGutter = _settingsList.needsScrollbar() ? 8 : 0;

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

  rows[2].label = "Preview Messages";
  rows[2].helper = "";
  snprintf(rows[2].value, sizeof(rows[2].value), "%s",
           previewMessagesLabel(settings.previewMessages()));

  rows[3].label = "Show Clock";
  rows[3].helper = "";
  snprintf(rows[3].value, sizeof(rows[3].value), "%s",
           settings.showClock() ? "On" : "Off");

  for (int row = 0; row < _settingsList.visibleRowsCount(); row++) {
    const int index = _settingsList.firstVisibleRowIndex() + row;
    if (index >= SET_TOTAL_ROWS) break;
    const int rowY = SET_ROW_Y0 + row * SET_ROW_H;
    display.setTextSize(1);
    const int valueWidth = display.getTextWidth(rows[index].value) + 16;
    const int labelWidth = display.width() - 24 - valueWidth - scrollGutter;
    display.setColor(UIColor::primary_txt);
    display.drawTextEllipsized(8, rowY + 4, labelWidth > 8 ? labelWidth : 8, rows[index].label);
    if (rows[index].helper[0]) {
      display.setColor(UIColor::secondary_txt);
      display.setTextSize(0);
      display.drawTextEllipsized(8, rowY + 24, labelWidth > 8 ? labelWidth : 8, rows[index].helper);
    }
    drawValueBox(display, display.width() - 8 - scrollGutter, rowY + 10, rows[index].value);
    display.setColor(UIColor::secondary_txt);
    display.fillRect(8, rowY + SET_ROW_H - 2, display.width() - 16 - scrollGutter, 1);
  }

  _settingsList.drawScrollbar(display);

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
  _settingsList.setViewport(SET_TOTAL_ROWS, settingsVisibleRowsCount(), SET_ROW_H, SET_ROW_Y0);
  if (c == KEY_UP) return _settingsList.scrollByRow(-1);
  if (c == KEY_DOWN) return _settingsList.scrollByRow(1);
  return false;
}

bool DisplaySettingsScreen::handleTap(int16_t lx, int16_t ly) {
  if (backHit(lx, ly) || ly < SET_TITLE_H) {
    _task->gotoHomeScreen();
    return true;
  }
  _settingsList.setViewport(SET_TOTAL_ROWS, settingsVisibleRowsCount(), SET_ROW_H, SET_ROW_Y0);
  if (ly < settingsListBottom()) {
    const int index = _settingsList.rowIndexAtYPosition(ly);
    if (index >= 0) applyRow(_task, index);
    if (index >= 0) return true;
  }
  return false;
}
