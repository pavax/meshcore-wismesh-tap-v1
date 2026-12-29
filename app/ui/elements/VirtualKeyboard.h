#pragma once

#include <helpers/ui/DisplayDriver.h>
#include <Arduino.h>

// On-screen keyboard for the native 320x240 canvas, laid out like a phone keyboard.
class VirtualKeyboard {
public:
  enum Action { None, Char, Backspace, Enter, Cancel, Space };

  void begin(const char* seed, const char* header);
  void draw(DisplayDriver& display);
  // Takes a tap in the coordinates of draw(). Returns true if it hit something.
  bool handleTap(int16_t x, int16_t y, Action& action, char& out_ch);
  // Hardware button: moves the selection or presses the selected key.
  bool handleKey(char c, Action& action, char& out_ch);

  const char* text() const { return _text; }

private:
  static const int MAX_LEN = 48;

  char _text[MAX_LEN + 1];
  char _header[20];
  bool _shift = false;
  uint8_t _selected = 0;

  void append(char ch);
  void removeLast();
  void press(uint8_t key, Action& action, char& out_ch);
};
