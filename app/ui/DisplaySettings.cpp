#include "DisplaySettings.h"
#include "UITask.h"
#include <helpers/CompanionNodePrefs.h>
#include <helpers/KeyValueStore.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static const char* KEY_KEEP_ON = "tap_keep_on";
static const char* KEY_PREVIEW = "tap_msg_prev";
static const uint32_t AUTO_OFF_MAX_S = 86400;

static const int SET_TITLE_H = 32;
static const int SET_ROW_H = 42;
static const int SET_ROW_Y0 = SET_TITLE_H + 4;
static const int SET_BTN_H = 28;
static const int SET_BTN_Y = 240 - SET_BTN_H - 4;

static bool customGet(NodePrefs* prefs, const char* key, char* value, size_t value_sz) {
  if (!prefs || !value || value_sz < 2) return false;
  KeyValueStore* custom = prefs->getCustom();
  if (!custom) return false;
  // MeshCore writes value[max_len] = 0, so keep one spare byte.
  if (!custom->getByKey(key, value, value_sz - 1)) return false;
  return value[0] != 0;
}

static bool customSet(NodePrefs* prefs, const char* key, const char* value) {
  if (!prefs || !key || !value) return false;
  KeyValueStore* custom = prefs->getCustom();
  return custom && custom->setByKey(key, value);
}

static void saveNow(UITask* task) {
  if (task && task->getMesh()) task->getMesh()->savePrefs();
}

KeepDisplayOn tapKeepDisplayOn(NodePrefs* prefs) {
  char buf[16];
  if (!customGet(prefs, KEY_KEEP_ON, buf, sizeof(buf))) return KEEP_DISPLAY_USB;
  if (strcmp(buf, "ble") == 0) return KEEP_DISPLAY_BLE;
  if (strcmp(buf, "usb+ble") == 0) return KEEP_DISPLAY_USB_BLE;
  if (strcmp(buf, "never") == 0) return KEEP_DISPLAY_NEVER;
  return KEEP_DISPLAY_USB;
}

static const char* keepDisplayValue(KeepDisplayOn mode) {
  switch (mode) {
    case KEEP_DISPLAY_BLE: return "ble";
    case KEEP_DISPLAY_USB_BLE: return "usb+ble";
    case KEEP_DISPLAY_NEVER: return "never";
    default: return "usb";
  }
}

static const char* keepDisplayLabel(KeepDisplayOn mode) {
  switch (mode) {
    case KEEP_DISPLAY_BLE: return "BLE";
    case KEEP_DISPLAY_USB_BLE: return "USB+BLE";
    case KEEP_DISPLAY_NEVER: return "NEVER";
    default: return "USB";
  }
}

static void tapSetKeepDisplayOn(NodePrefs* prefs, KeepDisplayOn mode) {
  customSet(prefs, KEY_KEEP_ON, keepDisplayValue(mode));
}

bool tapPreviewMessages(NodePrefs* prefs) {
  char buf[8];
  if (!customGet(prefs, KEY_PREVIEW, buf, sizeof(buf))) return true;
  return strcmp(buf, "0") != 0;
}

static void tapSetPreviewMessages(NodePrefs* prefs, bool on) {
  customSet(prefs, KEY_PREVIEW, on ? "1" : "0");
}

