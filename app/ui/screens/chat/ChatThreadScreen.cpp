#include "ChatThreadScreen.h"
#include "ChatScreenFrame.h"
#include "UITask.h"
#include "TapUIScreen.h"
#include <helpers/TxtDataHelpers.h>
#include <stdio.h>
#include <string.h>

static const int CHAT_LINE_H = 19;  // ArialMT_Plain_16 body
static const int CHAT_META_H = 13;  // ArialMT_Plain_10 sender and time
static const int CHAT_BUBBLE_PAD = 5;
static const int CHAT_BUBBLE_GAP = 4;
static const int CHAT_BUBBLE_R = 6;

// Count wrapped lines for text drawn at the current font, without painting.
static int wrappedLineCount(DisplayDriver& display, const char* text, int max_w) {
  if (!text || !text[0] || max_w <= 0) return 1;
  int lines = 1;
  int line_w = 0;
  const char* p = text;
  while (*p) {
    if (*p == '\n') {
      lines++;
      line_w = 0;
      p++;
      continue;
    }
    const char* word = p;
    while (*p && *p != ' ' && *p != '\n') p++;
    char piece[UI_CHAT_MSG_LEN * 2 + 1];
    int len = (int)(p - word);
    if (len > UI_CHAT_MSG_LEN * 2) len = UI_CHAT_MSG_LEN * 2;
    memcpy(piece, word, len);
    piece[len] = 0;
    int ww = display.getTextWidth(piece);
    int space_w = (line_w > 0) ? display.getTextWidth(" ") : 0;
    // A single word wider than the panel wraps by character, matching printWordWrap.
    if (ww > max_w) {
      if (line_w > 0) {
        lines++;
        line_w = 0;
      }
      for (int i = 0; piece[i]; i++) {
        char one[2] = { piece[i], 0 };
        int cw = display.getTextWidth(one);
        if (line_w > 0 && line_w + cw > max_w) {
          lines++;
          line_w = cw;
        } else {
          line_w += cw;
        }
      }
    } else if (line_w > 0 && line_w + space_w + ww > max_w) {
      lines++;
      line_w = ww;
    } else {
      line_w += space_w + ww;
    }
    if (*p == ' ') p++;
  }
  return lines;
}

static void threadSenderAndBody(UITask* task, const ChatMsg& m,
                                char* sender, size_t sender_sz, const char*& body) {
  body = m.text;
  sender[0] = 0;
  if (m.kind == CHAT_KIND_CHANNEL) {
    const char* sep = strstr(m.text, ": ");
    if (sep && sep != m.text) {
      size_t n = (size_t)(sep - m.text);
      if (n >= sender_sz) n = sender_sz - 1;
      memcpy(sender, m.text, n);
      sender[n] = 0;
      body = sep + 2;
      return;
    }
  }
  if (m.outgoing) {
    NodePrefs* prefs = task ? task->getNodePrefs() : nullptr;
    const char* me = (prefs && prefs->node_name[0]) ? prefs->node_name : "Me";
    strncpy(sender, me, sender_sz - 1);
    sender[sender_sz - 1] = 0;
    return;
  }
  strncpy(sender, m.name[0] ? m.name : "?", sender_sz - 1);
  sender[sender_sz - 1] = 0;
}

// Stored timestamp only. 0 means the message has no time, so the UI omits it.
static bool formatMsgTime(UITask* task, uint32_t ts, char* out, size_t out_sz) {
  if (!ts || !out || out_sz < 6) return false;
  float tz = 0;
  NodePrefs* prefs = task ? task->getNodePrefs() : nullptr;
  if (prefs) tz = prefs->tz_offset;
  uint32_t local = (uint32_t)((int64_t)ts + (int64_t)(tz * 3600.0f));
  uint32_t mins = (local / 60UL) % (24UL * 60UL);
  snprintf(out, out_sz, "%02u:%02u", (unsigned)(mins / 60UL), (unsigned)(mins % 60UL));
  return true;
}

static int threadBubbleInnerW(int bubbleWidth) {
  int inner = bubbleWidth - CHAT_BUBBLE_PAD * 2;
  return inner < 8 ? 8 : inner;
}

