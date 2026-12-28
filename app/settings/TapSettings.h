#pragma once

#include <stdint.h>

class NodePrefs;
class BaseChatMesh;

enum KeepDisplayOn : uint8_t {
  KEEP_DISPLAY_USB = 0,
  KEEP_DISPLAY_BLE = 1,
  KEEP_DISPLAY_USB_BLE = 2,
  KEEP_DISPLAY_NEVER = 3
};

enum PreviewMessages : uint8_t {
  PREVIEW_ALWAYS = 0,
  PREVIEW_NOT_CONNECTED = 1,
  PREVIEW_NEVER = 2
};

// TAP prefs: read, save, and evaluate display settings.
class TapSettings {
  NodePrefs* _prefs;
  BaseChatMesh* _mesh;

  void save();

public:
  TapSettings() : _prefs(nullptr), _mesh(nullptr) {}
  void begin(NodePrefs* prefs, BaseChatMesh* mesh);

  uint32_t autoOffDelay() const;
  bool setAutoOffDelay(uint32_t seconds);
  // Empty, non-digit, or over 86400 returns false and does not save.
  bool setAutoOffDelayText(const char* text, const char** error);

  KeepDisplayOn keepDisplayOn() const;
  void setKeepDisplayOn(KeepDisplayOn mode);
  bool checkKeepDisplayAwake(bool usb_powered, bool phone_connected) const;

  PreviewMessages previewMessages() const;
  void setPreviewMessages(PreviewMessages mode);
  bool checkShowPreview(bool phone_connected) const;

  bool showClock() const;
  void toggleShowClock();
};
