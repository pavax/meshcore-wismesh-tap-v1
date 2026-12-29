#pragma once

#include <helpers/ui/DisplayDriver.h>

// Recent and Discover. Swipe moves the content by one row. A tap opens the item.
class ContentList {
  int _scroll = 0;
  int _count = 0;
  int _visible = 1;
  int _row_h = 1;
  int _view_y = 0;

public:
  void reset();
  void setWindow(int count, int visible, int row_h, int view_y);
  bool step(int dir);
  int scroll() const { return _scroll; }
  int visible() const { return _visible; }
  int count() const { return _count; }
  bool scrollable() const { return _count > _visible; }
  int indexAtY(int y) const;
  void drawBar(DisplayDriver& display) const;
};