static int threadBlockHeight(DisplayDriver& display, UITask* task, const ChatMsg& message, int textWidth) {
  char sender[32];
  const char* body = message.text;
  threadSenderAndBody(task, message, sender, sizeof(sender), body);
  char filtered[UI_CHAT_MSG_LEN * 2 + 1];
  display.setTextSize(1);
  display.translateUTF8ToBlocks(filtered, body, sizeof(filtered));
  int lines = wrappedLineCount(display, filtered, textWidth);
  if (lines < 1) lines = 1;
  return CHAT_BUBBLE_PAD + CHAT_META_H + 2 + lines * CHAT_LINE_H + CHAT_BUBBLE_PAD + CHAT_BUBBLE_GAP;
}

void ChatThreadScreen::open(uint8_t kind, const uint8_t* pubkey8, uint8_t channel_idx, const char* name) {
  _kind = kind;
  _channel_idx = channel_idx;
  _messageThread.showNewest();
  if (pubkey8) memcpy(_pubkey, pubkey8, 8);
  else memset(_pubkey, 0, sizeof(_pubkey));
  _name[0] = 0;
  if (name) {
    strncpy(_name, name, sizeof(_name) - 1);
    _name[sizeof(_name) - 1] = 0;
  }
  _task->chatStore().clearUnread(kind, _pubkey, channel_idx);
}

// Draw wrapped body lines whose baseline sits inside [clip_top, clip_bottom).
static void drawWrappedBody(DisplayDriver& display, const char* text, int x, int y, int max_w,
                            int clip_top, int clip_bottom) {
  if (!text || !text[0] || max_w <= 0) return;
  char line[UI_CHAT_MSG_LEN * 2 + 1];
  int line_len = 0;
  int line_w = 0;
  auto flush = [&](int line_y) {
    line[line_len] = 0;
    if (line_y >= clip_top && line_y + CHAT_LINE_H <= clip_bottom) {
      display.setCursor(x, line_y);
      display.print(line);
    }
    line_len = 0;
    line_w = 0;
  };
  const char* p = text;
  int line_y = y;
  while (*p) {
    if (*p == '\n') {
      flush(line_y);
      line_y += CHAT_LINE_H;
      p++;
      continue;
    }
    const char* word = p;
    while (*p && *p != ' ' && *p != '\n') p++;
    char piece[UI_CHAT_MSG_LEN * 2 + 1];
    int len = (int)(p - word);
    if (len > UI_CHAT_MSG_LEN * 2) len = UI_CHAT_MSG_LEN * 2;
    memcpy(piece, word, len);
    piece[len] = 0;
    int ww = display.getTextWidth(piece);
    int space_w = (line_w > 0) ? display.getTextWidth(" ") : 0;
    if (ww > max_w) {
      if (line_w > 0) {
        flush(line_y);
        line_y += CHAT_LINE_H;
      }
      for (int i = 0; piece[i]; i++) {
        char one[2] = { piece[i], 0 };
        int cw = display.getTextWidth(one);
        if (line_w > 0 && line_w + cw > max_w) {
          flush(line_y);
          line_y += CHAT_LINE_H;
        }
        if (line_len + 1 < (int)sizeof(line)) line[line_len++] = piece[i];
        line_w += cw;
      }
    } else if (line_w > 0 && line_w + space_w + ww > max_w) {
      flush(line_y);
      line_y += CHAT_LINE_H;
      memcpy(line, piece, len);
      line_len = len;
      line_w = ww;
    } else {
      if (line_w > 0 && line_len + 1 < (int)sizeof(line)) line[line_len++] = ' ';
      if (line_len + len < (int)sizeof(line)) {
        memcpy(line + line_len, piece, len);
        line_len += len;
      }
      line_w += space_w + ww;
    }
    if (*p == ' ') p++;
  }
  if (line_len > 0 || line_y == y) flush(line_y);
}

