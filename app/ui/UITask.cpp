#include "UITask.h"
#include <helpers/TxtDataHelpers.h>
#include "target.h"
#include "GpsCourse.h"
#include <time.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <RTClib.h>

#ifndef AUTO_OFF_MILLIS
  #define AUTO_OFF_MILLIS     15000   // 15 seconds
#endif
#define BOOT_SCREEN_MILLIS   3000   // 3 seconds


// Used both for recent adverts and discovered nodes
#ifndef UI_RECENT_LIST_SIZE
  #define UI_RECENT_LIST_SIZE 4
#endif


// Bottom bordered Aktion control labels (TAP); other boards keep Center: …
  #define HINT_ADVERT    "Send"
  #define HINT_OPEN      "Open"
  #define HINT_DISCOVER  "Discover"
  #define HINT_HIBERNATE "Hibernate"
  #define HINT_AGAIN     "Again"
  #define HINT_GPS_ON    "GPS on"
  #define HINT_GPS_OFF   "GPS off"
  #define HINT_BT_ON     "Bluetooth on"
  #define HINT_BT_OFF    "Bluetooth off"

  #include "FT6336Touch.h"
  #include "VirtualKeyboard.h"
  #include "ChatsListScreen.h"
  #include "ChatThreadScreen.h"
  #include "ChatComposeScreen.h"
  #include "DisplaySettingsScreen.h"
  #include "NumberInputScreen.h"
  #include "OptionSelectionScreen.h"
  #include "ContentList.h"
  static FT6336Touch tap_touch;

// Copied from simple_repeater
#define CTL_TYPE_NODE_DISCOVER_REQ      0x80
#define CTL_TYPE_NODE_DISCOVER_RESP     0x90

#include "icons.h"

class SplashScreen : public TapUIScreen {
  UITask* _task;
  unsigned long dismiss_after;
  char _version_info[12];
  const char* _build_date;
  char _compile_stamp[28];

public:
  SplashScreen(UITask* task, const char* ver, const char* build_date) : _task(task) {
    // strip off dash and commit hash by changing dash to null terminator
    // e.g: v1.2.3-abcdef -> v1.2.3
    const char *dash = strchr(ver, '-');

    int len = dash ? dash - ver : strlen(ver);
    if (len >= sizeof(_version_info)) len = sizeof(_version_info) - 1;
    memcpy(_version_info, ver, len);
    _version_info[len] = 0;

    _build_date = build_date;
    // Actual compile time of this binary (not the static FIRMWARE_BUILD_DATE string).
    snprintf(_compile_stamp, sizeof(_compile_stamp), "%s %s", __DATE__, __TIME__);

    dismiss_after = millis() + BOOT_SCREEN_MILLIS;
  }

  int render(DisplayDriver& display) override {
    // meshcore logo
    display.setColor(UIColor::corp_blue);
    int logoWidth = 128;
    display.drawXbm((display.width() - logoWidth) / 2, 3, meshcore_logo, logoWidth, 13);

    // meshcore website
    const char* website = "https://meshcore.io";
    display.setColor(UIColor::primary_txt);
    display.setTextSize(1);
    uint16_t websiteWidth = display.getTextWidth(website);
    display.setCursor((display.width() - websiteWidth) / 2, 22);
    display.print(website);

    // version info
    display.setColor(UIColor::primary_txt);
    display.setTextSize(1);
    display.drawTextCentered(display.width()/2, 35, _version_info);

    display.setColor(UIColor::secondary_txt);
    display.setTextSize(1);
    display.drawTextCentered(display.width()/2, 48, _compile_stamp);

    return 1000;
  }

  void poll() override {
    if (millis() >= dismiss_after) {
      _task->gotoHomeScreen();
    }
  }

  bool handleTap(int16_t lx, int16_t ly) override {
    (void)lx; (void)ly;
    _task->gotoHomeScreen();
    return true;
  }
};

// age of the last fix, rounded down to a single unit: "45s", "12m", "3h"
static void formatFixAge(char* buf, size_t size, uint32_t seconds) {
  if (seconds < 60) {
    snprintf(buf, size, "%lus", (unsigned long)seconds);
  } else if (seconds < 3600) {
    snprintf(buf, size, "%lum", (unsigned long)(seconds / 60));
  } else {
    snprintf(buf, size, "%luh", (unsigned long)(seconds / 3600));
  }
}

// "Age 45s" / "Age 12m" — readable on the GPS status row.
static void formatFixAgeLabel(char* buf, size_t size, uint32_t seconds) {
  char age[12];
  formatFixAge(age, sizeof(age), seconds);
  snprintf(buf, size, "Age %s", age);
}

struct AdvertPath {
  char    name[32];
  uint8_t pubkey[8];
  uint32_t recv_timestamp;
};

class HomeScreen : public TapUIScreen {
  enum HomePage {
    FIRST,
    RECENT,
    CHATS,
    RADIO,
    BLUETOOTH,
    ADVERT,
    GPS,
    DISCOVERY,
    DISPLAY_PAGE,
    SHUTDOWN,
    Count    // keep as last
  };

  UITask* _task;
  mesh::RTCClock* _rtc;
  SensorManager* _sensors;
  NodePrefs* _node_prefs;
  uint8_t _page;
  bool _shutdown_init;
  bool _shutdown_armed;          // first confirm tap received; need second
  uint32_t _shutdown_armed_ms;   // when armed (auto-cancel after timeout)
  int recent_next_idx;
  AdvertPath recent[UI_RECENT_LIST_SIZE];
  ContentList recentList;
  DiscoveredNode discovered[DISCOVERED_NODES_TABLE_SIZE]; // not circular, latest discovered nodes are not kept
  uint32_t disc_node_req_tag = 0;
  uint32_t disc_nodes_count = 0;
  uint32_t discovery_req_time = 0;
  ContentList discoverList;

  // Last drawn Aktion button hit box (logical coords); tapping it = KEY_ENTER.
  bool _aktion_hit = false;
  int16_t _aktion_x0 = 0, _aktion_y0 = 0, _aktion_x1 = 0, _aktion_y1 = 0;

  // Battery fill geom from last full render — charge breath patches via fillRgbNative
  // so Home's heavy mono content (clock/date/% ) is not flushed every tick.
  bool _batteryFillReady = false;
  int16_t _batteryFillX = 0, _batteryFillY = 0, _batteryFillHeight = 0, _batteryFillMaxWidth = 0, _batteryFillWidth = -1;
  uint32_t _next_charge_breath_ms = 0;
  static constexpr ColorVal kChargeGreen = (ColorVal)0x2D6B;

  // Single-line Aktion control — flush to the bottom edge, horizontally centered.
  static constexpr int AKTION_H = 8;  // compact one-line control + outline
  void drawAktionButton(DisplayDriver& display, const char* label) {
    display.setTextSize(1);
    const int tw = display.getTextWidth(label);
    const int pad_x = 3;
    const int bw = tw + pad_x * 2;
    const int bh = AKTION_H;
    const int mid_x = display.width() / 2;
    const int by = display.height() - bh;  // flush bottom
    // ST7789 size-1 = ArialMT_Plain_16 (16 px). Logical height ≈ 16/SCALE_Y (~4 on TAP).
#ifdef DISPLAY_SCALE_Y
    const int text_h = (int)((16.f / DISPLAY_SCALE_Y) + 0.5f);
#else
    const int text_h = 8;
#endif
    int y = by + (bh - (text_h > 0 ? text_h : 1)) / 2;
    if (y < by) y = by;
    const int bx = mid_x - bw / 2;
    display.drawRect(bx, by, bw, bh);
    display.drawTextCentered(mid_x, y, label);
    // Inflate hit box for fat-finger; used by handleTap as the activate target.
    const int inflate = 3;
    _aktion_x0 = (int16_t)(bx - inflate);
    _aktion_y0 = (int16_t)(by - inflate);
    _aktion_x1 = (int16_t)(bx + bw + inflate);
    _aktion_y1 = (int16_t)(by + bh + inflate);
    _aktion_hit = true;
  }

  // Max Y for page body content (1px gap above one-line Aktion).
  int aktionContentCeiling(DisplayDriver& display) const {
    return display.height() - AKTION_H - 1;
  }

