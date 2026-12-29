#include "SettingsList.h"
#include "Scrollbar.h"

void SettingsList::scrollToTop() {
  _firstVisibleRowIndex = 0;
}

void SettingsList::setViewport(int totalRows, int visibleRowsCount, int rowHeight, int viewY) {
  _totalRows = totalRows < 0 ? 0 : totalRows;
  _visibleRowsCount = visibleRowsCount < 1 ? 1 : visibleRowsCount;
  _rowHeight = rowHeight < 1 ? 1 : rowHeight;
  _viewY = viewY;
  int maxFirstVisibleRowIndex = (_totalRows > _visibleRowsCount) ? (_totalRows - _visibleRowsCount) : 0;
  if (_firstVisibleRowIndex < 0) _firstVisibleRowIndex = 0;
  if (_firstVisibleRowIndex > maxFirstVisibleRowIndex) _firstVisibleRowIndex = maxFirstVisibleRowIndex;
}

bool SettingsList::scrollByRow(int direction) {
  int maxFirstVisibleRowIndex = (_totalRows > _visibleRowsCount) ? (_totalRows - _visibleRowsCount) : 0;
  int nextIndex = _firstVisibleRowIndex + direction;
  if (nextIndex < 0) nextIndex = 0;
  if (nextIndex > maxFirstVisibleRowIndex) nextIndex = maxFirstVisibleRowIndex;
  _firstVisibleRowIndex = nextIndex;
  return true;
}

int SettingsList::rowIndexAtYPosition(int yPosition) const {
  if (_rowHeight <= 0 || yPosition < _viewY) return -1;
  int row = (yPosition - _viewY) / _rowHeight;
  if (row < 0 || row >= _visibleRowsCount) return -1;
  int index = _firstVisibleRowIndex + row;
  if (index < 0 || index >= _totalRows) return -1;
  return index;
}

void SettingsList::drawScrollbar(DisplayDriver& display) const {
  ::drawScrollbar(display, _firstVisibleRowIndex * _rowHeight, _totalRows * _rowHeight, _viewY, _visibleRowsCount * _rowHeight);
}
