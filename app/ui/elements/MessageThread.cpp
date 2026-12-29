#include "MessageThread.h"
#include "Scrollbar.h"

void MessageThread::showNewest() {
  _bottomVisibleIndex = 0;
  _lineScrollPixels = 0;
  _lineScrollPixelsMax = 0;
  _topVisibleIndex = 0;
  _totalRows = 0;
  _bottomMessageExceedsView = false;
  _keepTopVisible = false;
  _threadHeight = 0;
  _scrollOffset = 0;
}

static int rangeHeight(const int* heights, int bottomVisibleIndex, int topVisibleIndex) {
  int fittedHeight = 0;
  for (int messageIndex = bottomVisibleIndex; messageIndex <= topVisibleIndex; messageIndex++) {
    fittedHeight += heights[messageIndex];
  }
  return fittedHeight;
}

void MessageThread::fitVisibleMessages(const int* heights) {
  if (_topVisibleIndex < _bottomVisibleIndex) _topVisibleIndex = _bottomVisibleIndex;
  if (_topVisibleIndex > _totalRows - 1) _topVisibleIndex = _totalRows - 1;

  if (_keepTopVisible) {
    // Keep the top message chosen by scrollUp. Drop the bottom message only
    // when the range up to that top message does not fit.
    while (_bottomVisibleIndex < _topVisibleIndex &&
           rangeHeight(heights, _bottomVisibleIndex, _topVisibleIndex) > _contentHeight) {
      _bottomVisibleIndex++;
    }
  } else {
    _topVisibleIndex = _bottomVisibleIndex;
    int fittedHeight = 0;
    for (int messageIndex = _bottomVisibleIndex; messageIndex < _totalRows; messageIndex++) {
      if (messageIndex > _bottomVisibleIndex && fittedHeight + heights[messageIndex] > _contentHeight) break;
      fittedHeight += heights[messageIndex];
      _topVisibleIndex = messageIndex;
    }
  }

  _bottomMessageExceedsView = heights[_bottomVisibleIndex] > _contentHeight;
  if (_bottomMessageExceedsView) {
    _topVisibleIndex = _bottomVisibleIndex;
    int maxLineScrollPixels = heights[_bottomVisibleIndex] - _contentHeight;
    if (maxLineScrollPixels < 0) maxLineScrollPixels = 0;
    if (_lineScrollPixels > maxLineScrollPixels) _lineScrollPixels = maxLineScrollPixels;
    if (_lineScrollPixels < 0) _lineScrollPixels = 0;
    _lineScrollPixelsMax = maxLineScrollPixels;
  } else {
    _lineScrollPixels = 0;
    _lineScrollPixelsMax = 0;
  }
}

void MessageThread::keepOldestInView(const int* heights) {
  // Stop with the oldest message at the top once the messages under it fill
  // the window. A thread that already fits stays on the newest message.
  if (_bottomMessageExceedsView || _totalRows <= 0 || !heights) return;
  while (_bottomVisibleIndex > 0 && _topVisibleIndex >= _totalRows - 1) {
    int previousIndex = _bottomVisibleIndex - 1;
    if (heights[previousIndex] > _contentHeight) break;
    int fittedHeight = 0;
    int candidateTopIndex = previousIndex;
    bool candidateFits = true;
    for (int messageIndex = previousIndex; messageIndex < _totalRows; messageIndex++) {
      if (messageIndex > previousIndex && fittedHeight + heights[messageIndex] > _contentHeight) {
        candidateFits = false;
        break;
      }
      fittedHeight += heights[messageIndex];
      candidateTopIndex = messageIndex;
    }
    if (!candidateFits || candidateTopIndex < _totalRows - 1) break;
    _bottomVisibleIndex = previousIndex;
    fitVisibleMessages(heights);
  }
}

void MessageThread::fitMessages(const int* heights, int totalRows, int contentHeight, int messageGap, int lineHeight, int viewY) {
  _totalRows = totalRows < 0 ? 0 : totalRows;
  _messageGap = messageGap < 0 ? 0 : messageGap;
  _lineHeight = lineHeight < 1 ? 1 : lineHeight;
  _contentHeight = contentHeight;
  _viewY = viewY;
  _threadHeight = 0;
  _scrollOffset = 0;
  _bottomMessageExceedsView = false;
  if (_totalRows <= 0 || !heights) {
    showNewest();
    return;
  }
  if (_bottomVisibleIndex > _totalRows - 1) _bottomVisibleIndex = _totalRows - 1;
  if (_bottomVisibleIndex < 0) _bottomVisibleIndex = 0;

  fitVisibleMessages(heights);
  keepOldestInView(heights);

  _threadHeight = 0;
  _scrollOffset = 0;
  for (int messageIndex = 0; messageIndex < _totalRows; messageIndex++) {
    _threadHeight += heights[messageIndex];
    if (messageIndex + 1 < _totalRows) _threadHeight += _messageGap;
    if (messageIndex > _topVisibleIndex) _scrollOffset += heights[messageIndex] + _messageGap;
  }
  if (_bottomMessageExceedsView) _scrollOffset += _lineScrollPixels;
}

bool MessageThread::scrollUp() {
  if (_lineScrollPixels < _lineScrollPixelsMax) {
    _lineScrollPixels += _lineHeight;
    if (_lineScrollPixels > _lineScrollPixelsMax) _lineScrollPixels = _lineScrollPixelsMax;
    return true;
  }
  if (_totalRows > 0 && !_bottomMessageExceedsView && _topVisibleIndex >= _totalRows - 1) return true;
  if (_totalRows > 0 && _bottomVisibleIndex >= _totalRows - 1) return true;
  if (_topVisibleIndex < _totalRows - 1) {
    _topVisibleIndex++;
    _keepTopVisible = true;
  }
  _lineScrollPixels = 0;
  return true;
}

bool MessageThread::scrollDown() {
  if (_lineScrollPixels > 0) {
    _lineScrollPixels -= _lineHeight;
    if (_lineScrollPixels < 0) _lineScrollPixels = 0;
    return true;
  }
  if (_bottomVisibleIndex == 0 && _keepTopVisible && _topVisibleIndex > _bottomVisibleIndex) {
    _topVisibleIndex--;
    return true;
  }
  _keepTopVisible = false;
  if (_bottomVisibleIndex > 0) _bottomVisibleIndex--;
  return true;
}

int MessageThread::firstBubbleY() const {
  return _bottomMessageExceedsView ? (_viewY - _lineScrollPixels) : _viewY;
}

void MessageThread::drawScrollbar(DisplayDriver& display) const {
  ::drawScrollbar(display, _scrollOffset, _threadHeight, _viewY, _contentHeight);
}