  void renderBatteryIndicator(DisplayDriver& display, uint16_t batteryMilliVolts) {
    // Convert millivolts to percentage
#ifndef BATT_MIN_MILLIVOLTS
  #define BATT_MIN_MILLIVOLTS 3000
#endif
#ifndef BATT_MAX_MILLIVOLTS
  #define BATT_MAX_MILLIVOLTS 4200
#endif
    const int minMilliVolts = BATT_MIN_MILLIVOLTS;
    const int maxMilliVolts = BATT_MAX_MILLIVOLTS;
    int batteryPercentage = ((batteryMilliVolts - minMilliVolts) * 100) / (maxMilliVolts - minMilliVolts);
    if (batteryPercentage < 0) batteryPercentage = 0; // Clamp to 0%
    if (batteryPercentage > 100) batteryPercentage = 100; // Clamp to 100%

    // Match GPS/BT chrome height and title-text midline (y=2, 16px font).
#ifndef DISPLAY_STATUS_ICON_SCALE
  #define DISPLAY_STATUS_ICON_SCALE 2.25f
#endif
#ifndef DISPLAY_SCALE_Y
  #define DISPLAY_SCALE_Y 3.75f
#endif
    const int iconWidth = 12;
    const int iconHeight = (int)((8.f * DISPLAY_STATUS_ICON_SCALE) / DISPLAY_SCALE_Y + 0.5f); // ~5
    const int glyphGap = 5;
    const float text_mid_phys = 2.f * DISPLAY_SCALE_Y + 8.f;
    const float batt_h_phys = iconHeight * DISPLAY_SCALE_Y;
    int iconY = (int)((text_mid_phys - batt_h_phys * 0.5f) / DISPLAY_SCALE_Y + 0.5f);
    if (iconY < 1) iconY = 1;
    int iconX = display.width() - iconWidth - 4;
    display.setColor(UIColor::title_txt);

    bool charging = board.isExternalPowered();

    // Fill first, then outline + cap so borders always stay complete.
    // Charging: soft muted-green breath (true level ↔ +2 px), not a full sweep.
    const int maxFill = iconWidth - 2;
    int fillWidth = (batteryPercentage * maxFill) / 100;
    if (fillWidth < 0) fillWidth = 0;
    if (fillWidth > maxFill) fillWidth = maxFill;
    const int BATT_FULL_PCT = 95;
    // Soft green (less neon than ST77XX_GREEN 0x07E0); RGB overlay after mono flush.
    ColorVal fill_color = UIColor::title_txt;
    if (charging) {
      fill_color = kChargeGreen;
      if (batteryPercentage >= BATT_FULL_PCT) {
        fillWidth = maxFill;  // docked + full: solid soft green
      } else {
        // Slow triangle breath (~2.8s): grow at most +2 logical px past true level.
        const uint32_t period = 2800;
        const int soft_span = 2;
        int peak = fillWidth + soft_span;
        if (peak > maxFill) peak = maxFill;
        uint32_t t = millis() % period;
        uint32_t half = period / 2;
        int span = peak - fillWidth;
        if (span < 1) {
          // Already at/near full width — gentle hold.
        } else if (t < half) {
          fillWidth = fillWidth + (int)((span * t) / half);
        } else {
          fillWidth = peak - (int)((span * (t - half)) / half);
        }
      }
    }
    if (fillWidth > 0) {
      display.setColor(fill_color);
      display.fillRect(iconX + 1, iconY + 1, fillWidth, iconHeight - 2);
      display.setColor(UIColor::title_txt);
    }
    display.drawRect(iconX, iconY, iconWidth, iconHeight);
    const int cap_h = (iconHeight >= 4) ? (iconHeight - 2) : 1;
    const int cap_y = iconY + (iconHeight - cap_h) / 2;
    display.fillRect(iconX + iconWidth, cap_y, 1, cap_h);
    // Remember fill rect for overlay-only breath ticks (no full Home mono flush).
    _batteryFillX = (int16_t)(iconX + 1);
    _batteryFillY = (int16_t)(iconY + 1);
    _batteryFillHeight = (int16_t)(iconHeight - 2);
    _batteryFillMaxWidth = (int16_t)maxFill;
    _batteryFillWidth = (int16_t)fillWidth;
    _batteryFillReady = (_batteryFillHeight > 0 && _batteryFillMaxWidth > 0);

    // GPS globe / BT rune only while that radio is active (no dimmed off-state).
    // y=0: ST7789 centers 8x8 chrome in the title strip (avoids tip clipping).
    {
      // ~8 logical ≈ glyph visual width plus a small pad before the battery.
      const int icon_gap = 8;
      int ix = iconX - 1;
      if (_task->isBluetoothEnabled() || _task->hasConnection()) {
        ix -= icon_gap;
        display.setColor(_task->hasConnection() ? UIColor::warning_txt : UIColor::title_txt);
        display.drawXbm(ix, 0, bluetooth_rune, 8, 8);
      }
      if (_task->getGPSState()) {
        ix -= icon_gap + 2;  // nudge globe 2px left of BT/battery cluster
        display.setColor(UIColor::title_txt);
        display.drawXbm(ix, 0, globe_icon, 8, 8);
      }
    }

    // show muted icon if buzzer is muted (shifted further left when a separate
    // charging glyph occupies the slot immediately left of the battery)

  }



public:
  HomeScreen(UITask* task, mesh::RTCClock* rtc, SensorManager* sensors, NodePrefs* node_prefs)
     : _task(task), _rtc(rtc), _sensors(sensors), _node_prefs(node_prefs), _page(0),
       _shutdown_init(false), _shutdown_armed(false), _shutdown_armed_ms(0)
  {
    memset(recent, 0, sizeof(recent));
    recent_next_idx = 0;
  }

  // Patch charge-green fill without startFrame/display() — Home's clock/date/% and
  // page-dot overlays stay put. Fast full-frame charge ticks made the rightmost
  // dots blink (wide mono dirty region restored overlays left→right).
  void pulseChargeBreath(DisplayDriver& display) {
    if (!_batteryFillReady || !board.isExternalPowered()) return;
#ifndef BATT_MIN_MILLIVOLTS
  #define BATT_MIN_MILLIVOLTS 3000
#endif
#ifndef BATT_MAX_MILLIVOLTS
  #define BATT_MAX_MILLIVOLTS 4200
#endif
    uint16_t milliVolts = _task->getBattMilliVolts();
    int percent = ((int)milliVolts - BATT_MIN_MILLIVOLTS) * 100 /
              (BATT_MAX_MILLIVOLTS - BATT_MIN_MILLIVOLTS);
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    int fillWidth = (percent * _batteryFillMaxWidth) / 100;
    if (fillWidth < 0) fillWidth = 0;
    if (fillWidth > _batteryFillMaxWidth) fillWidth = _batteryFillMaxWidth;
    const int BATT_FULL_PCT = 95;
    if (percent >= BATT_FULL_PCT) {
      fillWidth = _batteryFillMaxWidth;
    } else {
      const uint32_t period = 2800;
      const int softSpan = 2;
      int peak = fillWidth + softSpan;
      if (peak > _batteryFillMaxWidth) peak = _batteryFillMaxWidth;
      uint32_t elapsed = millis() % period;
      uint32_t half = period / 2;
      int span = peak - fillWidth;
      if (span >= 1) {
        if (elapsed < half) fillWidth = fillWidth + (int)((span * elapsed) / half);
        else fillWidth = peak - (int)((span * (elapsed - half)) / half);
      }
    }
    if (fillWidth == _batteryFillWidth) return;
    // fillRect paints [mapX(fillX), mapX(fillX)+mapW(width)). Patch that same span so
    // an odd logical width does not leave a one-pixel hole at scale 2.5.
    TapST7789Display& tap = tapDisp(display);
    const int fillStartX = tap.mapX(_batteryFillX);
    const int fillY = tap.mapY(_batteryFillY);
    const int fillHeight = tap.mapH(_batteryFillHeight);
    const int oldEnd = fillStartX + tap.mapW(_batteryFillWidth);
    const int newEnd = fillStartX + tap.mapW(fillWidth);
    if (fillWidth < _batteryFillWidth) {
      tap.fillRgbNative(newEnd, fillY, oldEnd - newEnd, fillHeight, UIColor::window_bkg);
    } else {
      tap.fillRgbNative(oldEnd, fillY, newEnd - oldEnd, fillHeight, kChargeGreen);
    }
    _batteryFillWidth = (int16_t)fillWidth;
  }

  bool chargeBreathDue() const {
    return _batteryFillReady && board.isExternalPowered() &&
           (int32_t)(millis() - _next_charge_breath_ms) >= 0;
  }

  void scheduleNextChargeBreath() {
    // ~2.8s breath / ≤2px → ~700–900ms is enough; avoid Home-wide mono flushes.
    _next_charge_breath_ms = millis() + 800;
  }

  // Total recent adverts, not the rows that fit on screen.
  int recentTotalRows() const {
    int totalRows = 0;
    for (int slot = 0; slot < UI_RECENT_LIST_SIZE; slot++) {
      if (recent[slot].name[0] != 0) totalRows++;
    }
    return totalRows;
  }

  ContentList* activeList() {
    if (_page == HomePage::RECENT) return &recentList;
    if (_page == HomePage::DISCOVERY) return &discoverList;
    return NULL;
  }

  const AdvertPath* recentAt(int index) const {
    int seen = 0;
    for (int step = 0, slot = recent_next_idx; step < UI_RECENT_LIST_SIZE; step++, slot = (slot + 1) % UI_RECENT_LIST_SIZE) {
      if (recent[slot].name[0] == 0) continue;
      if (seen == index) return &recent[slot];
      seen++;
    }
    return NULL;
  }

  bool openContact(const uint8_t* pubkey8, const char* name) {
    ContactInfo* contact = _task->getMesh() ? _task->getMesh()->lookupContactByPubKey(pubkey8, 8) : NULL;
    if (!contact) {
      _task->showAlert("Unknown contact", 1200);
      return true;
    }
    _task->openChatThread(CHAT_KIND_DM, contact->id.pub_key, 0, contact->name[0] ? contact->name : name);
    return true;
  }

  bool openListItem(int index) {
    if (_page == HomePage::RECENT) {
      const AdvertPath* advert = recentAt(index);
      if (!advert) return false;
      return openContact(advert->pubkey, advert->name);
    }
    if (_page == HomePage::DISCOVERY) {
      if (index < 0 || index >= (int)disc_nodes_count) return false;
      const DiscoveredNode* node = &discovered[index];
      return openContact(node->pubkey_prefix, node->name);
    }
    return false;
  }

  void clearShutdownArmed() {
    _shutdown_armed = false;
    _shutdown_armed_ms = 0;
  }

