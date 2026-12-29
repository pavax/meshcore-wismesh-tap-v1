#include "SelectableList.h"
#include "Scrollbar.h"

void SelectableList::follow() {
  if (_totalRows <= 0) {
    _selectedIndex = 0;
    _firstVisibleRowIndex = 0;
    return;
  }
  if (_selectedIndex < 0) _selectedIndex = 0;
  if (_selectedIndex >= _totalRows) _selectedIndex = _totalRows - 1;
  if (_selectedIndex < _firstVisibleRowIndex) _firstVisibleRowIndex = _selectedIndex;
  if (_selectedIndex >= _firstVisibleRowIndex + _visibleRowsCount) {
    _firstVisibleRowIndex = _selectedIndex - _visibleRowsCount + 1;
  }
  int maxFirstVisibleRowIndex = (_totalRows > _visibleRowsCount) ? (_totalRows - _visibleRowsCount) : 0;
  if (_firstVisibleRowIndex < 0) _firstVisibleRowIndex = 0;
  if (_firstVisibleRowIndex > maxFirstVisibleRowIndex) _firstVisibleRowIndex = maxFirstVisibleRowIndex;
}

void SelectableList::resetSelection() {
  _selectedIndex = 0;
  _firstVisibleRowIndex = 0;
}

void SelectableList::setViewport(int totalRows, int visibleRowsCount, int rowHeight, int viewY) {
  _totalRows = totalRows < 0 ? 0 : totalRows;
  _visibleRowsCount = visibleRowsCount < 1 ? 1 : visibleRowsCount;
  _rowHeight = rowHeight < 1 ? 1 : rowHeight;
  _viewY = viewY;
  follow();
}

bool SelectableList::moveSelection(int direction, bool wrap) {
  if (_totalRows <= 0) return false;
  if (wrap) {
    _selectedIndex = (_selectedIndex + direction) % _totalRows;
    if (_selectedIndex < 0) _selectedIndex += _totalRows;
  } else {
    _selectedIndex += direction;
  }
  follow();
  return true;
}

int SelectableList::rowIndexAtYPosition(int yPosition) const {
  if (_rowHeight <= 0 || yPosition < _viewY) return -1;
  int row = (yPosition - _viewY) / _rowHeight;
  if (row < 0 || row >= _visibleRowsCount) return -1;
  int index = _firstVisibleRowIndex + row;
  if (index < 0 || index >= _totalRows) return -1;
  return index;
}

void SelectableList::drawScrollbar(DisplayDriver& display) const {
  ::drawScrollbar(display, _firstVisibleRowIndex * _rowHeight, _totalRows * _rowHeight, _viewY, _visibleRowsCount * _rowHeight);
}
