#include "ChatsListScreen.h"
#include "ChatScreenChrome.h"
#include "UITask.h"
#include <stdio.h>

static const int CHAT_LIST_ROW_H = 32;

// Rows that fit in the chat list window, not the total chat count.
static int chatVisibleRowsCount(int height, int rowHeight) {
  int visibleRowsCount = (height - CHAT_LIST_Y0) / rowHeight;
  return visibleRowsCount < 1 ? 1 : visibleRowsCount;
}

static void drawChatBackButton(DisplayDriver& display) {
  ChatBtn back_btn, unused;
  chatBottomButtons(display.width(), display.height(), back_btn, unused);
  back_btn.x = 8;
  back_btn.w = display.width() - 16;
  char back_lbl[16];
  display.translateUTF8ToBlocks(back_lbl, "Back", sizeof(back_lbl));
  drawChatBtn(display, back_btn, back_lbl);
}

void ChatsListScreen::open() {
  _task->chatStore().seedFromMesh(_task->getMesh());
  _chatsList.resetSelection();
}

int ChatsListScreen::render(DisplayDriver& display) {
  ChatStore& store = _task->chatStore();
  int totalRows = store.listCount();
  const int titleHeight = CHAT_TITLE_H;
  const int textY = (titleHeight > 16) ? 8 : 2;

  display.setColor(UIColor::title_bkg);
  display.fillRect(0, 0, display.width(), titleHeight);
  display.setColor(UIColor::title_txt);
  display.setTextSize(1);
  display.drawTextCentered(display.width() / 2, textY, "Chats");
  char countText[16];
  snprintf(countText, sizeof(countText), "%d", totalRows);
  display.setCursor(display.width() - display.getTextWidth(countText) - 6, textY);
  display.print(countText);

  drawChatBackButton(display);

  if (totalRows == 0) {
    display.setColor(UIColor::secondary_txt);
    display.drawTextCentered(display.width() / 2, display.height() / 2 - 12, "No chats yet");
    display.drawTextCentered(display.width() / 2, display.height() / 2 + 10, "sync via app");
    return 1000;
  }

  const int rowHeight = CHAT_LIST_ROW_H;
  const int visibleRowsCount = chatVisibleRowsCount(chatListBottom(display.height()), rowHeight);
  const int listY = CHAT_LIST_Y0;
  _chatsList.setViewport(totalRows, visibleRowsCount, rowHeight, listY);
  const int scrollGutter = _chatsList.needsScrollbar() ? 8 : 0;

  for (int row = 0; row < _chatsList.visibleRowsCount(); row++) {
    int index = _chatsList.firstVisibleRowIndex() + row;
    if (index >= totalRows) break;
    const ChatListEntry* entry = store.listEntry(index);
    if (!entry) break;
    int rowY = listY + row * rowHeight;
    bool selected = (index == _chatsList.selectedIndex());
    if (selected) {
      // White bar with black text so the highlighted chat is obvious on the black panel.
      display.setColor(UIColor::primary_txt);
      display.fillRect(0, rowY, display.width() - scrollGutter, rowHeight);
      display.setColor(UIColor::window_bkg);
    } else {
      display.setColor(UIColor::primary_txt);
    }

    char label[40];
    const char* tag = channelTag(entry->kind, entry->name);
    if (entry->unread > 0) {
      snprintf(label, sizeof(label), "%s%s (%u)", tag, entry->name, (unsigned)entry->unread);
    } else {
      snprintf(label, sizeof(label), "%s%s", tag, entry->name);
    }
    char filtered[80];
    display.translateUTF8ToBlocks(filtered, label, sizeof(filtered));
    display.setTextSize(1);
    const int textRowY = rowY + (rowHeight - 19) / 2;
    display.drawTextEllipsized(8, textRowY, display.width() - 16 - scrollGutter, filtered);
  }

  display.setTextSize(1);
  _chatsList.drawScrollbar(display);
  return 500;
}

bool ChatsListScreen::handleInput(char c) {
  ChatStore& store = _task->chatStore();
  int totalRows = store.listCount();
  if (c == KEY_CANCEL || c == KEY_HOME) {
    _task->gotoHomeScreen();
    return true;
  }
  if (totalRows <= 0) return false;
  _chatsList.setViewport(totalRows, chatVisibleRowsCount(chatListBottom(240), CHAT_LIST_ROW_H),
                  CHAT_LIST_ROW_H, CHAT_LIST_Y0);
  if (c == KEY_UP) return _chatsList.moveSelection(-1, false);
  if (c == KEY_DOWN) return _chatsList.moveSelection(1, false);
  if (c == KEY_PREV || c == KEY_LEFT) return _chatsList.moveSelection(-1, true);
  if (c == KEY_NEXT || c == KEY_RIGHT) return _chatsList.moveSelection(1, true);
  if (c == KEY_ENTER || c == KEY_SELECT) {
    const ChatListEntry* entry = store.listEntry(_chatsList.selectedIndex());
    if (!entry) return true;
    _task->openChatThread(entry->kind, entry->pubkey_prefix, entry->channel_idx, entry->name);
    return true;
  }
  return false;
}

bool ChatsListScreen::handleTap(int16_t lx, int16_t ly) {
  ChatBtn back_btn, unused;
  chatBottomButtons(320, 240, back_btn, unused);
  back_btn.x = 8;
  back_btn.w = 320 - 16;
  if (chatBtnHit(back_btn, lx, ly)) {
    _task->gotoHomeScreen();
    return true;
  }
  if (ly < CHAT_TITLE_H) {
    _task->gotoHomeScreen();
    return true;
  }
  ChatStore& store = _task->chatStore();
  int totalRows = store.listCount();
  if (totalRows <= 0) return true;

  if (lx < CHAT_SIDE_L) return handleInput(KEY_PREV);
  if (lx > CHAT_SIDE_R) return handleInput(KEY_NEXT);
  const int screenHeight = 240;

  const int rowHeight = CHAT_LIST_ROW_H;
  const int visibleRowsCount = chatVisibleRowsCount(chatListBottom(screenHeight), rowHeight);
  _chatsList.setViewport(totalRows, visibleRowsCount, rowHeight, CHAT_LIST_Y0);
  int index = _chatsList.rowIndexAtYPosition(ly);
  if (index >= 0) {
    // A tap opens only the already highlighted row. Other rows stay unselected.
    if (index != _chatsList.selectedIndex()) return true;
    return handleInput(KEY_ENTER);
  }
  return false;
}