bool tapKeepDisplayAwake(NodePrefs* prefs, bool usb_powered, bool phone_connected) {
  switch (tapKeepDisplayOn(prefs)) {
    case KEEP_DISPLAY_BLE: return phone_connected;
    case KEEP_DISPLAY_USB_BLE: return usb_powered || phone_connected;
    case KEEP_DISPLAY_NEVER: return false;
    default: return usb_powered;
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

void DisplaySettingsScreen::open() {}

int DisplaySettingsScreen::render(DisplayDriver& display) {
  NodePrefs* prefs = _task->getNodePrefs();
  display.setColor(UIColor::title_bkg);
  display.fillRect(0, 0, display.width(), SET_TITLE_H);
  display.setColor(UIColor::title_txt);
  display.setTextSize(1);
  display.drawTextCentered(display.width() / 2, 8, "Display settings");

  struct Row {
    const char* label;
    const char* helper;
    char value[16];
  } rows[4];

  rows[0].label = "Auto turn off Display after";
  rows[0].helper = "0 = always on";
  snprintf(rows[0].value, sizeof(rows[0].value), "%lu s",
           (unsigned long)(prefs ? prefs->ui_auto_off_delay : 0));

  rows[1].label = "Keep Display on";
  rows[1].helper = "while power or a phone is connected";
  snprintf(rows[1].value, sizeof(rows[1].value), "%s",
           keepDisplayLabel(tapKeepDisplayOn(prefs)));

  rows[2].label = "Preview new Messages";
  rows[2].helper = "";
  snprintf(rows[2].value, sizeof(rows[2].value), "%s",
           tapPreviewMessages(prefs) ? "On" : "Off");

  rows[3].label = "Show Clock";
  rows[3].helper = "";
  snprintf(rows[3].value, sizeof(rows[3].value), "%s",
           (prefs && prefs->ui_show_clock) ? "On" : "Off");

  for (int i = 0; i < 4; i++) {
    const int y = SET_ROW_Y0 + i * SET_ROW_H;
    display.setTextSize(1);
    const int value_w = display.getTextWidth(rows[i].value) + 16;
    const int label_w = display.width() - 24 - value_w;
    display.setColor(UIColor::primary_txt);
    display.drawTextEllipsized(8, y + 2, label_w > 8 ? label_w : 8, rows[i].label);
    if (rows[i].helper[0]) {
      display.setColor(UIColor::secondary_txt);
      display.setTextSize(0);
      display.drawTextEllipsized(8, y + 20, label_w > 8 ? label_w : 8, rows[i].helper);
    }
    drawValueBox(display, display.width() - 8, y + 6, rows[i].value);
    display.setColor(UIColor::secondary_txt);
    display.fillRect(8, y + SET_ROW_H - 2, display.width() - 16, 1);
  }

  drawSettingsBack(display);
  return 500;
}

static void applyRow(UITask* task, int row) {
  NodePrefs* prefs = task ? task->getNodePrefs() : nullptr;
  if (!task || !prefs) return;
  if (row == 0) {
    task->openAutoOffEditor();
    return;
  }
  if (row == 1) {
    KeepDisplayOn next = (KeepDisplayOn)((tapKeepDisplayOn(prefs) + 1) % 4);
    tapSetKeepDisplayOn(prefs, next);
    saveNow(task);
    return;
  }
  if (row == 2) {
    tapSetPreviewMessages(prefs, !tapPreviewMessages(prefs));
    saveNow(task);
    return;
  }
  if (row == 3) {
    prefs->ui_show_clock = prefs->ui_show_clock ? 0 : 1;
    saveNow(task);
  }
}

bool DisplaySettingsScreen::handleInput(char c) {
  if (c == KEY_CANCEL || c == KEY_HOME) {
    _task->gotoHomeScreen();
    return true;
  }
  return false;
}

bool DisplaySettingsScreen::handleTap(int16_t lx, int16_t ly) {
  if (backHit(lx, ly) || ly < SET_TITLE_H) {
    _task->gotoHomeScreen();
    return true;
  }
  if (ly >= SET_ROW_Y0 && ly < SET_ROW_Y0 + 4 * SET_ROW_H) {
    applyRow(_task, (ly - SET_ROW_Y0) / SET_ROW_H);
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

void AutoOffEditScreen::open() {
  NodePrefs* prefs = _task->getNodePrefs();
  snprintf(_text, sizeof(_text), "%lu",
           (unsigned long)(prefs ? prefs->ui_auto_off_delay : 0));
}

int AutoOffEditScreen::render(DisplayDriver& display) {
  display.setColor(UIColor::title_txt);
  display.setTextSize(1);
  display.setCursor(8, 8);
  display.print("Seconds (OK=save)");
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

static bool saveAutoOff(UITask* task, const char* text) {
  if (!text || !text[0]) {
    task->showAlert("Enter seconds", 1000);
    return false;
  }
  for (const char* p = text; *p; p++) {
    if (!isdigit((unsigned char)*p)) {
      task->showAlert("Numbers only", 1000);
      return false;
    }
  }
  unsigned long value = strtoul(text, nullptr, 10);
  if (value > AUTO_OFF_MAX_S) {
    task->showAlert("Max 86400 s", 1000);
    return false;
  }
  NodePrefs* prefs = task->getNodePrefs();
  if (prefs) {
    prefs->ui_auto_off_delay = (uint32_t)value;
    saveNow(task);
    task->refreshAutoOff();
  }
  return true;
}

bool AutoOffEditScreen::handleKey(const char* key) {
  if (!key) return false;
  if (strcmp(key, "Del") == 0) {
    size_t n = strlen(_text);
    if (n > 0) _text[n - 1] = 0;
    return true;
  }
  if (strcmp(key, "OK") == 0) {
    if (saveAutoOff(_task, _text)) _task->openDisplaySettings();
    return true;
  }
  if (key[0] >= '0' && key[0] <= '9' && key[1] == 0) {
    appendDigit(_text, sizeof(_text), key[0]);
    return true;
  }
  return false;
}

bool AutoOffEditScreen::handleInput(char c) {
  if (c == KEY_CANCEL || c == KEY_HOME) {
    _task->openDisplaySettings();
    return true;
  }
  if (c == KEY_ENTER || c == KEY_SELECT) {
    return handleKey("OK");
  }
  return false;
}

bool AutoOffEditScreen::handleTap(int16_t lx, int16_t ly) {
  if (backHit(lx, ly)) {
    _task->openDisplaySettings();
    return true;
  }
  const int key = padKeyAt(lx, ly);
  if (key < 0) return false;
  return handleKey(PAD_KEYS[key / PAD_COLS][key % PAD_COLS]);
}
