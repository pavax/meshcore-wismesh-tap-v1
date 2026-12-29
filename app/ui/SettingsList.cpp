#include "SettingsList.h"
#include "Scrollbar.h"

void SettingsList::scrollToTop() {
  _scroll = 0;
}

void SettingsList::setViewport(int totalRows, int visibleRowsCount, int row_h, int view_y) {
  _count = totalRows < 0 ? 0 : totalRows;
  _visible = visibleRowsCount < 1 ? 1 : visibleRowsCount;
  _row_h = row_h < 1 ? 1 : row_h;
  _view_y = view_y;
  int maxs = (_count > _visible) ? (_count - _visible) : 0;
  if (_scroll < 0) _scroll = 0;
  if (_scroll > maxs) _scroll = maxs;
}

bool SettingsList::scrollByRow(int dir) {
  int maxs = (_count > _visible) ? (_count - _visible) : 0;
  int next = _scroll + dir;
  if (next < 0) next = 0;
  if (next > maxs) next = maxs;
  _scroll = next;
  return true;
}

int SettingsList::indexAtY(int y) const {
  if (_row_h <= 0 || y < _view_y) return -1;
  int row = (y - _view_y) / _row_h;
  if (row < 0 || row >= _visible) return -1;
  int index = _scroll + row;
  if (index < 0 || index >= _count) return -1;
  return index;
}

void SettingsList::drawScrollbar(DisplayDriver& display) const {
  ::drawScrollbar(display, _scroll * _row_h, _count * _row_h, _view_y, _visible * _row_h);
}
