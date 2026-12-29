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
  bool _keepTopVisible = false;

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
   * After scrolling up, the top moves to message 2. 40 + 60 + 80 = 180 does not
   * fit, so the bottom message is dropped. Visible messages are 1 and 2.
   *
   * If the bottom message alone is taller than the window, only that message
   * stays visible and scrolling is by line.
   */
  void fitVisibleMessages(const int* heights);

  /**
   * Keeps the oldest message at the top once the window is full.
   *
   * heights[i] is the bubble height of message i. Index 0 is the newest message.
   * Runs after the visible messages are fitted. If the oldest message is already
   * at the top, and the next newer message can come back in at the bottom while
   * the oldest stays at the top, the bottom message moves toward that newer
   * message and the visible messages are fitted again.
   *
   * Example: window height 140, heights 40, 40, 40, 40.
   * After scrolling up, bottom message is 1. 40 + 40 + 40 = 120 fits, so the
   * top visible message is 3, the oldest.
   * Adding message 0 would be 160, which does not fit. The bottom stays 1.
   * Visible messages are 1, 2, and 3.
   *
   * A thread that already fits stays on the newest message.
   * If the bottom message alone is taller than the window, this does nothing.
   */
  void keepOldestInView(const int* heights);

public:
  // Returns the thread to the newest message.
  void showNewest();

  /**
   * Fits the chat thread into the window and updates the scrollbar.
   *
   * heights[i] is the bubble height of message i. Index 0 is the newest message.
   * totalRows is the message count. contentHeight is the window height.
   * messageGap is the space between bubbles. lineHeight is one line of a tall
   * message. viewY is the top of the window.
   *
   * Clamps the bottom message, fits the visible messages, and keeps the oldest
   * message at the top once the window is full. Then stores the full thread
   * height and how far the window is scrolled from the oldest message.
   *
   * Example: window height 140, gap 4, heights 40, 60, 80, 50.
   * Bottom message is 0. 40 + 60 = 100 fits, 40 + 60 + 80 = 180 does not.
   * Visible messages are 0 and 1.
   * The full thread height is 40 + 4 + 60 + 4 + 80 + 4 + 50 = 242.
   *
   * If there are no messages, the thread returns to the newest message.
   */
  void fitMessages(const int* heights, int totalRows, int contentHeight, int messageGap, int lineHeight, int viewY);

  // Moves the top toward older messages. Drops the bottom message only when the new older message does not fit. Line-scrolls a tall bottom message.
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