  const char* currentPageName() const {
    switch (_page) {
      case HomePage::FIRST: return "Home";
      case HomePage::RECENT: return "Recent";
      case HomePage::CHATS: return "Chats";
      case HomePage::RADIO: return "Radio";
      case HomePage::BLUETOOTH: return "Bluetooth";
      case HomePage::ADVERT: return "Advert";
      case HomePage::GPS: return "GPS";
      case HomePage::DISCOVERY: return "Discover";
      case HomePage::DISPLAY_PAGE: return "Display";
      case HomePage::SHUTDOWN: return "Hibernate";
      default: return "";
    }
  }

  void addToRecents(ContactInfo &contact) {
    auto p = &recent[recent_next_idx];
    recent_next_idx = (recent_next_idx + 1) % UI_RECENT_LIST_SIZE;

    StrHelper::strncpy(p->name, contact.name, sizeof(p->name));
    memcpy(p->pubkey, contact.id.pub_key, sizeof(p->pubkey));
    p->recv_timestamp = _rtc->getCurrentTime();
  }

  bool sendDiscoverRequest() {
    uint8_t cmd_bytes[6];
    cmd_bytes[0] = CTL_TYPE_NODE_DISCOVER_REQ | 1; // DISCOVER_REQ | prefix only
    cmd_bytes[1] = 0xFF;     // Repeaters
    _task->getMesh()->getRNG()->random((uint8_t *) &disc_node_req_tag, 4);  // generate random tag
    memcpy(&cmd_bytes[2], &disc_node_req_tag, 4);
    disc_nodes_count = 0;
    discoverList.scrollToTop();
    mesh::Packet* req = _task->getMesh()->createControlData(cmd_bytes, sizeof(cmd_bytes));
    if (req) {
      _task->getMesh()->sendZeroHop(req);
      discovery_req_time = millis();
      return true;
    }
    return false;
  }

  void handleDiscoverResponse(const mesh::Packet* packet) {
    if (disc_nodes_count < DISCOVERED_NODES_TABLE_SIZE && memcmp(&packet->payload[2], &disc_node_req_tag, 4) == 0) {
      auto d = &discovered[disc_nodes_count++];
      memcpy(d->pubkey_prefix, &packet->payload[6], 8);
      d->type = packet->payload[0] & 0xF;
      d->snr_out = ((int8_t)packet->payload[1]) / 4.0;
      d->snr_in = radio_driver.getLastSNR();
      ContactInfo* c = _task->getMesh()->lookupContactByPubKey(&packet->payload[6], 8);
      if (c != NULL) {
        strncpy(d->name, c->name, 32);
      } else {
        d->name[0] = 0;
      }
    }
  }

  void poll() override {
    // Auto-cancel confirm if user waits too long
    if (_shutdown_armed && !_shutdown_init &&
        (millis() - _shutdown_armed_ms) > 5000) {
      clearShutdownArmed();
    }
    if (_shutdown_init && !_task->isButtonPressed()) {  // must wait for USR button to be released
      _task->shutdown();
    }
  }