int ChatThreadScreen::render(DisplayDriver& display) {
  static ChatMsg buf[UI_CHAT_HISTORY];
  int totalRows = _task->chatStore().collectThread(_kind, _pubkey, _channel_idx, buf, UI_CHAT_HISTORY);
  const int titleHeight = CHAT_TITLE_H;
  const int textY = (titleHeight > 16) ? 8 : 2;

  display.setColor(UIColor::title_bkg);
  display.fillRect(0, 0, display.width(), titleHeight);
  display.setColor(UIColor::title_txt);
  display.setTextSize(1);
  char title[36];
  snprintf(title, sizeof(title), "%s%s", channelTag(_kind, _name), _name);
  char filtered[72];
  display.translateUTF8ToBlocks(filtered, title, sizeof(filtered));
  display.drawTextEllipsized(4, textY, display.width() - 8, filtered);

  drawChatBottomButtons(display, "Write");

  if (totalRows == 0) {
    display.setColor(UIColor::secondary_txt);
    display.drawTextCentered(display.width() / 2, display.height() / 2 - 8, "No messages");
    return 800;
  }

  const int listY = CHAT_LIST_Y0;
  const int contentBottom = chatListBottom(display.height());
  const int contentHeight = contentBottom - listY;
  display.setTextSize(1);

  // Width is settled after we know whether the scroll cue needs a gutter.
  int bubbleWidth = display.width() - 8;
  int textWidth = threadBubbleInnerW(bubbleWidth);

  int heights[UI_CHAT_HISTORY];
  for (int messageIndex = 0; messageIndex < totalRows; messageIndex++) {
    heights[messageIndex] = threadBlockHeight(display, _task, buf[messageIndex], textWidth);
  }

  // buf[0] is newest. The thread keeps the newest visible message at the bottom.
  _messageThread.fitMessages(heights, totalRows, contentHeight, CHAT_BUBBLE_GAP, CHAT_LINE_H, listY);
  const bool needsScrollbar = _messageThread.needsScrollbar();
  if (needsScrollbar) {
    bubbleWidth = display.width() - 12;
    textWidth = threadBubbleInnerW(bubbleWidth);
    for (int messageIndex = 0; messageIndex < totalRows; messageIndex++) {
      heights[messageIndex] = threadBlockHeight(display, _task, buf[messageIndex], textWidth);
    }
    _messageThread.fitMessages(heights, totalRows, contentHeight, CHAT_BUBBLE_GAP, CHAT_LINE_H, listY);
  }

  const bool bottomMessageExceedsView = _messageThread.bottomMessageExceedsView();
  const int topVisibleIndex = _messageThread.topVisibleIndex();
  // Pack a short stack against the bottom so the last bubble stays above the buttons.
  int bubbleY = _messageThread.firstBubbleY();
  if (!bottomMessageExceedsView) {
    int stackHeight = 0;
    for (int messageIndex = topVisibleIndex; messageIndex >= _messageThread.bottomVisibleIndex(); messageIndex--) {
      char sender[32];
      const char* body = buf[messageIndex].text;
      threadSenderAndBody(_task, buf[messageIndex], sender, sizeof(sender), body);
      char body_f[UI_CHAT_MSG_LEN * 2 + 1];
      display.setTextSize(1);
      display.translateUTF8ToBlocks(body_f, body, sizeof(body_f));
      int bodyLines = wrappedLineCount(display, body_f, textWidth);
      if (bodyLines < 1) bodyLines = 1;
      stackHeight += CHAT_BUBBLE_PAD + CHAT_META_H + 2 + bodyLines * CHAT_LINE_H + CHAT_BUBBLE_PAD;
      if (messageIndex > _messageThread.bottomVisibleIndex()) stackHeight += CHAT_BUBBLE_GAP;
    }
    int packedY = contentBottom - stackHeight;
    if (packedY > bubbleY) bubbleY = packedY;
  }

  // Older messages above, newer below. Full-width bubbles, not left/right aligned.
  for (int messageIndex = topVisibleIndex; messageIndex >= _messageThread.bottomVisibleIndex(); messageIndex--) {
    const ChatMsg& message = buf[messageIndex];
    char sender[32];
    const char* body = message.text;
    threadSenderAndBody(_task, message, sender, sizeof(sender), body);
    char sender_f[64];
    display.translateUTF8ToBlocks(sender_f, sender, sizeof(sender_f));
    char body_f[UI_CHAT_MSG_LEN * 2 + 1];
    display.setTextSize(1);
    display.translateUTF8ToBlocks(body_f, body, sizeof(body_f));
    int bodyLines = wrappedLineCount(display, body_f, textWidth);
    if (bodyLines < 1) bodyLines = 1;
    const int bubbleHeight = CHAT_BUBBLE_PAD + CHAT_META_H + 2 + bodyLines * CHAT_LINE_H + CHAT_BUBBLE_PAD;

    display.setColor(UIColor::primary_txt);
    if (!bottomMessageExceedsView) {
      tapDisp(display).drawRoundRect(4, bubbleY, bubbleWidth, bubbleHeight, CHAT_BUBBLE_R);
    } else {
      // Keep the outline inside the thread area so it does not cover the buttons.
      int clipTop = bubbleY < listY ? listY : bubbleY;
      int clipBottom = bubbleY + bubbleHeight;
      if (clipBottom > contentBottom) clipBottom = contentBottom;
      if (clipBottom > clipTop) display.drawRect(4, clipTop, bubbleWidth, clipBottom - clipTop);
    }

    char time_s[8];
    const bool have_time = formatMsgTime(_task, message.timestamp, time_s, sizeof(time_s));
    display.setTextSize(0);
    int timeWidth = have_time ? display.getTextWidth(time_s) : 0;
    const int nameWidth = textWidth - (have_time ? timeWidth + 6 : 0);
    const int metaY = bubbleY + CHAT_BUBBLE_PAD;
    if (!bottomMessageExceedsView || (metaY >= listY && metaY + CHAT_META_H <= contentBottom)) {
      display.drawTextEllipsized(4 + CHAT_BUBBLE_PAD, metaY, nameWidth > 8 ? nameWidth : textWidth, sender_f);
      if (have_time) {
        display.setCursor(4 + bubbleWidth - CHAT_BUBBLE_PAD - timeWidth, metaY);
        display.print(time_s);
      }
    }

    display.setTextSize(1);
    const int bodyY = bubbleY + CHAT_BUBBLE_PAD + CHAT_META_H + 2;
    if (!bottomMessageExceedsView) {
      display.setCursor(4 + CHAT_BUBBLE_PAD, bodyY);
      display.printWordWrap(body_f, textWidth);
    } else {
      drawWrappedBody(display, body_f, 4 + CHAT_BUBBLE_PAD, bodyY, textWidth, listY, contentBottom);
    }
    bubbleY += bubbleHeight + CHAT_BUBBLE_GAP;
  }

  _messageThread.drawScrollbar(display);
  return 600;
}

