#pragma once

#include <helpers/ui/DisplayDriver.h>

// Chat thread. Index 0 is the newest message, kept at the bottom of the window.
// Older/newer steps move through messages and, when one bubble is taller than
// the thread, through that bubble by line.
class MessageThread {
  int _bottomVisibleIndex = 0;
  int _lineScrollPixels = 0;
  int _lineScrollPixelsMax = 0;
  int _topVisibleIndex = 0;
  int _totalRows = 0;
  int _messageGap = 0;
  int _lineHeight = 19;
  int _contentHeight = 0;
  int _viewY = 0;
  int _threadHeight = 0;
  int _scrollOffset = 0;
  bool _bottomMessageExceedsView = false;

  /**
   * Fits the visible messages into the chat window.
   *
   * heights[i] is the bubble height of message i. Index 0 is the newest message.
   * Starts at the message kept at the bottom and walks toward older messages
   * while the next bubble still fits in the window. The oldest message that
   * still fits becomes the top visible message.
   *
   * Example: window height 140, heights 40, 60, 80, 50.
   * Bottom message is 0. 40 + 60 = 100 fits, 40 + 60 + 80 = 180 does not.
   * Visible messages are 0 and 1, so the top visible message is 1.
   * After scrolling up, bottom message is 1. 60 + 80 = 140 fits.
   * The top visible message is then 2.
   *
   * If the bottom message alone is taller than the window, only that message
   * stays visible and scrolling is by line.
   */
  void fitVisibleMessages(const int* heights);
  void keepOldestInView(const int* heights);

public:
  // Returns the thread to the newest message.
  void showNewest();

  // Chooses which messages fit. Stops with the oldest message at the top.
  void fitMessages(const int* heights, int totalRows, int contentHeight, int messageGap, int lineHeight, int viewY);

  // Moves toward older messages, including line scroll inside a tall message.
  bool scrollUp();

  // Moves toward newer messages, including line scroll inside a tall message.
  bool scrollDown();

  // Index of the oldest visible message, drawn at the top.
  int topVisibleIndex() const { return _topVisibleIndex; }

  // Index of the newest visible message, drawn at the bottom.
  int bottomVisibleIndex() const { return _bottomVisibleIndex; }

  // Messages that fit in the window, not the total message count.
  int visibleRowsCount() const { return _totalRows <= 0 ? 0 : (_topVisibleIndex - _bottomVisibleIndex + 1); }

  // Total messages in the thread, not the messages that fit on screen.
  int totalRows() const { return _totalRows; }

  // True when the thread does not fit, so it needs a scrollbar.
  bool needsScrollbar() const { return _totalRows > 0 && (_bottomVisibleIndex > 0 || _topVisibleIndex < _totalRows - 1); }

  // True when the bottom message is taller than the thread area and does not fit.
  bool bottomMessageExceedsView() const { return _bottomMessageExceedsView; }

  // Pixels scrolled into a tall message.
  int lineScrollPixels() const { return _lineScrollPixels; }

  // Y of the first bubble. Shifted up when a tall message is line-scrolled.
  int firstBubbleY() const;

  // Draws the scrollbar for the current window.
  void drawScrollbar(DisplayDriver& display) const;
};