  int render(DisplayDriver& display) override {
    _aktion_hit = false;  // redraw will re-register if this page has an Aktion button
    display.setColor(UIColor::title_bkg);
    display.fillRect(0, 0, display.width(), UI_TITLE_H);
    char tmp[80];
    display.setTextSize(1);
    display.setColor(UIColor::title_txt);

    // Title bar: left label | centered page name | G/B + battery.
    // Draw right chrome first so we know how much left room remains.
    renderBatteryIndicator(display, _task->getBattMilliVolts());

    const char* page_name = currentPageName();
    display.setColor(UIColor::title_txt);
    display.drawTextCentered(display.width() / 2, 2, page_name);

    // Keep left label from colliding with centered page title.
    int page_w = display.getTextWidth(page_name);
    int max_left = display.width() / 2 - page_w / 2 - 3;
    if (max_left < 8) max_left = 8;
    if (_page == HomePage::CHATS) {
      char back_lbl[16];
      display.translateUTF8ToBlocks(back_lbl, "Back", sizeof(back_lbl));
      display.drawTextEllipsized(0, 2, max_left, back_lbl);
    } else
    {
      char filtered_name[sizeof(_node_prefs->node_name) * 2];
      display.translateUTF8ToBlocks(filtered_name, _node_prefs->node_name, sizeof(filtered_name));
      display.drawTextEllipsized(0, 2, max_left, filtered_name);
    }

    // Page dots just under the title strip (TAP: UI_TITLE_H=9 / UI_DOTS_Y=10).
    // Real circular dots (fillCircle); selected white/larger, idle lighter gray.
    const ColorVal selected_dot =
        (UIColor::title_bkg == UIColor::window_bkg) ? UIColor::title_txt : UIColor::title_bkg;
    // Dimmer than secondary_txt (0xAD55 / ~#A8A8) so idle dots recede vs white selected.
    const ColorVal idle_dot = (ColorVal)0x6B4D;  // RGB565 ~#6B6B6B
    int y = UI_DOTS_Y;
    int x = display.width() / 2 - 5 * (HomePage::Count-1);
    for (uint8_t i = 0; i < HomePage::Count; i++, x += 10) {
      // Centers match the old 2x2 / 4x4 rect midpoints at (x+1, y+1).
      const int cx = x + 1;
      const int cy = y + 1;
      if (i == _page) {
        display.setColor(selected_dot);
        tapDisp(display).fillCircle(cx, cy, 2);
      } else {
        display.setColor(idle_dot);
        tapDisp(display).fillCircle(cx, cy, 1);
      }
    }

    if (_page == HomePage::FIRST) {
      static constexpr uint32_t MIN_VALID_RTC_EPOCH = 1735689600UL; // 2025-01-01 00:00:00 UTC
      uint32_t raw_now = _rtc->getCurrentTime();
      bool rtc_valid = (raw_now >= MIN_VALID_RTC_EPOCH);
      const bool compact_screen = (display.height() < 120);

      char time_str[8] = "--:--";
      char date_str[12] = "";
      if (_task->settings().showClock()) {
        if (rtc_valid) {
          uint32_t local_now = (uint32_t)((int64_t)raw_now + (int64_t)(_node_prefs->tz_offset * 3600.0f));
          DateTime dt (local_now);
          snprintf(time_str, sizeof(time_str), "%02d:%02d", dt.hour(), dt.minute());
          if (compact_screen) {
            snprintf(date_str, sizeof(date_str), "%02d/%02d/%02d", dt.day(), dt.month(), dt.year() % 100);
          } else {
            snprintf(date_str, sizeof(date_str), "%02d/%02d/%d", dt.day(), dt.month(), dt.year());
          }
        } else {
          strcpy(date_str, compact_screen ? "--/--/--" : "--/--/----");
        }
      }

      if (_task->settings().showClock() && compact_screen) {
        display.setColor(UIColor::primary_txt);
        display.setTextSize(1);
        snprintf(tmp, sizeof(tmp), "MSG:%d", _task->getMsgCount());
        display.drawTextLeftAlign(0, UI_DOTS_Y + 5, tmp);
        display.setColor(UIColor::secondary_txt);
        display.drawTextRightAlign(display.width() - 1, UI_DOTS_Y + 5, date_str);

        display.setColor(UIColor::primary_txt);
        display.setTextSize(2);
        display.drawTextCentered(display.width() / 2, 30, time_str);

        // Battery capacity under the clock, e.g. "4.2V (100%)".
        {
          uint16_t mv = _task->getBattMilliVolts();
#ifndef BATT_MIN_MILLIVOLTS
  #define BATT_MIN_MILLIVOLTS 3000
#endif
#ifndef BATT_MAX_MILLIVOLTS
  #define BATT_MAX_MILLIVOLTS 4200
#endif
          int pct = ((int)mv - BATT_MIN_MILLIVOLTS) * 100 /
                    (BATT_MAX_MILLIVOLTS - BATT_MIN_MILLIVOLTS);
          if (pct < 0) pct = 0;
          if (pct > 100) pct = 100;
          display.setColor(UIColor::primary_txt);
          display.setTextSize(1);
          snprintf(tmp, sizeof(tmp), "%u.%uV (%d%%)",
                   (unsigned)(mv / 1000),
                   (unsigned)((mv % 1000) / 100),
                   pct);
          display.drawTextCentered(display.width() / 2, 42, tmp);
        }

        if (_task->hasConnection()) {
          // Buffered text shares one flush color on ST7789; keep body white (see endFrame).
          display.setColor(UIColor::primary_txt);
          display.setTextSize(1);
          display.drawTextCentered(display.width() / 2, 51, "< Connected >");
        } else if (_task->getBLEPin() != 0) { // BT pin
          display.setColor(UIColor::primary_txt);
          display.setTextSize(1);
          snprintf(tmp, sizeof(tmp), "Pin:%lu", (unsigned long)_task->getBLEPin());
          display.drawTextCentered(display.width() / 2, 51, tmp);
        }
      } else {
        display.setColor(UIColor::primary_txt);
        // larger unread message ui for non wifi variants
        display.setTextSize(2);
        sprintf(tmp, "MSG: %d", _task->getMsgCount());
        display.drawTextCentered(display.width() / 2, 22, tmp);
        if (_task->settings().showClock()) {
          display.setTextSize(3);
          display.drawTextCentered(display.width() / 2, 60, time_str);
          display.setTextSize(1);
          display.drawTextCentered(display.width() / 2, 80, date_str);
        }
        if (_task->hasConnection()) {
          display.setColor(UIColor::primary_txt);
          display.setTextSize(1);
          if (_task->settings().showClock())
            display.drawTextCentered(display.width() / 2, 110, "< Connected >");
          else
            display.drawTextCentered(display.width() / 2, 43, "< Connected >");
        } else if (_task->getBLEPin() != 0) { // BT pin
          display.setColor(UIColor::primary_txt);
          sprintf(tmp, "Pin:%lu", (unsigned long)_task->getBLEPin());
          if (_task->settings().showClock()) {
            display.setTextSize(1);
            display.drawTextCentered(display.width() / 2, 110, tmp);
          } else {
            display.setTextSize(2);
            display.drawTextCentered(display.width() / 2, 43, tmp);
          }
        }
      }
    } else if (_page == HomePage::RECENT) {
      display.setColor(UIColor::primary_txt);
      const int rowHeight = 9;
      const int listY = UI_DOTS_Y + 5;  // clear page dots
      const int listBottom = display.height() - 1;
      int visibleRowsCount = (listBottom - listY) / rowHeight;
      if (visibleRowsCount < 1) visibleRowsCount = 1;
      int totalRows = recentTotalRows();
      recentList.setViewport(totalRows, visibleRowsCount, rowHeight, listY);
      const int scrollGutter = recentList.needsScrollbar() ? 3 : 0;
      int rowY = listY;
      for (int row = 0; row < recentList.visibleRowsCount(); row++) {
        const AdvertPath* advert = recentAt(recentList.firstVisibleRowIndex() + row);
        if (!advert) break;
        int secs = _rtc->getCurrentTime() - advert->recv_timestamp;
        if (secs < 60) {
          sprintf(tmp, "%ds", secs);
        } else if (secs < 60*60) {
          sprintf(tmp, "%dm", secs / 60);
        } else {
          sprintf(tmp, "%dh", secs / (60*60));
        }

        int timestampWidth = display.getTextWidth(tmp);
        int maxNameWidth = display.width() - timestampWidth - 1 - scrollGutter;

        char filteredRecentName[sizeof(advert->name) * 2];
        display.translateUTF8ToBlocks(filteredRecentName, advert->name, sizeof(filteredRecentName));
        display.drawTextEllipsized(0, rowY, maxNameWidth, filteredRecentName);
        display.setCursor(display.width() - timestampWidth - 1 - scrollGutter, rowY);
        display.print(tmp);
        rowY += rowHeight;
      }
      if (totalRows == 0) {
        display.drawTextCentered(display.width() / 2, 32, "No recent adverts");
      } else {
        recentList.drawScrollbar(display);
      }
    } else if (_page == HomePage::CHATS) {
      // Page name already in status bar — body is unread count + Aktion only.
      display.setTextSize(1);
      display.setColor(UIColor::primary_txt);
      sprintf(tmp, "unread:%d", _task->getMsgCount());
      display.drawTextCentered(display.width() / 2, 28, tmp);
      display.setColor(UIColor::title_txt);
      drawAktionButton(display, HINT_OPEN);
    } else if (_page == HomePage::RADIO) {
      display.setColor(UIColor::primary_txt);
      display.setTextSize(1);
      // freq / sf
      display.setCursor(0, 20);
      sprintf(tmp, "FQ: %06.3f   SF: %d", _node_prefs->freq, _node_prefs->sf);
      display.print(tmp);

      display.setCursor(0, 31);
      sprintf(tmp, "BW: %03.2f     CR: %d", _node_prefs->bw, _node_prefs->cr);
      display.print(tmp);

      // tx power,  noise floor
      display.setCursor(0, 42);
      sprintf(tmp, "TX: %ddBm", _node_prefs->tx_power_dbm);
      display.print(tmp);
      display.setCursor(0, 53);
      sprintf(tmp, "Noise floor: %d", radio_driver.getNoiseFloor());
      display.print(tmp);
    } else if (_page == HomePage::BLUETOOTH) {
      // No center toggle icon — bottom Aktion button is the control.
      const bool bt_on = _task->isBluetoothEnabled();
      display.setTextSize(1);
      display.setColor(UIColor::secondary_txt);
      display.drawTextCentered(display.width() / 2, 28, bt_on ? "Bluetooth: ON" : "Bluetooth: OFF");
      display.setColor(UIColor::title_txt);
      drawAktionButton(display, bt_on ? HINT_BT_OFF : HINT_BT_ON);
    } else if (_page == HomePage::ADVERT) {
      // Title already in status bar; Aktion sends flood advert.
      display.setColor(UIColor::title_txt);
      drawAktionButton(display, HINT_ADVERT);
    } else if (_page == HomePage::GPS) {
      LocationProvider* nmea = sensors.getLocationProvider();
      char buf[50];
      bool gps_state = _task->getGPSState();
      bool hasFix = false;
      char age_buf[20] = "";
      if (nmea != NULL) {
        uint32_t fix_age = nmea->getLastFixAge();
        if (fix_age == UINT32_MAX) {
          strcpy(age_buf, "no fix");
        } else {
          formatFixAgeLabel(age_buf, sizeof(age_buf), fix_age);
          hasFix = true;
        }
      }

      // Status rows left, compass right. The course needs movement.
      int y = 18;
      display.setTextSize(1);
      bool cog_valid = false;
      float cog_deg = 0.0f;
      if (nmea == NULL) {
        display.setColor(UIColor::secondary_txt);
        display.drawTextCentered(display.width() / 2, y, "GPS unreachable");
      } else if (!gps_state) {
        display.setColor(UIColor::secondary_txt);
        display.drawTextCentered(display.width() / 2, 28, "GPS: OFF");
      } else {
        const int compass_r = 16;
        const int compass_cx = display.width() - compass_r - 3;
        const int compass_cy = 29;
        const int text_right = compass_cx - compass_r - 2;

        cog_valid = gpsCourseOverGroundDeg(cog_deg);

        display.setColor(UIColor::secondary_txt);
        display.drawTextLeftAlign(0, y, "Sat");
        display.setColor(UIColor::primary_txt);
        sprintf(buf, "%d", nmea->satellitesCount());
        display.drawTextRightAlign(text_right, y, buf);
        y += 9;
        display.setColor(UIColor::secondary_txt);
        display.drawTextLeftAlign(0, y, "Age");
        display.setColor(UIColor::primary_txt);
        if (strncmp(age_buf, "Age ", 4) == 0)
          display.drawTextRightAlign(text_right, y, age_buf + 4);
        else
          display.drawTextRightAlign(text_right, y, age_buf);
        if (hasFix) {
          y += 9;
          display.setColor(UIColor::secondary_txt);
          display.drawTextLeftAlign(0, y, "Pos");
          display.setColor(UIColor::primary_txt);
          sprintf(buf, "%.3f %.3f",
              nmea->getLatitude() / 1000000., nmea->getLongitude() / 1000000.);
          display.drawTextRightAlign(text_right, y, buf);
          y += 9;
          if (y + 9 < aktionContentCeiling(display)) {
            display.setColor(UIColor::secondary_txt);
            display.drawTextLeftAlign(0, y, "Alt");
            display.setColor(UIColor::primary_txt);
            sprintf(buf, "%.0fm", nmea->getAltitude() / 1000.);
            display.drawTextRightAlign(text_right, y, buf);
          }
        }
        if (cog_valid && y + 9 < aktionContentCeiling(display)) {
          y += 9;
          display.setColor(UIColor::secondary_txt);
          display.drawTextLeftAlign(0, y, "Course");
          display.setColor(UIColor::primary_txt);
          sprintf(buf, "%d", (int)(cog_deg + 0.5f));
          display.drawTextRightAlign(text_right, y, buf);
        }

        display.setColor(UIColor::primary_txt);
        tapDisp(display).drawCompassRose(compass_cx, compass_cy, compass_r, cog_valid, cog_deg);
        if (!cog_valid) {
          display.setColor(UIColor::secondary_txt);
          display.drawTextCentered(compass_cx, compass_cy - 6, "No");
          display.drawTextCentered(compass_cx, compass_cy + 2, "Course");
        }
      }
      display.setColor(UIColor::title_txt);
      drawAktionButton(display, gps_state ? HINT_GPS_OFF : HINT_GPS_ON);
      if (!gps_state) return 5000;
      return cog_valid ? 500 : 1000;
    } else if (_page == HomePage::DISCOVERY) {
      int totalRows = disc_nodes_count;
      const bool searching = millis() < discovery_req_time + 5000;
      display.setColor(UIColor::primary_txt);
      // Dense rows + one-line bottom Aktion → ~4 visible entries on 128×64.
      const int rowHeight = 9;
      const int listY = UI_DOTS_Y + 5;  // clear page dots
      const int listBottom = searching ? (display.height() - 1) : aktionContentCeiling(display);
      int visibleRowsCount = (listBottom - listY) / rowHeight;
      if (visibleRowsCount < 1) visibleRowsCount = 1;
      discoverList.setViewport(totalRows, visibleRowsCount, rowHeight, listY);
      const int scrollGutter = discoverList.needsScrollbar() ? 3 : 0;
      int rowY = listY;
      for (int row = 0; row < discoverList.visibleRowsCount(); row++) {
        int index = discoverList.firstVisibleRowIndex() + row;
        if (index >= totalRows) break;
        char name[32];
        auto node = &discovered[index];
        if ((node->name[0] == 0) || !_node_prefs->ui_nd_name) {
          mesh::Utils::toHex(name, node->pubkey_prefix, 4);
        } else {
          strncpy(name, node->name, 32);
        }
        char filteredName[sizeof(name) * 2];
        char snrText[12];
        if (strlen(name) <= 8) { // display snr_o
          sprintf(snrText, "%02.1f>%02.1f", node->snr_out, node->snr_in);
        } else {
          sprintf(snrText, "%02.1f", node->snr_in);
        }
        int snrWidth = display.getTextWidth(snrText);
        int maxNameWidth = display.width() - snrWidth - 1 - scrollGutter;
        display.translateUTF8ToBlocks(filteredName, name, sizeof(filteredName));
        display.drawTextEllipsized(0, rowY, maxNameWidth, filteredName);
        display.setCursor(display.width() - snrWidth - 1 - scrollGutter, rowY);
        display.print(snrText);
        rowY += rowHeight;
      }
      if (totalRows == 0 && !searching) {
        display.setColor(UIColor::secondary_txt);
        display.drawTextCentered(display.width() / 2, 28, "No nodes yet");
      } else {
        discoverList.drawScrollbar(display);
      }
      if (searching) {
        return 1000; // more frequent updates just after req
      } else {
        display.setColor(UIColor::title_txt);
        drawAktionButton(display, HINT_DISCOVER);
      }
    } else if (_page == HomePage::DISPLAY_PAGE) {
      display.setTextSize(1);
      display.setColor(UIColor::primary_txt);
      display.drawTextCentered(display.width() / 2, 28, "Display settings");
      display.setColor(UIColor::title_txt);
      drawAktionButton(display, HINT_OPEN);
    } else if (_page == HomePage::SHUTDOWN) {
      display.setColor(UIColor::corp_blue);
      display.setTextSize(1);
      if (_shutdown_init) {
        display.setColor(UIColor::warning_txt);
        display.drawTextCentered(display.width() / 2, 34, "hibernating...");
      } else if (_shutdown_armed) {
        // Center power icon between page-dots and bottom Aktion button.
        // 32px XBM uses isotropic min-scale (2.5) vs layout Y (3.75) → ~21 logical tall.
        const int icon_sz = 32;
        const int band_top = 18;  // clear of dots at y=14
        const int band_bot = aktionContentCeiling(display);
        const int vis_h = (icon_sz * 2) / 3;
        int y_icon = band_top + (band_bot - band_top - vis_h) / 2;
        if (y_icon < band_top) y_icon = band_top;
        display.setColor(UIColor::warning_txt);
        display.drawXbm((display.width() - icon_sz) / 2, y_icon, power_icon, icon_sz, icon_sz);
        display.setColor(UIColor::title_txt);
        drawAktionButton(display, HINT_AGAIN);
        return 500;
      } else {
        // Title already in status bar ("Hibernate"); icon vertically centered in body.
        const int icon_sz = 32;
        const int band_top = 18;  // clear of dots at y=14
        const int band_bot = aktionContentCeiling(display);
        const int vis_h = (icon_sz * 2) / 3;
        int y_icon = band_top + (band_bot - band_top - vis_h) / 2;
        if (y_icon < band_top) y_icon = band_top;
        display.setColor(UIColor::corp_blue);
        display.drawXbm((display.width() - icon_sz) / 2, y_icon, power_icon, icon_sz, icon_sz);
        display.setColor(UIColor::title_txt);
        drawAktionButton(display, HINT_HIBERNATE);
      }
    }
    // Charge breath is overlay-only (pulseChargeBreath) while docked — do not
    // force a 400ms full Home redraw (clock/date/% + dots wipe/restore flicker).
    return 5000;   // next render after 5000 ms
  }

