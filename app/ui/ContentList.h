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
  // Returns the list to the first row.
  void scrollToTop();
  // Sets the total rows and the visible row count, and clamps the offset.
  void setViewport(int totalRows, int visibleRowsCount, int row_h, int view_y);
  // Moves the content by one row. dir is -1 for up and 1 for down.
  bool scrollByRow(int dir);
  // Index of the first visible item.
  int firstVisibleIndex() const { return _scroll; }
  // Rows that fit in the window, not the number of list items.
  int visibleRowsCount() const { return _visible; }
  // Total rows in the list, not the rows that fit on screen.
  int totalRows() const { return _count; }
  // True when the list has more rows than fit, so it needs a scrollbar.
  bool needsScrollbar() const { return _count > _visible; }
  // Item under y, or -1 if y is outside the visible rows.
  int indexAtY(int y) const;
  // Draws the scrollbar for the current window.
  void drawScrollbar(DisplayDriver& display) const;
};
