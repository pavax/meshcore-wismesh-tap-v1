#include "VirtualKeyboard.h"
#include <helpers/ui/UIScreen.h>
#include <string.h>
#include <ctype.h>

namespace {

enum Special : char { SHIFT = 1, DELETE, BACK, SPACEBAR, CONFIRM };

struct Key {
  uint8_t row;
  uint16_t x;
  uint8_t w;
  char plain;
  char shifted;
};

const int TOP = 48;    // height of the text area
const int ROW_H = 38;

const Key KEYS[] = {
  {0,   0, 32, '1', '!'}, {0,  32, 32, '2', '@'}, {0,  64, 32, '3', '#'}, {0,  96, 32, '4', '$'},
  {0, 128, 32, '5', '%'}, {0, 160, 32, '6', '^'}, {0, 192, 32, '7', '&'}, {0, 224, 32, '8', '*'},
  {0, 256, 32, '9', '('}, {0, 288, 32, '0', ')'},

  {1,   0, 32, 'q', 'Q'}, {1,  32, 32, 'w', 'W'}, {1,  64, 32, 'e', 'E'}, {1,  96, 32, 'r', 'R'},
  {1, 128, 32, 't', 'T'}, {1, 160, 32, 'y', 'Y'}, {1, 192, 32, 'u', 'U'}, {1, 224, 32, 'i', 'I'},
  {1, 256, 32, 'o', 'O'}, {1, 288, 32, 'p', 'P'},

  {2,   0, 48, 'a', 'A'}, {2,  48, 32, 's', 'S'}, {2,  80, 32, 'd', 'D'}, {2, 112, 32, 'f', 'F'},
  {2, 144, 32, 'g', 'G'}, {2, 176, 32, 'h', 'H'}, {2, 208, 32, 'j', 'J'}, {2, 240, 32, 'k', 'K'},
  {2, 272, 48, 'l', 'L'},

  {3,   0, 48, SHIFT, SHIFT}, {3,  48, 32, 'z', 'Z'}, {3,  80, 32, 'x', 'X'}, {3, 112, 32, 'c', 'C'},
  {3, 144, 32, 'v', 'V'}, {3, 176, 32, 'b', 'B'}, {3, 208, 32, 'n', 'N'}, {3, 240, 32, 'm', 'M'},
  {3, 272, 48, DELETE, DELETE},

  {4,   0, 48, BACK, BACK}, {4,  48, 32, ',', ';'}, {4,  80, 32, '?', '/'},
  {4, 112, 96, SPACEBAR, SPACEBAR}, {4, 208, 32, '.', ':'}, {4, 240, 32, '-', '_'},
  {4, 272, 48, CONFIRM, CONFIRM},
};
const uint8_t KEY_COUNT = sizeof(KEYS) / sizeof(KEYS[0]);

int keyY(const Key& k) { return TOP + k.row * ROW_H; }

// Key under a point; the last row also takes the leftover pixels below it.
int keyAt(int x, int y) {
  int row = (y - TOP) / ROW_H;
  if (row > 4) row = 4;
  for (int i = 0; i < KEY_COUNT; i++) {
    if (KEYS[i].row == row && x >= KEYS[i].x && x < KEYS[i].x + KEYS[i].w) return i;
  }
  return -1;
}

}  // namespace

void VirtualKeyboard::begin(const char* seed, const char* header) {
  snprintf(_text, sizeof(_text), "%s", seed ? seed : "");
  snprintf(_header, sizeof(_header), "%s", header ? header : "");
  _shift = false;
  _selected = 0;
}

void VirtualKeyboard::append(char ch) {
  size_t n = strlen(_text);
  if (n >= MAX_LEN) return;
  _text[n] = ch;
  _text[n + 1] = 0;
}

// A name set in the phone app may hold UTF-8, so take the whole character.
void VirtualKeyboard::removeLast() {
  size_t n = strlen(_text);
  while (n > 0 && ((unsigned char)_text[--n] & 0xC0) == 0x80) {}
  _text[n] = 0;
}

void VirtualKeyboard::draw(DisplayDriver& display) {
  const int left = 4;
  const int text_y = 26;
  const int max_w = display.width() - 10;

  display.setTextSize(1);
  display.setColor(UIColor::title_txt);
  display.setCursor(left, 4);
  display.print(_header);

  display.drawTextEllipsized(left, text_y, max_w, _text);
  int text_w = display.getTextWidth(_text);
  if (text_w > max_w) text_w = max_w;
  display.fillRect(left + text_w + 1, text_y, 2, 16);

  display.setColor(UIColor::primary_txt);
  for (const Key& k : KEYS) {
    display.drawRect(k.x, keyY(k), k.w, ROW_H);
    const char ch = _shift ? k.shifted : k.plain;
    const char one[2] = { ch, 0 };
    const char* label = one;
    switch (ch) {
      case SHIFT:    label = "Shift"; break;
      case DELETE:   label = "Del";   break;
      case BACK:     label = "Back";  break;
      case SPACEBAR: label = "Space"; break;
      case CONFIRM:  label = "OK";    break;
    }
    display.setCursor(k.x + (k.w - display.getTextWidth(label)) / 2, keyY(k) + (ROW_H - 18) / 2);
    display.print(label);
  }
}

void VirtualKeyboard::press(uint8_t key, Action& action, char& out_ch) {
  _selected = key;
  const char ch = _shift ? KEYS[key].shifted : KEYS[key].plain;
  switch (ch) {
    case SHIFT:
      _shift = !_shift;
      return;
    case DELETE:
      removeLast();
      action = Backspace;
      return;
    case BACK:
      action = Cancel;
      return;
    case CONFIRM:
      action = Enter;
      return;
    case SPACEBAR:
      out_ch = ' ';
      action = Space;
      break;
    default:
      out_ch = ch;
      action = Char;
      if (isalpha((unsigned char)ch)) _shift = false;
  }
  append(out_ch);
}

bool VirtualKeyboard::handleTap(int16_t x, int16_t y, Action& action, char& out_ch) {
  action = None;
  out_ch = 0;
  if (y < TOP) return false;
  const int key = keyAt(x, y);
  if (key < 0) return false;
  press(key, action, out_ch);
  return true;
}

bool VirtualKeyboard::handleKey(char c, Action& action, char& out_ch) {
  action = None;
  out_ch = 0;
  switch (c) {
    case KEY_LEFT:
    case KEY_PREV:
      _selected = (_selected + KEY_COUNT - 1) % KEY_COUNT;
      return true;
    case KEY_RIGHT:
    case KEY_NEXT:
      _selected = (_selected + 1) % KEY_COUNT;
      return true;
    case KEY_UP:
    case KEY_DOWN: {
      const Key& k = KEYS[_selected];
      const int y = keyY(k) + (c == KEY_UP ? -ROW_H : ROW_H);
      if (y >= TOP && y < TOP + 5 * ROW_H) _selected = keyAt(k.x + k.w / 2, y);
      return true;
    }
    case KEY_CANCEL:
      action = Cancel;
      return true;
    case KEY_ENTER:
    case KEY_SELECT:
      press(_selected, action, out_ch);
      return true;
  }
  return false;
}
