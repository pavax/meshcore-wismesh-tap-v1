#pragma once

#include <helpers/ui/DisplayDriver.h>

// Recent and Discover. Swipe moves the content by one row. A tap opens the item.
class ContentList {
  int _firstVisibleRowIndex = 0;
  int _totalRows = 0;
  int _visibleRowsCount = 1;
  int _rowHeight = 1;
  int _viewY = 0;

public:
  // Returns the list to the first row.
  void scrollToTop();

  // Sets the total rows and the visible row count, and clamps the first visible row index.
  void setViewport(int totalRows, int visibleRowsCount, int rowHeight, int viewY);

  // Moves the content by one row. direction is -1 for up and 1 for down.
  bool scrollByRow(int direction);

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
