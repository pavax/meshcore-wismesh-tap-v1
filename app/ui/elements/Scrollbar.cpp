#include "Scrollbar.h"
#include "TapUIScreen.h"

// Native panel geometry so Recent's 128×64 scale draws the same bar as the
// 320×240 pages. White thumb is the scrollbar; the gray track is narrower
// and centered in it. The track is only painted above and below the thumb
// because gray is an RGB overlay after the white flush and would cover it.
static const int kPanelWidth = 320;
static const int kThumbWidth = 4;
static const int kTrackWidth = 2;
static const int kRightInset = 1;
static const int kMinThumbHeight = 12;

void drawScrollbar(DisplayDriver& display, int scrollOffset, int contentHeight,
                   int viewY, int viewHeight) {
  if (contentHeight <= viewHeight || viewHeight <= 0 || contentHeight <= 0) return;

  TapST7789Display& tap = tapDisp(display);
  const int panelY = tap.mapY(viewY);
  const int panelHeight = tap.mapH(viewHeight);
  if (panelHeight <= 0) return;

  int maxScrollOffset = contentHeight - viewHeight;
  if (scrollOffset < 0) scrollOffset = 0;
  if (scrollOffset > maxScrollOffset) scrollOffset = maxScrollOffset;

  int thumbHeight = (panelHeight * viewHeight) / contentHeight;
  if (thumbHeight < kMinThumbHeight) thumbHeight = kMinThumbHeight;
  if (thumbHeight > panelHeight) thumbHeight = panelHeight;
  const int thumbY = panelY + ((panelHeight - thumbHeight) * scrollOffset) / maxScrollOffset;

  const int thumbX = kPanelWidth - kRightInset - kThumbWidth;
  const int trackX = thumbX + (kThumbWidth - kTrackWidth) / 2;

  display.setColor(UIColor::primary_txt);
  tap.fillRectNative(thumbX, thumbY, kThumbWidth, thumbHeight);

  display.setColor(UIColor::secondary_txt);
  if (thumbY > panelY) {
    tap.fillRectNative(trackX, panelY, kTrackWidth, thumbY - panelY);
  }
  const int trackBelowY = thumbY + thumbHeight;
  const int trackBelowHeight = (panelY + panelHeight) - trackBelowY;
  if (trackBelowHeight > 0) {
    tap.fillRectNative(trackX, trackBelowY, kTrackWidth, trackBelowHeight);
  }
  display.setColor(UIColor::primary_txt);
}
