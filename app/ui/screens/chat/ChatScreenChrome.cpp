#include "ChatScreenChrome.h"
#include "ChatStore.h"

int chatListBottom(int height) {
  return height - CHAT_BTN_BAND;
}

// One # for channels. Stored names that already start with # keep that single mark.
const char* channelTag(uint8_t kind, const char* name) {
  if (kind != CHAT_KIND_CHANNEL) return "";
  if (name && name[0] == '#') return "";
  return "#";
}

void chatBottomButtons(int width, int height, ChatBtn& back, ChatBtn& action) {
  const int gap = 12;
  const int margin = 8;
  const int bw = (width - margin * 2 - gap) / 2;
  back.x = margin;
  back.y = height - CHAT_BTN_H - 4;
  back.w = bw;
  back.h = CHAT_BTN_H;
  action.x = margin + bw + gap;
  action.y = back.y;
  action.w = width - margin - action.x;
  action.h = CHAT_BTN_H;
}

bool chatBtnHit(const ChatBtn& b, int16_t x, int16_t y) {
  return x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h;
}

void drawChatBtn(DisplayDriver& display, const ChatBtn& b, const char* label) {
  display.setTextSize(1);
  display.setColor(UIColor::title_txt);
  display.drawRect(b.x, b.y, b.w, b.h);
  const int tw = display.getTextWidth(label);
  display.setCursor(b.x + (b.w - tw) / 2, b.y + (b.h - 19) / 2);
  display.print(label);
}

void drawChatBottomButtons(DisplayDriver& display, const char* action_label) {
  ChatBtn back_btn, action_btn;
  chatBottomButtons(display.width(), display.height(), back_btn, action_btn);
  char back_lbl[16];
  display.translateUTF8ToBlocks(back_lbl, "Back", sizeof(back_lbl));
  char action_lbl[16];
  display.translateUTF8ToBlocks(action_lbl, action_label, sizeof(action_lbl));
  drawChatBtn(display, back_btn, back_lbl);
  drawChatBtn(display, action_btn, action_lbl);
}
