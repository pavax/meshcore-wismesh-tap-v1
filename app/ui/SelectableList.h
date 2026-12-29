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
  // Selects the first chat and returns the list to the top.
  void resetSelection();
  // Sets the total rows and the visible row count, then keeps the selection on screen.
  void setViewport(int totalRows, int visibleRowsCount, int row_h, int view_y);
  // Moves the selection by dir. wrap continues from the other end.
  bool moveSelection(int dir, bool wrap);
  // Index of the selected item.
  int selectedIndex() const { return _sel; }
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
