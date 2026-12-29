#pragma once

#include <helpers/ui/DisplayDriver.h>

// Chats. Swipe and keys move the selection, and the list follows.
// A tap opens only the already selected row.
class SelectableList {
  int _sel = 0;
  int _scroll = 0;
  int _count = 0;
  int _visible = 1;
  int _row_h = 1;
  int _view_y = 0;

  void follow();

public:
  void reset();
  void setWindow(int count, int visible, int row_h, int view_y);
  bool move(int dir, bool wrap);
  int selected() const { return _sel; }
  int scroll() const { return _scroll; }
  int visible() const { return _visible; }
  int count() const { return _count; }
  bool scrollable() const { return _count > _visible; }
  int indexAtY(int y) const;
  void drawBar(DisplayDriver& display) const;
};