  bool handleInput(char c) override {
    if (c == KEY_LEFT || c == KEY_PREV) {
      clearShutdownArmed();
      _page = (_page + HomePage::Count - 1) % HomePage::Count;
      return true;
    }
    if (c == KEY_NEXT || c == KEY_RIGHT) {
      clearShutdownArmed();
      _page = (_page + 1) % HomePage::Count;
      // No page-entry alert splash — open directly into content.
      return true;
    }
    if (c == KEY_UP || c == KEY_DOWN) {
      ContentList* contentList = activeList();
      if (!contentList) return false;
      if (_page == HomePage::RECENT) {
        contentList->setViewport(recentTotalRows(), contentList->visibleRowsCount(), 9, UI_DOTS_Y + 5);
      } else {
        contentList->setViewport((int)disc_nodes_count, contentList->visibleRowsCount(), 9, UI_DOTS_Y + 5);
      }
      return contentList->scrollByRow(c == KEY_UP ? -1 : 1);
    }
    // Title/select = rename; center on home MSG = open chats
    if (c == KEY_SELECT && _page == HomePage::FIRST) {
      _task->openNameEditor();
      return true;
    }
    if (c == KEY_ENTER && _page == HomePage::FIRST) {
      _task->openChatsList();
      return true;
    }
    if (c == KEY_ENTER && _page == HomePage::CHATS) {
      _task->openChatsList();
      return true;
    }
    if (c == KEY_ENTER && _page == HomePage::DISPLAY_PAGE) {
      _task->openDisplaySettings();
      return true;
    }
    if (c == KEY_ENTER && _page == HomePage::BLUETOOTH) {
      if (_task->isBluetoothEnabled()) {  // toggle Bluetooth on/off
        _task->disableBluetooth();
      } else {
        _task->enableBluetooth();
      }
      return true;
    }
    if (c == KEY_ENTER && _page == HomePage::ADVERT) {
      _task->notify(UIEventType::ack);

      mesh::Packet* pkt;
      if (_node_prefs->advert_loc_policy == ADVERT_LOC_NONE) {
        pkt = _task->getMesh()->createSelfAdvert(_node_prefs->node_name);
      } else {
        pkt = _task->getMesh()->createSelfAdvert(_node_prefs->node_name, sensors.node_lat, sensors.node_lon);
      }
      if (pkt) {
        _task->getMesh()->sendZeroHop(pkt);
        _task->showAlert("Advert sent!", 1000);
      } else {
        _task->showAlert("Advert failed..", 1000);
      }
      return true;
    }
    if (c == KEY_ENTER && _page == HomePage::GPS) {
      if (_node_prefs->ui_gps_action == 1) _task->triggerGPS(); else _task->toggleGPS();
      return true;
    }
    if (c == KEY_ENTER && _page == HomePage::DISCOVERY) {
      if (millis() > discovery_req_time + 5000) { // rate limiter
        sendDiscoverRequest();
      }
      return true;
    }
    if (c == KEY_SELECT && _page == HomePage::DISCOVERY) {
      _node_prefs->ui_nd_name = !_node_prefs->ui_nd_name;
      return true;
    }
    if (c == KEY_ENTER && _page == HomePage::SHUTDOWN) {
      // Two-step confirm: first arms, second actually hibernates (avoids
      // accidental power-off from a single center tap / button press).
      if (!_shutdown_armed) {
        _shutdown_armed = true;
        _shutdown_armed_ms = millis();
        _task->showAlert("Confirm again", 2000);
        return true;
      }
      if ((millis() - _shutdown_armed_ms) < 250) {
        // Ignore bounce / same-gesture double fire (keep 2-tap protect)
        return true;
      }
      _shutdown_init = true;  // need to wait for button to be released
      return true;
    }
    return false;
  }

  bool handleTap(int16_t lx, int16_t ly) override {
    // L/R: driver fires on edge release / horiz swipe (hold=0). Center/title: short release hold.
    // Hibernate still needs a second center tap (2-tap confirm), not a longer hold.
    const uint16_t CENTER_HOLD_MS = 5;
    const bool long_enough = tap_touch.lastHoldMs() >= CENTER_HOLD_MS;

    // Title → name editor (treat like activate — needs deliberate hold)
    if (ly < UI_TITLE_H && lx < 92) {
      if (!long_enough) return false;
      _task->openNameEditor();
      return true;
    }

    // L/R always leave any page (including Hibernate) — never gate behind confirm.
    // Skip L/R steal when the tap is on the Aktion button (often near bottom center).
    const bool on_aktion = _aktion_hit && lx >= _aktion_x0 && lx <= _aktion_x1
        && ly >= _aktion_y0 && ly <= _aktion_y1;
    if (!on_aktion && ly >= UI_DOTS_Y + 2 && ly <= 58) {
      if (lx < 36) return handleInput(KEY_PREV);
      if (lx > 92) return handleInput(KEY_NEXT);
    }

    // Bordered Aktion control is the page-action tap target (same as KEY_ENTER).
    if (on_aktion && long_enough)
      return handleInput(KEY_ENTER);

    if (_page == HomePage::RECENT || _page == HomePage::DISCOVERY) {
      ContentList* contentList = activeList();
      int index = contentList ? contentList->rowIndexAtYPosition(ly) : -1;
      if (index >= 0) return openListItem(index);
      return false;
    }

    // TAP: no center-icon activate — only Aktion button (plus Home MSG strip below).
    if (_page == HomePage::SHUTDOWN)
      return false;
    if (_page == HomePage::GPS) return false;
    if (_page == HomePage::BLUETOOTH) return false;
    if (_page == HomePage::ADVERT) return false;
    if (_page == HomePage::CHATS) return false;
    if (_page == HomePage::DISPLAY_PAGE) return false;

    if (_page == HomePage::SHUTDOWN) {
      if (lx >= 52 && lx <= 76 && ly >= 16 && ly <= 52 && long_enough)
        return handleInput(KEY_ENTER);
      return false;
    }
    if (ly >= UI_DOTS_Y + 2 && ly <= 58) {
      // Home / Recent / Radio: keep narrow center activate (e.g. open chats).
      if (lx >= 52 && lx <= 76 && ly <= 50 && long_enough)
        return handleInput(KEY_ENTER);
    }
    return false; // dead zone / too-short center — ignore
  }
};

