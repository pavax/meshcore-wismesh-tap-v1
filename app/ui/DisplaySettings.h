#pragma once

#include "TapUIScreen.h"

class UITask;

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
