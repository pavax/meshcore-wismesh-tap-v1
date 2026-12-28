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

  KeepDisplayOn keepDisplayOn() const;
  void setNextKeepDisplayOnOption();
  bool checkKeepDisplayAwake(bool usb_powered, bool phone_connected) const;

  bool previewMessages() const;
  void togglePreviewMessages();

  bool showClock() const;
  void toggleShowClock();
};
