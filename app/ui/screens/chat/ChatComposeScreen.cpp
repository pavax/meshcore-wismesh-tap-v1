#include "ChatComposeScreen.h"
#include "UITask.h"
#include <stdio.h>

void ChatComposeScreen::open(const char* peer_name) {
  char hdr[20];
  snprintf(hdr, sizeof(hdr), "To:%.12s", peer_name ? peer_name : "?");
  _kb.begin("", hdr);
}

int ChatComposeScreen::render(DisplayDriver& display) {
  _kb.draw(display);
  return 200;
}

static bool finishCompose(UITask* task, VirtualKeyboard& kb, VirtualKeyboard::Action act) {
  if (act == VirtualKeyboard::Enter) {
    if (!kb.text()[0]) {
      task->showAlert("Empty msg", 800);
      return true;
    }
    if (!task->sendChatText(kb.text())) {
      task->showAlert("Send failed", 1200);
    } else {
      task->showAlert("Sent", 800);
    }
    task->openChatThreadFromCompose();
    return true;
  }
  if (act == VirtualKeyboard::Cancel) {
    task->openChatThreadFromCompose();
    return true;
  }
  return true; // key/shift/char — keep screen, refresh
}

bool ChatComposeScreen::handleInput(char c) {
  VirtualKeyboard::Action act;
  char ch;
  if (!_kb.handleKey(c, act, ch)) return false;
  return finishCompose(_task, _kb, act);
}

bool ChatComposeScreen::handleTap(int16_t lx, int16_t ly) {
  VirtualKeyboard::Action act;
  char ch;
  if (!_kb.handleTap(lx, ly, act, ch)) return false;
  return finishCompose(_task, _kb, act);
}
