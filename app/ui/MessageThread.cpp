#include "MessageThread.h"
#include "Scrollbar.h"

void MessageThread::showNewest() {
  _scroll = 0;
  _line_scroll = 0;
  _line_scroll_max = 0;
  _last = 0;
  _n = 0;
  _tall = false;
  _thread_h = 0;
  _scroll_from_top = 0;
}

void MessageThread::fitVisibleMessages(const int* heights) {
  _last = _scroll;
  int total = 0;
  for (int i = _scroll; i < _n; i++) {
    if (i > _scroll && total + heights[i] > _content_h) break;
    total += heights[i];
    _last = i;
  }

  _tall = heights[_scroll] > _content_h;
  if (_tall) {
    _last = _scroll;
    int max_line = heights[_scroll] - _content_h;
    if (max_line < 0) max_line = 0;
    if (_line_scroll > max_line) _line_scroll = max_line;
    if (_line_scroll < 0) _line_scroll = 0;
    _line_scroll_max = max_line;
  } else {
    _line_scroll = 0;
    _line_scroll_max = 0;
  }
}

void MessageThread::keepOldestInView(const int* heights) {
  // Stop with the oldest message at the top once the messages under it fill
  // the window. A thread that already fits stays on the newest message.
  if (_tall || _n <= 0 || !heights) return;
  while (_scroll > 0 && _last >= _n - 1) {
    int prev = _scroll - 1;
    if (heights[prev] > _content_h) break;
    int total = 0;
    int last = prev;
    bool fits = true;
    for (int i = prev; i < _n; i++) {
      if (i > prev && total + heights[i] > _content_h) {
        fits = false;
        break;
      }
      total += heights[i];
      last = i;
    }
    if (!fits || last < _n - 1) break;
    _scroll = prev;
    fitVisibleMessages(heights);
  }
}

void MessageThread::fitMessages(const int* heights, int totalRows, int content_h, int gap, int line_h, int view_y) {
  _n = totalRows < 0 ? 0 : totalRows;
  _gap = gap < 0 ? 0 : gap;
  _line_h = line_h < 1 ? 1 : line_h;
  _content_h = content_h;
  _view_y = view_y;
  _thread_h = 0;
  _scroll_from_top = 0;
  _tall = false;
  if (_n <= 0 || !heights) {
    showNewest();
    return;
  }
  if (_scroll > _n - 1) _scroll = _n - 1;
  if (_scroll < 0) _scroll = 0;

  fitVisibleMessages(heights);
  keepOldestInView(heights);

  _thread_h = 0;
  _scroll_from_top = 0;
  for (int i = 0; i < _n; i++) {
    _thread_h += heights[i];
    if (i + 1 < _n) _thread_h += _gap;
    if (i > _last) _scroll_from_top += heights[i] + _gap;
  }
  if (_tall) _scroll_from_top += _line_scroll;
}

bool MessageThread::scrollToPrevious() {
  if (_line_scroll < _line_scroll_max) {
    _line_scroll += _line_h;
    if (_line_scroll > _line_scroll_max) _line_scroll = _line_scroll_max;
    return true;
  }
  if (_n > 0 && !_tall && _last >= _n - 1) return true;
  if (_n > 0 && _scroll >= _n - 1) return true;
  _scroll++;
  _line_scroll = 0;
  return true;
}

bool MessageThread::scrollToNext() {
  if (_line_scroll > 0) {
    _line_scroll -= _line_h;
    if (_line_scroll < 0) _line_scroll = 0;
    return true;
  }
  if (_scroll > 0) _scroll--;
  return true;
}

int MessageThread::firstBubbleY() const {
  return _tall ? (_view_y - _line_scroll) : _view_y;
}

void MessageThread::drawScrollbar(DisplayDriver& display) const {
  ::drawScrollbar(display, _scroll_from_top, _thread_h, _view_y, _content_h);
}