class NameEditScreen : public TapUIScreen {
  UITask* _task;
  VirtualKeyboard _kb;
  bool _dirty;

public:
  NameEditScreen(UITask* task) : _task(task), _dirty(false) {}

  void open() {
    NodePrefs* prefs = _task->getNodePrefs();
    _kb.begin(prefs ? prefs->node_name : "", "Name (OK=save)");
    _dirty = false;
  }

  int render(DisplayDriver& display) override {
    _kb.draw(display);
    return 200;
  }

  bool handleInput(char c) override {
    VirtualKeyboard::Action act;
    char ch;
    if (!_kb.handleKey(c, act, ch)) return false;
    if (act == VirtualKeyboard::Enter) {
      NodePrefs* prefs = _task->getNodePrefs();
      if (prefs) {
        strncpy(prefs->node_name, _kb.text(), sizeof(prefs->node_name) - 1);
        prefs->node_name[sizeof(prefs->node_name) - 1] = 0;
        _task->getMesh()->savePrefs();
        _task->showAlert("Name saved", 800);
      }
      _task->gotoHomeScreen();
      return true;
    }
    if (act == VirtualKeyboard::Cancel) {
      _task->gotoHomeScreen();
      return true;
    }
    _dirty = true;
    return true;
  }

  bool handleTap(int16_t lx, int16_t ly) override {
    VirtualKeyboard::Action act;
    char ch;
    if (!_kb.handleTap(lx, ly, act, ch)) return false;
    if (act == VirtualKeyboard::Enter) {
      NodePrefs* prefs = _task->getNodePrefs();
      if (prefs) {
        strncpy(prefs->node_name, _kb.text(), sizeof(prefs->node_name) - 1);
        prefs->node_name[sizeof(prefs->node_name) - 1] = 0;
        _task->getMesh()->savePrefs();
        _task->showAlert("Name saved", 800);
      }
      _task->gotoHomeScreen();
      return true;
    }
    if (act == VirtualKeyboard::Cancel) {
      _task->gotoHomeScreen();
      return true;
    }
    _dirty = true;
    return true;
  }
};

#ifndef UI_MSG_PREVIEW_SIZE
  #define UI_MSG_PREVIEW_SIZE 78
#endif

class MsgPreviewScreen : public TapUIScreen {
  UITask* _task;
  mesh::RTCClock* _rtc;

  struct MsgEntry {
    uint32_t timestamp;
    char origin[62];
    char msg[UI_MSG_PREVIEW_SIZE];
  };
  #define MAX_UNREAD_MSGS   32
  int num_unread;
  int head = MAX_UNREAD_MSGS - 1; // index of latest unread message
  int browse = MAX_UNREAD_MSGS - 1; // index of the preview on screen
  MsgEntry unread[MAX_UNREAD_MSGS];

  int oldestIndex() const {
    return (head + MAX_UNREAD_MSGS - num_unread + 1) % MAX_UNREAD_MSGS;
  }

public:
  MsgPreviewScreen(UITask* task, mesh::RTCClock* rtc) : _task(task), _rtc(rtc) { num_unread = 0; }

  // Messages read in the chat list are no longer unread here.
  void markRead(int n) { num_unread = n < num_unread ? num_unread - n : 0; }

  void addPreview(uint8_t path_count, const char* from_name, const char* msg) {
    head = (head + 1) % MAX_UNREAD_MSGS;
    if (num_unread < MAX_UNREAD_MSGS) num_unread++;
    browse = head;

    auto p = &unread[head];
    p->timestamp = _rtc->getCurrentTime();
    if (path_count == 0xFF) {
      snprintf(p->origin, sizeof(p->origin), "(D) %s:", from_name);
    } else {
      snprintf(p->origin, sizeof(p->origin), "(%d) %s:", (uint32_t) path_count, from_name);
    }
    StrHelper::strncpy(p->msg, msg, sizeof(p->msg));
  }

  int render(DisplayDriver& display) override {
    char tmp[24];
    display.setCursor(0, 0);
    display.setTextSize(1);
    display.setColor(UIColor::corp_blue);
    int pos = 1;
    if (num_unread > 0) {
      pos = (head - browse + MAX_UNREAD_MSGS) % MAX_UNREAD_MSGS + 1;
      if (pos > num_unread) pos = num_unread;
    }
    snprintf(tmp, sizeof(tmp), "Unread Msg: %d/%d", pos, num_unread);
    display.print(tmp);

    auto p = &unread[browse];

    int secs = _rtc->getCurrentTime() - p->timestamp;
    if (secs < 60) {
      sprintf(tmp, "%ds", secs);
    } else if (secs < 60*60) {
      sprintf(tmp, "%dm", secs / 60);
    } else {
      sprintf(tmp, "%dh", secs / (60*60));
    }
    display.setCursor(display.width() - display.getTextWidth(tmp) - 2, 0);
    display.print(tmp);

    display.drawRect(0, 11, display.width(), 1);  // horiz line

    display.setCursor(0, 14);
    display.setColor(UIColor::secondary_txt);
    char filtered_origin[sizeof(p->origin) * 2];
    display.translateUTF8ToBlocks(filtered_origin, p->origin, sizeof(filtered_origin));
    display.print(filtered_origin);

    display.setCursor(0, 25);
    display.setColor(UIColor::primary_txt);
    char filtered_msg[sizeof(p->msg) * 2];
    display.translateUTF8ToBlocks(filtered_msg, p->msg, sizeof(filtered_msg));
    display.printWordWrap(filtered_msg, display.width());

    return display.isEink() ? 10000 : 1000; // 10 s for eink
  }

  bool handleInput(char c) override {
    if (c == KEY_UP) {
      // Newer unread message. Stay on the newest.
      if (num_unread > 1 && browse != head) {
        browse = (browse + 1) % MAX_UNREAD_MSGS;
      }
      return true;
    }
    if (c == KEY_DOWN) {
      // Older unread message. Stay on the oldest.
      if (num_unread > 1 && browse != oldestIndex()) {
        browse = (browse + MAX_UNREAD_MSGS - 1) % MAX_UNREAD_MSGS;
      }
      return true;
    }
    if (c == KEY_NEXT || c == KEY_RIGHT) {
      // Button: next older unread message. On the oldest, clear the queue and leave.
      int pos = (head - browse + MAX_UNREAD_MSGS) % MAX_UNREAD_MSGS + 1;
      if (pos < num_unread) {
        browse = (browse + MAX_UNREAD_MSGS - 1) % MAX_UNREAD_MSGS;
        return true;
      }
      num_unread = 0;
      browse = head;
      if (!_task->resumeCompose()) _task->gotoHomeScreen();
      return true;
    }
    if (c == KEY_ENTER) {
      num_unread = 0;  // clear unread queue
      browse = head;
      if (!_task->resumeCompose()) _task->gotoHomeScreen();
      return true;
    }
    return false;
  }

  bool handleTap(int16_t lx, int16_t ly) override {
    (void)lx; (void)ly;
    // Tap opens chats list (history kept in ChatStore).
    if (!_task->resumeCompose()) _task->openChatsList();
    return true;
  }
};

void UITask::begin(DisplayDriver* display, SensorManager* sensors, NodePrefs* node_prefs, MultiSerialInterface* serial,
                   BaseChatMesh* mesh, uint32_t ble_pin, const char* ver, const char* build_date)
{
  _display = display;
  _sensors = sensors;
  _interfaceManager = serial;
  the_mesh = mesh;
  _ble_pin = ble_pin;

#if defined(PIN_USER_BTN)
  // 5 s hold hibernates; the variant's target.cpp sets 1 s for companion-new
  user_btn = MomentaryButton(PIN_USER_BTN, 5000, true, true);
  user_btn.begin();
#endif

  _node_prefs = node_prefs;
  _settings.begin(node_prefs, mesh);
  _auto_off = millis() + _settings.autoOffDelay() * 1000;
  _backlight_off = millis() + _node_prefs->ui_backlight_delay * 1000;

  if (_display != NULL) {
    _display->turnOn(_node_prefs->ui_max_partial);
  }



  ui_started_at = millis();
  _alert_expiry = 0;

  splash = new SplashScreen(this, ver, build_date);
  home = new HomeScreen(this, &rtc_clock, sensors, node_prefs);
  msg_preview = new MsgPreviewScreen(this, &rtc_clock);
  name_edit = new NameEditScreen(this);
  chats_list = new ChatsListScreen(this);
  chat_thread = new ChatThreadScreen(this);
  chat_compose = new ChatComposeScreen(this);
  display_settings = new DisplaySettingsScreen(this);
  number_input = new NumberInputScreen(this);
  option_input = new OptionSelectionScreen(this);
  // FT6336U: lock to one bus; rate-limited poll (no INT — SoftDevice/NFC pin).
  if (!tap_touch.begin(SCREEN_TOUCH_INT, FT6336_I2C_ADDR)) {
    showAlert("Touch not found", 1500);
  }
  setCurrScreen(splash);
}

void UITask::openNameEditor() {
  if (name_edit) {
    ((NameEditScreen*)name_edit)->open();
    setCurrScreen(name_edit);
    _next_refresh = 0;
  }
}

void UITask::openChatsList() {
  if (chats_list) {
    ((ChatsListScreen*)chats_list)->open();
    setCurrScreen(chats_list);
    _next_refresh = 0;
  }
}

