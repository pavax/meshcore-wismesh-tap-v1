#include "SettingsList.h"
#include "Scrollbar.h"

void SettingsList::scrollToTop() {
  _firstVisibleIndex = 0;
}

void SettingsList::setViewport(int totalRows, int visibleRowsCount, int rowHeight, int viewY) {
  _totalRows = totalRows < 0 ? 0 : totalRows;
  _visibleRowsCount = visibleRowsCount < 1 ? 1 : visibleRowsCount;
  _rowHeight = rowHeight < 1 ? 1 : rowHeight;
  _viewY = viewY;
  int maxFirstVisibleIndex = (_totalRows > _visibleRowsCount) ? (_totalRows - _visibleRowsCount) : 0;
  if (_firstVisibleIndex < 0) _firstVisibleIndex = 0;
  if (_firstVisibleIndex > maxFirstVisibleIndex) _firstVisibleIndex = maxFirstVisibleIndex;
}

bool SettingsList::scrollByRow(int direction) {
  int maxFirstVisibleIndex = (_totalRows > _visibleRowsCount) ? (_totalRows - _visibleRowsCount) : 0;
  int nextIndex = _firstVisibleIndex + direction;
  if (nextIndex < 0) nextIndex = 0;
  if (nextIndex > maxFirstVisibleIndex) nextIndex = maxFirstVisibleIndex;
  _firstVisibleIndex = nextIndex;
  return true;
}

int SettingsList::indexAtY(int yPosition) const {
  if (_rowHeight <= 0 || yPosition < _viewY) return -1;
  int row = (yPosition - _viewY) / _rowHeight;
  if (row < 0 || row >= _visibleRowsCount) return -1;
  int index = _firstVisibleIndex + row;
  if (index < 0 || index >= _totalRows) return -1;
  return index;
}

void SettingsList::drawScrollbar(DisplayDriver& display) const {
  ::drawScrollbar(display, _firstVisibleIndex * _rowHeight, _totalRows * _rowHeight, _viewY, _visibleRowsCount * _rowHeight);
}
