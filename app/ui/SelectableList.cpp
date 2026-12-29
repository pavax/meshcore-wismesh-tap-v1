#include "SelectableList.h"
#include "Scrollbar.h"

void SelectableList::follow() {
  if (_count <= 0) {
    _sel = 0;
    _scroll = 0;
    return;
  }
  if (_sel < 0) _sel = 0;
  if (_sel >= _count) _sel = _count - 1;
  if (_sel < _scroll) _scroll = _sel;
  if (_sel >= _scroll + _visible) _scroll = _sel - _visible + 1;
  int maxs = (_count > _visible) ? (_count - _visible) : 0;
  if (_scroll < 0) _scroll = 0;
  if (_scroll > maxs) _scroll = maxs;
}

void SelectableList::resetSelection() {
  _sel = 0;
  _scroll = 0;
}

void SelectableList::setViewport(int totalRows, int visibleRowsCount, int row_h, int view_y) {
  _count = totalRows < 0 ? 0 : totalRows;
  _visible = visibleRowsCount < 1 ? 1 : visibleRowsCount;
  _row_h = row_h < 1 ? 1 : row_h;
  _view_y = view_y;
  follow();
}

bool SelectableList::moveSelection(int dir, bool wrap) {
  if (_count <= 0) return false;
  if (wrap) {
    _sel = (_sel + dir) % _count;
    if (_sel < 0) _sel += _count;
  } else {
    _sel += dir;
  }
  follow();
  return true;
}

int SelectableList::indexAtY(int y) const {
  if (_row_h <= 0 || y < _view_y) return -1;
  int row = (y - _view_y) / _row_h;
  if (row < 0 || row >= _visible) return -1;
  int index = _scroll + row;
  if (index < 0 || index >= _count) return -1;
  return index;
}

void SelectableList::drawScrollbar(DisplayDriver& display) const {
  ::drawScrollbar(display, _scroll * _row_h, _count * _row_h, _view_y, _visible * _row_h);
}
