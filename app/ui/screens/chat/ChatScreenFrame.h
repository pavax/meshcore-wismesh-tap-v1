#pragma once

#include <helpers/ui/DisplayDriver.h>

static const int CHAT_TITLE_H = 32;
static const int CHAT_LIST_Y0 = CHAT_TITLE_H + 4;
static const int CHAT_SIDE_L = 48;
static const int CHAT_SIDE_R = 272;
// Bottom buttons stay full width. Height is shorter so the list and thread gain the space.
static const int CHAT_BTN_H = 28;
static const int CHAT_BTN_BAND = 34;

int chatListBottom(int height);

// One # for channels. Stored names that already start with # keep that single mark.
const char* channelTag(uint8_t kind, const char* name);

struct ChatBtn {
  int x, y, w, h;
};

void chatBottomButtons(int width, int height, ChatBtn& back, ChatBtn& action);
bool chatBtnHit(const ChatBtn& b, int16_t x, int16_t y);
void drawChatBtn(DisplayDriver& display, const ChatBtn& b, const char* label);
void drawChatBottomButtons(DisplayDriver& display, const char* action_label);
