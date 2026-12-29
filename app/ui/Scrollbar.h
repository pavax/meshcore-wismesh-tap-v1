#pragma once

#include <helpers/ui/DisplayDriver.h>

// Draws the shared right-edge scrollbar. Does nothing when the content fits.
// scrollOffset, content_h, view_y, and view_h are in the current layout coordinates.
void drawScrollbar(DisplayDriver& display, int scrollOffset, int content_h,
                   int view_y, int view_h);
