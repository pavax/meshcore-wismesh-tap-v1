#pragma once

#include <helpers/ui/DisplayDriver.h>

// Chat thread. Index 0 is the newest message, kept at the bottom of the window.
// Older/newer steps move through messages and, when one bubble is taller than
// the thread, through that bubble by line.
class MessageThread {
  int _scroll = 0;
  int _line_scroll = 0;
  int _line_scroll_max = 0;
  int _last = 0;
  int _n = 0;
  int _gap = 0;
  int _line_h = 19;
  int _content_h = 0;
  int _view_y = 0;
  int _thread_h = 0;
  int _scroll_from_top = 0;
  bool _tall = false;

  // Finds the oldest message that still fits above the bottom message.
  // If the bottom message is taller than the thread, keeps only that message
  // and sets how far it can scroll by line.
  void fitVisibleMessages(const int* heights);
  void keepOldestInView(const int* heights);

public:
  // Returns the thread to the newest message.
  void showNewest();
  // Chooses which messages fit. Stops with the oldest message at the top.
  void fitMessages(const int* heights, int totalRows, int content_h, int gap, int line_h, int view_y);
  // Moves toward older messages, including line scroll inside a tall message.
  bool scrollUp();
  // Moves toward newer messages, including line scroll inside a tall message.
  bool scrollDown();
  // Index of the oldest visible message, drawn at the top.
  int topVisibleIndex() const { return _last; }
  // Index of the newest visible message, drawn at the bottom.
  int bottomVisibleIndex() const { return _scroll; }
  // Messages that fit in the window, not the total message count.
  int visibleRowsCount() const { return _n <= 0 ? 0 : (_last - _scroll + 1); }
  // Total messages in the thread, not the messages that fit on screen.
  int totalRows() const { return _n; }
  // True when the thread does not fit, so it needs a scrollbar.
  bool needsScrollbar() const { return _n > 0 && (_scroll > 0 || _last < _n - 1); }
  // True when the bottom message is taller than the thread area and does not fit.
  bool bottomMessageExceedsView() const { return _tall; }
  // Pixels scrolled into a tall message.
  int lineScrollPixels() const { return _line_scroll; }
  // Y of the first bubble. Shifted up when a tall message is line-scrolled.
  int firstBubbleY() const;
  // Draws the scrollbar for the current window.
  void drawScrollbar(DisplayDriver& display) const;
};
