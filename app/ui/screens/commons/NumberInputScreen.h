#pragma once

#include "TapUIScreen.h"

class UITask;

// Digit pad for the native 320x240 canvas. The caller reads text() on OK.
class NumberInputScreen : public TapUIScreen {
  UITask* _task;
  char _text[12];
  char _header[24];

  bool handleKey(const char* key);

public:
  explicit NumberInputScreen(UITask* task) : _task(task) {
    _text[0] = 0;
    _header[0] = 0;
  }
  void open(const char* seed, const char* header);
  const char* text() const { return _text; }
  int render(DisplayDriver& display) override;
  bool handleInput(char c) override;
  bool handleTap(int16_t lx, int16_t ly) override;
};
