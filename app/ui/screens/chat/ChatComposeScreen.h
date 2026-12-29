#pragma once

#include "TapUIScreen.h"
#include "VirtualKeyboard.h"

class UITask;

class ChatComposeScreen : public TapUIScreen {
  UITask* _task;
  VirtualKeyboard _kb;

public:
  explicit ChatComposeScreen(UITask* task) : _task(task) {}
  void open(const char* peer_name);
  int render(DisplayDriver& display) override;
  bool handleInput(char c) override;
  bool handleTap(int16_t lx, int16_t ly) override;
};
