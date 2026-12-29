#pragma once

#include "TapUIScreen.h"
#include "SelectableList.h"

class UITask;

class ChatsListScreen : public TapUIScreen {
  UITask* _task;
  SelectableList _chatsList;

public:
  explicit ChatsListScreen(UITask* task) : _task(task) {}
  void open();
  int render(DisplayDriver& display) override;
  bool handleInput(char c) override;
  bool handleTap(int16_t lx, int16_t ly) override;
};
