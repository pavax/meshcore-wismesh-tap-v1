#pragma once

#include "TapUIScreen.h"

class UITask;

class DisplaySettingsScreen : public TapUIScreen {
  UITask* _task;
  int _scroll;

public:
  explicit DisplaySettingsScreen(UITask* task) : _task(task), _scroll(0) {}
  void open();
  int render(DisplayDriver& display) override;
  bool handleInput(char c) override;
  bool handleTap(int16_t lx, int16_t ly) override;
};
