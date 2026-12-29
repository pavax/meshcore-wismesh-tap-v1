#include "Scrollbar.h"
#include "TapUIScreen.h"

// Native panel geometry so Recent's 128×64 scale draws the same bar as the
// 320×240 pages. White thumb is the scrollbar; the gray track is narrower
// and centered in it. The track is only painted above and below the thumb
// because gray is an RGB overlay after the white flush and would cover it.
static const int kPanelW = 320;
static const int kThumbW = 4;
static const int kTrackW = 2;
static const int kRightInset = 1;
static const int kMinThumbH = 12;

void drawScrollbar(DisplayDriver& display, int scrollOffset, int content_h,
                   int view_y, int view_h) {
  if (content_h <= view_h || view_h <= 0 || content_h <= 0) return;

  TapST7789Display& tap = tapDisp(display);
  const int py = tap.mapY(view_y);
  const int ph = tap.mapH(view_h);
  if (ph <= 0) return;

  int maxs = content_h - view_h;
  if (scrollOffset < 0) scrollOffset = 0;
  if (scrollOffset > maxs) scrollOffset = maxs;

  int thumb_h = (ph * view_h) / content_h;
  if (thumb_h < kMinThumbH) thumb_h = kMinThumbH;
  if (thumb_h > ph) thumb_h = ph;
  const int thumb_y = py + ((ph - thumb_h) * scrollOffset) / maxs;

  const int thumb_x = kPanelW - kRightInset - kThumbW;
  const int track_x = thumb_x + (kThumbW - kTrackW) / 2;

  display.setColor(UIColor::primary_txt);
  tap.fillRectNative(thumb_x, thumb_y, kThumbW, thumb_h);

  display.setColor(UIColor::secondary_txt);
  if (thumb_y > py) {
    tap.fillRectNative(track_x, py, kTrackW, thumb_y - py);
  }
  const int below_y = thumb_y + thumb_h;
  const int below_h = (py + ph) - below_y;
  if (below_h > 0) {
    tap.fillRectNative(track_x, below_y, kTrackW, below_h);
  }
  display.setColor(UIColor::primary_txt);
}
