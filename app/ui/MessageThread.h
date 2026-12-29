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

  void measure(const int* heights);
  void keepOldestInView(const int* heights);

public:
  void reset();
  void layout(const int* heights, int n, int content_h, int gap, int line_h, int view_y);
  bool older();
  bool newer();
  int newest() const { return _scroll; }
  int oldest() const { return _last; }
  bool tall() const { return _tall; }
  int lineScroll() const { return _line_scroll; }
  int startY() const;
  void drawBar(DisplayDriver& display) const;
};
