#pragma once

#include <helpers/ui/DisplayDriver.h>

// Shared right-edge scrollbar. Pages pass scroll offset, total content height,
// and the viewport in the current layout coordinates.
void drawScrollbar(DisplayDriver& display, int scroll, int content_h,
                   int view_y, int view_h);
