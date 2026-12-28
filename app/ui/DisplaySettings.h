#pragma once

#include "TapUIScreen.h"
#include <string.h>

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

class OptionSelectionInputScreen : public TapUIScreen {
  UITask* _task;
  const char* _options[4];
  uint8_t _count;
  uint8_t _sel;
  char _header[24];

public:
  explicit OptionSelectionInputScreen(UITask* task)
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
