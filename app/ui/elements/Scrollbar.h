#pragma once

#include <helpers/ui/DisplayDriver.h>

// Draws the shared right-edge scrollbar. Does nothing when the content fits.
// scrollOffset, contentHeight, viewY, and viewHeight are in the current layout coordinates.
void drawScrollbar(DisplayDriver& display, int scrollOffset, int contentHeight,
                   int viewY, int viewHeight);
