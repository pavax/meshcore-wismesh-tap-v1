#pragma once

#include "TapUIScreen.h"
#include <string.h>

class UITask;

// Option list for the native 320x240 canvas. A tap returns the chosen row.
class OptionSelectionScreen : public TapUIScreen {
  UITask* _task;
  const char* _options[4];
  uint8_t _count;
  uint8_t _sel;
  char _header[24];

public:
  explicit OptionSelectionScreen(UITask* task)
      : _task(task), _count(0), _sel(0) {
    memset(_options, 0, sizeof(_options));
    _header[0] = 0;
  }
  void open(const char* header, const char* const* options, uint8_t count, uint8_t selected);
  uint8_t selected() const { return _sel; }
  int render(DisplayDriver& display) override;
  bool handleInput(char c) override;
  bool handleTap(int16_t lx, int16_t ly) override;
};
