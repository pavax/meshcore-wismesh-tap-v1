#pragma once

#include "TapUIScreen.h"
#include "SettingsList.h"

class UITask;

class DisplaySettingsScreen : public TapUIScreen {
  UITask* _task;
  SettingsList _settingsList;

public:
  explicit DisplaySettingsScreen(UITask* task) : _task(task) {}
  void open();
  int render(DisplayDriver& display) override;
  bool handleInput(char c) override;
  bool handleTap(int16_t lx, int16_t ly) override;
};
