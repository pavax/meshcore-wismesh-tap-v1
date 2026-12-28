#pragma once

#include "TapUIScreen.h"

class UITask;
class NodePrefs;

enum KeepDisplayOn : uint8_t {
  KEEP_DISPLAY_USB = 0,
  KEEP_DISPLAY_BLE = 1,
  KEEP_DISPLAY_USB_BLE = 2,
  KEEP_DISPLAY_NEVER = 3
};

KeepDisplayOn tapKeepDisplayOn(NodePrefs* prefs);
bool tapPreviewMessages(NodePrefs* prefs);
bool tapKeepDisplayAwake(NodePrefs* prefs, bool usb_powered, bool phone_connected);

class DisplaySettingsScreen : public TapUIScreen {
  UITask* _task;

public:
  explicit DisplaySettingsScreen(UITask* task) : _task(task) {}
  void open();
  int render(DisplayDriver& display) override;
  bool handleInput(char c) override;
  bool handleTap(int16_t lx, int16_t ly) override;
};

class AutoOffEditScreen : public TapUIScreen {
  UITask* _task;
  char _text[12];

  bool handleKey(const char* key);

public:
  explicit AutoOffEditScreen(UITask* task) : _task(task) { _text[0] = 0; }
  void open();
  int render(DisplayDriver& display) override;
  bool handleInput(char c) override;
  bool handleTap(int16_t lx, int16_t ly) override;
};
