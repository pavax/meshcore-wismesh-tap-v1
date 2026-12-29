#pragma once

#include <helpers/ui/DisplayDriver.h>

// Chats. Swipe and keys move the selection, and the list follows.
// A tap opens only the already selected row.
class SelectableList {
  int _selectedIndex = 0;
  int _firstVisibleRowIndex = 0;
  int _totalRows = 0;
  int _visibleRowsCount = 1;
  int _rowHeight = 1;
  int _viewY = 0;

  void follow();

public:
  // Selects the first chat and returns the list to the top.
  void resetSelection();

  // Sets the total rows and the visible row count, then keeps the selection on screen.
  void setViewport(int totalRows, int visibleRowsCount, int rowHeight, int viewY);

  // Moves the selection by direction. wrap continues from the other end.
  bool moveSelection(int direction, bool wrap);

  // Index of the selected item.
  int selectedIndex() const { return _selectedIndex; }

  // Index of the first visible row.
  int firstVisibleRowIndex() const { return _firstVisibleRowIndex; }

  // Rows that fit in the window, not the number of list items.
  int visibleRowsCount() const { return _visibleRowsCount; }

  // Total rows in the list, not the rows that fit on screen.
  int totalRows() const { return _totalRows; }

  // True when the list has more rows than fit, so it needs a scrollbar.
  bool needsScrollbar() const { return _totalRows > _visibleRowsCount; }

  // Row index under yPosition, or -1 if yPosition is outside the visible rows.
  int rowIndexAtYPosition(int yPosition) const;

  // Draws the scrollbar for the current window.
  void drawScrollbar(DisplayDriver& display) const;
};