bool ChatThreadScreen::handleInput(char c) {
  if (c == KEY_CANCEL || c == KEY_HOME) {
    _task->openChatsList();
    return true;
  }
  if (c == KEY_PREV || c == KEY_LEFT || c == KEY_UP) return _messageThread.scrollUp();
  if (c == KEY_NEXT || c == KEY_RIGHT || c == KEY_DOWN) return _messageThread.scrollDown();
  if (c == KEY_ENTER || c == KEY_SELECT) {
    _task->openChatCompose();
    return true;
  }
  return false;
}

bool ChatThreadScreen::handleTap(int16_t lx, int16_t ly) {
  ChatBtn back_btn, write_btn;
  chatBottomButtons(320, 240, back_btn, write_btn);
  if (chatBtnHit(back_btn, lx, ly)) {
    _task->openChatsList();
    return true;
  }
  if (chatBtnHit(write_btn, lx, ly)) {
    _task->openChatCompose();
    return true;
  }
  if (ly < CHAT_TITLE_H) {
    _task->openChatsList();
    return true;
  }
  if (ly >= chatListBottom(240)) return true;
  if (lx < CHAT_SIDE_L) return handleInput(KEY_PREV);  // older
  if (lx > CHAT_SIDE_R) return handleInput(KEY_NEXT); // newer
  return true;
  return false;
}