void UITask::openChatThread(uint8_t kind, const uint8_t* pubkey8, uint8_t channel_idx, const char* name) {
  if (chat_thread) {
    ((MsgPreviewScreen*)msg_preview)->markRead(_chat.unreadIn(kind, pubkey8, channel_idx));
    ((ChatThreadScreen*)chat_thread)->open(kind, pubkey8, channel_idx, name);
    setCurrScreen(chat_thread);
    _next_refresh = 0;
  }
}

void UITask::openChatCompose() {
  if (!chat_compose || !chat_thread) return;
  auto* thr = (ChatThreadScreen*)chat_thread;
  ((ChatComposeScreen*)chat_compose)->open(thr->name());
  setCurrScreen(chat_compose);
  _next_refresh = 0;
}

void UITask::openChatThreadFromCompose() {
  if (chat_thread) {
    setCurrScreen(chat_thread);
    _next_refresh = 0;
  }
}

void UITask::openDisplaySettings() {
  if (display_settings) {
    ((DisplaySettingsScreen*)display_settings)->open();
    setCurrScreen(display_settings);
    _next_refresh = 0;
  }
}

void UITask::openAutoOffEditor() {
  if (!number_input) return;
  char seed[12];
  snprintf(seed, sizeof(seed), "%lu", (unsigned long)_settings.autoOffDelay());
  ((NumberInputScreen*)number_input)->open(seed, "Seconds (OK=save)");
  setCurrScreen(number_input);
  _next_refresh = 0;
}

void UITask::acceptNumberInput(const char* text) {
  const char* error = nullptr;
  if (!_settings.setAutoOffDelayText(text, &error)) {
    if (error) showAlert(error, 1000);
    return;
  }
  refreshAutoOff();
  openDisplaySettings();
}

void UITask::cancelNumberInput() {
  openDisplaySettings();
}

static const uint8_t OPTION_INPUT_KEEP = 1;
static const uint8_t OPTION_INPUT_PREVIEW = 2;

void UITask::openKeepDisplayOnPicker() {
  if (!option_input) return;
  static const char* options[] = {"USB", "BLE", "USB+BLE", "NEVER"};
  _option_input_kind = OPTION_INPUT_KEEP;
  ((OptionSelectionScreen*)option_input)->open(
      "Keep Display on", options, 4, (uint8_t)_settings.keepDisplayOn());
  setCurrScreen(option_input);
  _next_refresh = 0;
}

void UITask::openPreviewMessagesPicker() {
  if (!option_input) return;
  static const char* options[] = {"ALWAYS", "NOT CONNECTED", "NEVER"};
  _option_input_kind = OPTION_INPUT_PREVIEW;
  ((OptionSelectionScreen*)option_input)->open(
      "Preview Messages", options, 3, (uint8_t)_settings.previewMessages());
  setCurrScreen(option_input);
  _next_refresh = 0;
}

void UITask::acceptOptionInput(uint8_t index) {
  if (_option_input_kind == OPTION_INPUT_KEEP) {
    _settings.setKeepDisplayOn((KeepDisplayOn)index);
  } else if (_option_input_kind == OPTION_INPUT_PREVIEW) {
    _settings.setPreviewMessages((PreviewMessages)index);
  }
  _option_input_kind = 0;
  openDisplaySettings();
}

void UITask::cancelOptionInput() {
  _option_input_kind = 0;
  openDisplaySettings();
}

void UITask::refreshAutoOff() {
  _auto_off = millis() + _settings.autoOffDelay() * 1000;
}

bool UITask::usesNativePixels() const {
  return curr == chats_list || curr == chat_thread || curr == chat_compose ||
         curr == name_edit || curr == display_settings || curr == number_input ||
         curr == option_input;
}

bool UITask::sendChatText(const char* text) {
  if (!text || !text[0] || !the_mesh || !chat_thread || !_node_prefs) return false;
  auto* thr = (ChatThreadScreen*)chat_thread;
  uint32_t ts = rtc_clock.getCurrentTime();

  if (thr->kind() == CHAT_KIND_DM) {
    ContactInfo* c = the_mesh->lookupContactByPubKey(thr->pubkey(), 8);
    if (!c) {
      showAlert("Unknown contact", 1200);
      return false;
    }
    uint32_t expected_ack = 0, est_timeout = 0;
    int r = the_mesh->sendMessage(*c, ts, 0, text, expected_ack, est_timeout);
    if (r == MSG_SEND_FAILED) return false;
    _chat.addDm(c->id.pub_key, c->name, text, ts, true);
    notify(UIEventType::ack);
    return true;
  }

  ChannelDetails ch;
  if (!the_mesh->getChannel(thr->channelIdx(), ch) || ch.name[0] == 0) {
    showAlert("Unknown channel", 1200);
    return false;
  }
  int text_len = (int)strlen(text);
  if (!the_mesh->sendGroupMessage(ts, ch.channel, _node_prefs->node_name, text, text_len)) {
    return false;
  }
  _chat.addChannel(thr->channelIdx(), ch.name, text, ts, true);
  notify(UIEventType::ack);
  return true;
}

void UITask::showAlert(const char* text, int duration_millis) {
  strcpy(_alert, text);
  _alert_expiry = millis() + duration_millis;
}

void UITask::notify(UIEventType t) {

}

void UITask::onMessageRecv(mesh::Packet *pkt, const ContactInfo &from, uint8_t txt_type, uint32_t sender_timestamp, const char* text) {
  // we only want to show text messages on display, not cli data
  if (!(txt_type == TXT_TYPE_PLAIN || txt_type == TXT_TYPE_SIGNED_PLAIN)) return;

  _chat.addDm(from.id.pub_key, from.name, text, sender_timestamp ? sender_timestamp : rtc_clock.getCurrentTime(), false);
  // Stay in thread/compose if already viewing chats
  bool in_chat_ui = (curr == chats_list || curr == chat_thread || curr == chat_compose ||
                     curr == display_settings || curr == number_input ||
                     curr == option_input);

  uint8_t path_count = pkt->isRouteFlood() ? pkt->getPathHashCount() : 0xFF;
  ((MsgPreviewScreen *) msg_preview)->addPreview(path_count, from.name, text);
  // With the phone connected the message goes there; no preview on the device.
  if (_settings.checkShowPreview(hasConnection()) && (!in_chat_ui || isDisplayOff())) {
    openMsgPreview();
  } else {
    _next_refresh = 0;
  }

  if (_display != NULL) {
    if (_display->isOn()) {
      _auto_off = millis() + _settings.autoOffDelay() * 1000;  // extend the auto-off timer
      _next_refresh = 100;  // trigger refresh
      if (_node_prefs->ui_backlight_on_msgs) {
        _backlight_off = millis() + _node_prefs->ui_backlight_delay * 1000;
      }
    }
  }

  if (!hasConnection()) {
    notify(UIEventType::contactMessage);
  }
}

void UITask::onChannelMessageRecv(mesh::Packet *pkt, ChannelDetails& channel_details, const char* text) {
  {
    int cidx = the_mesh ? the_mesh->findChannelIdx(channel_details.channel) : -1;
    if (cidx < 0) cidx = 0;
    _chat.addChannel((uint8_t)cidx, channel_details.name, text, rtc_clock.getCurrentTime(), false);
  }
  bool in_chat_ui = (curr == chats_list || curr == chat_thread || curr == chat_compose ||
                     curr == display_settings || curr == number_input ||
                     curr == option_input);

  uint8_t path_count = pkt->isRouteFlood() ? pkt->getPathHashCount() : 0xFF;
  ((MsgPreviewScreen *) msg_preview)->addPreview(path_count, channel_details.name, text);
  // With the phone connected the message goes there; no preview on the device.
  if (_settings.checkShowPreview(hasConnection()) && (!in_chat_ui || isDisplayOff())) {
    openMsgPreview();
  } else {
    _next_refresh = 0;
  }

  if (_display != NULL) {
    if (_display->isOn()) {
    _auto_off = millis() + _settings.autoOffDelay() * 1000;  // extend the auto-off timer
    _next_refresh = 100;  // trigger refresh
    }
  }

  if (!hasConnection()) {
    notify(UIEventType::channelMessage);
  }
}

void UITask::onQueueSizeChanged(int msgcount) {
  _msgcount = msgcount;
  if (msgcount == 0) {
    // Companion app drained offline queue — don't yank on-device chat UI
    if (curr == chats_list || curr == chat_thread || curr == chat_compose || curr == name_edit ||
        curr == display_settings || curr == number_input || curr == option_input) {
      return;
    }
    // Fetched by the phone while the display is off: still show it after the wake.
    if (curr == msg_preview && isDisplayOff()) return;
    if (!resumeCompose()) gotoHomeScreen();
  }
}

void UITask::onDiscoveredContact(ContactInfo &contact, bool is_new, uint8_t path_len, const uint8_t* path) {
  if (!hasConnection()) {
    notify(UIEventType::newContactMessage);
  }

  ((HomeScreen *) home)->addToRecents(contact);
}

void UITask::onControlDataRecv(const mesh::Packet* packet) {
  if (packet->payload_len >= 14 && (packet->payload[0] & 0xF0) == CTL_TYPE_NODE_DISCOVER_RESP) {
    ((HomeScreen *) home)->handleDiscoverResponse(packet);
  }
}

void UITask::userLedHandler() {
}

void UITask::setCurrScreen(TapUIScreen* c) {
  curr = c;
  _next_refresh = 100;
}

// A message that arrives with the display off waits here for the next button wake.
void UITask::openMsgPreview() {
  if (curr == chat_compose) _resume_compose = true;
  setCurrScreen(msg_preview);
}

