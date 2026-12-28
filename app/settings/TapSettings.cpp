#include "TapSettings.h"
#include <helpers/CompanionNodePrefs.h>
#include <helpers/BaseChatMesh.h>
#include <helpers/KeyValueStore.h>
#include <string.h>

static const char* KEY_KEEP_ON = "tap_keep_on";
static const char* KEY_PREVIEW = "tap_msg_prev";
static const uint32_t AUTO_OFF_MAX_S = 86400;

static bool customGet(NodePrefs* prefs, const char* key, char* value, size_t value_sz) {
  if (!prefs || !value || value_sz < 2) return false;
  KeyValueStore* custom = prefs->getCustom();
  if (!custom) return false;
  // MeshCore writes value[max_len] = 0, so keep one spare byte.
  if (!custom->getByKey(key, value, value_sz - 1)) return false;
  return value[0] != 0;
}

static bool customSet(NodePrefs* prefs, const char* key, const char* value) {
  if (!prefs || !key || !value) return false;
  KeyValueStore* custom = prefs->getCustom();
  return custom && custom->setByKey(key, value);
}

static const char* keepDisplayValue(KeepDisplayOn mode) {
  switch (mode) {
    case KEEP_DISPLAY_BLE: return "ble";
    case KEEP_DISPLAY_USB_BLE: return "usb+ble";
    case KEEP_DISPLAY_NEVER: return "never";
    default: return "usb";
  }
}

void TapSettings::begin(NodePrefs* prefs, BaseChatMesh* mesh) {
  _prefs = prefs;
  _mesh = mesh;
}

void TapSettings::save() {
  if (_mesh) _mesh->savePrefs();
}

uint32_t TapSettings::autoOffDelay() const {
  return _prefs ? _prefs->ui_auto_off_delay : 0;
}

bool TapSettings::setAutoOffDelay(uint32_t seconds) {
  if (!_prefs || seconds > AUTO_OFF_MAX_S) return false;
  _prefs->ui_auto_off_delay = seconds;
  save();
  return true;
}

KeepDisplayOn TapSettings::keepDisplayOn() const {
  char buf[16];
  if (!customGet(_prefs, KEY_KEEP_ON, buf, sizeof(buf))) return KEEP_DISPLAY_USB;
  if (strcmp(buf, "ble") == 0) return KEEP_DISPLAY_BLE;
  if (strcmp(buf, "usb+ble") == 0) return KEEP_DISPLAY_USB_BLE;
  if (strcmp(buf, "never") == 0) return KEEP_DISPLAY_NEVER;
  return KEEP_DISPLAY_USB;
}

void TapSettings::setNextKeepDisplayOnOption() {
  if (!_prefs) return;
  KeepDisplayOn next = (KeepDisplayOn)((keepDisplayOn() + 1) % 4);
  customSet(_prefs, KEY_KEEP_ON, keepDisplayValue(next));
  save();
}

bool TapSettings::checkKeepDisplayAwake(bool usb_powered, bool phone_connected) const {
  switch (keepDisplayOn()) {
    case KEEP_DISPLAY_BLE: return phone_connected;
    case KEEP_DISPLAY_USB_BLE: return usb_powered || phone_connected;
    case KEEP_DISPLAY_NEVER: return false;
    default: return usb_powered;
  }
}

bool TapSettings::previewMessages() const {
  char buf[8];
  if (!customGet(_prefs, KEY_PREVIEW, buf, sizeof(buf))) return true;
  return strcmp(buf, "0") != 0;
}

void TapSettings::togglePreviewMessages() {
  if (!_prefs) return;
  customSet(_prefs, KEY_PREVIEW, previewMessages() ? "0" : "1");
  save();
}

bool TapSettings::showClock() const {
  return _prefs && _prefs->ui_show_clock;
}

void TapSettings::toggleShowClock() {
  if (!_prefs) return;
  _prefs->ui_show_clock = _prefs->ui_show_clock ? 0 : 1;
  save();
}