// Back to a text that was being written when the message came in.
bool UITask::resumeCompose() {
  if (!_resume_compose) return false;
  _resume_compose = false;
  setCurrScreen(chat_compose);
  return true;
}

/*
  hardware-agnostic pre-shutdown activity should be done here
*/
void UITask::shutdown(bool restart){


  if (restart) {
    _board->reboot();
  } else {
    if (_display != NULL && _display->isEink()) {
      _display->turnOff(true);
    } else if (_display != NULL) {
      _display->turnOff(true);
    }
    // Power off board including radio, display, GPS and components
    _board->powerOff();
  }
}

bool UITask::isButtonPressed() const {
#ifdef PIN_USER_BTN
  return user_btn.isPressed();
#else
  return false;
#endif
}

void UITask::loop() {
  char c = 0;
#if   defined(PIN_USER_BTN)
  int ev = user_btn.check();
  #ifdef UI_HAS_NAV_INPUT
  if (ev == BUTTON_EVENT_CLICK) {
    c = checkDisplayOn(KEY_ENTER);
  } else if (ev == BUTTON_EVENT_LONG_PRESS) {
    display.turnOff(true);
  } else if (ev == BUTTON_EVENT_DOUBLE_CLICK) {
    c = handleDoubleClick(KEY_SELECT);
  } else if (ev == BUTTON_EVENT_TRIPLE_CLICK) {
    c = handleTripleClick(KEY_SELECT);
  }
  #else
  if (ev == BUTTON_EVENT_CLICK) {
    // Chats list: one press opens the highlighted chat. Elsewhere it stays next page.
    if (curr == chats_list) {
      c = checkDisplayOn(KEY_ENTER);
    } else
    {
      c = checkDisplayOn(KEY_NEXT);
    }
  } else if (ev == BUTTON_EVENT_LONG_PRESS) {
    // First 8 s: keep CLI/rescue. Later: long-press hibernates from any page.
    // Short click stays KEY_NEXT and must not shut down.
    if (millis() - ui_started_at < 8000) {
      c = handleLongPress(KEY_ENTER);
    } else {
      shutdown(false);
      c = 0;
    }
  } else if (ev == BUTTON_EVENT_DOUBLE_CLICK) {
    // Chats list: double press moves the highlight to the next chat.
    if (curr == chats_list) {
      c = handleDoubleClick(KEY_NEXT);
    } else
    {
      c = handleDoubleClick(KEY_PREV);
    }
  } else if (ev == BUTTON_EVENT_TRIPLE_CLICK) {
    c = handleTripleClick(KEY_SELECT);
  }
  #endif  
#endif
  // With the display off only the button wakes: a touch can come from carrying the node.
  if (_display != NULL && !_display->isOn()) {
    tap_touch.ignoreUntilRelease();
  } else if (c == 0 && _display != NULL) {
    // Always poll (retryIfNeeded inside). Do not gate on isReady — begin can race the rail.
    int16_t lx, ly;
    // Chat list/thread/keyboard (and name edit) use native 320×240 pixels.
    const bool native_ui = usesNativePixels();
    const bool tapped = native_ui ? tap_touch.pollPhysical(lx, ly)
                                  : tap_touch.pollLogical(lx, ly);
    if (tapped) {
      _auto_off = millis() + _settings.autoOffDelay() * 1000;
      // Vertical drag → scroll lists (never page nav). Keyboard screens keep KEY_UP/DOWN.
      int8_t scroll = tap_touch.consumeScrollDir();
      if (scroll != 0) {
        const bool keyboard = (curr == chat_compose || curr == name_edit || curr == number_input);
        if (!keyboard && curr && curr->handleInput(scroll < 0 ? KEY_UP : KEY_DOWN)) {
          _next_refresh = 0;
        }
      } else if (curr && curr->handleTap(lx, ly)) {
        _next_refresh = 0;
      }
    }
  }

  if (c != 0 && curr) {
    curr->handleInput(c);
    _auto_off = millis() + _settings.autoOffDelay() * 1000;   // extend auto-off timer
    _next_refresh = 100;  // trigger refresh
  }

  userLedHandler();


  if (curr) curr->poll();

  if (_display != NULL && _display->isOn()) {
    if (millis() >= _next_refresh && curr) {
      const bool native_ui = usesNativePixels();
      tapDisp(_display)->setNativePixels(native_ui);
      _display->startFrame();
      int delay_millis = curr->render(*_display);
      if (millis() < _alert_expiry) {  // render alert popup
        _display->setTextSize(1);
        int y = _display->height() / 3;
        int p = _display->height() / 32;
        _display->setColor(UIColor::popup_bkg);
        _display->fillRect(p, y, _display->width() - p*2, y);
        _display->setColor(UIColor::popup_txt);  // draw box border
        _display->drawRect(p, y, _display->width() - p*2, y);
        _display->drawTextCentered(_display->width() / 2, y + p*3, _alert);
        _next_refresh = _alert_expiry;   // will need refresh when alert is dismissed
      } else {
        _next_refresh = millis() + delay_millis;
      }
      _display->endFrame();
      tapDisp(_display)->setNativePixels(false);
      if (curr == home) {
        ((HomeScreen*)home)->scheduleNextChargeBreath();
      }
    }
    // Home while charging: animate battery fill without re-flushing clock/date/dots.
    else if (curr == home && ((HomeScreen*)home)->chargeBreathDue()) {
      ((HomeScreen*)home)->pulseChargeBreath(*_display);
      ((HomeScreen*)home)->scheduleNextChargeBreath();
    }
    if (_settings.autoOffDelay() > 0) {
      if (_settings.checkKeepDisplayAwake(board.isExternalPowered(), hasConnection())) {
        _auto_off = millis() + _settings.autoOffDelay() * 1000;
      }
      if (millis() > _auto_off) {
        if (_node_prefs->ui_auto_off_blank &&
              !(_node_prefs->ui_auto_off_keep_msgs 
                          && curr == msg_preview)) { 
            // don't blank if messages are waiting
            _display->turnOff(true);
        } else {
          _display->turnOff();
        }
      }
    }
  }


}

char UITask::checkDisplayOn(char c) {
  if (_display != NULL) {
    if (!_display->isOn()) {
      _display->turnOn(_node_prefs->ui_max_partial);   // turn display on and consume event
      c = 0;
    }
    _auto_off = millis() + _settings.autoOffDelay() * 1000;   // extend auto-off timer
    if (_node_prefs->ui_backlight_on_keys) {
      _backlight_off = millis() + _node_prefs->ui_backlight_delay * 1000;
    }
    _next_refresh = 0;  // trigger refresh
  }
  return c;
}

char UITask::handleLongPress(char c) {
  if (millis() - ui_started_at < 8000) {   // long press in first 8 seconds since startup -> CLI/rescue
    the_mesh->enterCLIRescue();
    c = 0;   // consume event
  }
  return c;
}

char UITask::handleDoubleClick(char c) {
  MESH_DEBUG_PRINTLN("UITask: double-click triggered");
  return checkDisplayOn(c);
}

char UITask::handleTripleClick(char c) {
  MESH_DEBUG_PRINTLN("UITask: triple click triggered");
  checkDisplayOn(c);
  // no buzzer on the TAP
  c = 0;
  return c;
}


bool UITask::getGPSState() {
  if (_sensors != NULL) {
    int num = _sensors->getNumSettings();
    for (int i = 0; i < num; i++) {
      if (strcmp(_sensors->getSettingName(i), "gps") == 0) {
        return !strcmp(_sensors->getSettingValue(i), "1");
      }
    }
  }
  return false;
}

void UITask::toggleGPS() {
    if (_sensors != NULL) {
    // toggle GPS on/off
    int num = _sensors->getNumSettings();
    for (int i = 0; i < num; i++) {
      if (strcmp(_sensors->getSettingName(i), "gps") == 0) {
        if (strcmp(_sensors->getSettingValue(i), "1") == 0) {
          _node_prefs->getGpsPrefs()->setGpsEnabled(*_sensors, false);
          notify(UIEventType::ack);
        } else {
          _node_prefs->getGpsPrefs()->setGpsEnabled(*_sensors, true);
          notify(UIEventType::ack);
        }
        // GPS soft-off must never drop 3V3_S (TFT + FT6336 share WB_IO2).
        // Re-assert rail + backlight after every toggle so a bad power path cannot hard-lock.
#ifdef PIN_3V3_EN
        pinMode(PIN_3V3_EN, OUTPUT);
        digitalWrite(PIN_3V3_EN, HIGH);
#endif
#if PIN_TFT_LEDA_CTL != -1
        pinMode(PIN_TFT_LEDA_CTL, OUTPUT);
#ifdef PIN_TFT_LEDA_CTL_ACTIVE
        digitalWrite(PIN_TFT_LEDA_CTL, PIN_TFT_LEDA_CTL_ACTIVE);
#else
        digitalWrite(PIN_TFT_LEDA_CTL, HIGH);
#endif
#endif
        if (_display != NULL) {
          _display->turnOn();
        }
        the_mesh->savePrefs();
        showAlert(_node_prefs->getGpsPrefs()->isGpsEnabled() ? "GPS: Enabled" : "GPS: Disabled", 800);
        _next_refresh = 0;
        break;
      }
    }
  }
}

void UITask::triggerGPS() {
  LocationProvider* location = _sensors != NULL ? _sensors->getLocationProvider() : NULL;
  if (location != NULL && !(location->hasHardwareEnableState() && !location->isHardwareEnabled())
      && location->startOnce()) {
    notify(UIEventType::ack);
  }
  _next_refresh = 0;
}

