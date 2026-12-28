#pragma once

#include <MeshCore.h>
#include <helpers/ui/DisplayDriver.h>
#include <helpers/ui/UIScreen.h>
#include "TapUIScreen.h"
#include <helpers/SensorManager.h>
#include <helpers/BaseChatMesh.h>
#include <helpers/MultiSerialInterface.h>
#include <Arduino.h>

#ifndef LED_STATE_ON
  #define LED_STATE_ON 1
#endif


#include <helpers/ui/AbstractUITask.h>
#include <helpers/CompanionNodePrefs.h>
  #include "ChatStore.h"
  #include "TapSettings.h"

#ifdef UI_NO_DISCOVER_SCREEN
  #error "UI_NO_DISCOVER_SCREEN is obsolete - use -D UI_DISCOVER_SCREEN=0 instead"
#endif


// Title strip + page-dot row (logical 128×64). TAP tightens the empty lower
// half of the old 12-row bar so dots sit closer under name/icons.
  #ifndef UI_TITLE_H
    #define UI_TITLE_H  9
  #endif
  #ifndef UI_DOTS_Y
    #define UI_DOTS_Y   10
  #endif

  #ifdef UI_RECENT_LIST_SIZE
    #define DISCOVERED_NODES_TABLE_SIZE UI_RECENT_LIST_SIZE
  #else
    #define DISCOVERED_NODES_TABLE_SIZE 4
  #endif

struct DiscoveredNode {
  float snr_in;
  float snr_out;
  uint8_t pubkey_prefix[9];
  uint8_t type;
  char name[32];
};

class UITask : public AbstractUITask {
  DisplayDriver* _display;
  SensorManager* _sensors;
  BaseChatMesh* the_mesh;
  uint32_t _ble_pin;
  unsigned long _next_refresh, _auto_off;
  NodePrefs* _node_prefs;
  TapSettings _settings;
  char _alert[80];
  unsigned long _alert_expiry;
  int _msgcount;
  unsigned long ui_started_at, next_batt_chck;
  unsigned long next_backlight_btn_check = 0;
  unsigned long _backlight_off = 0;


  TapUIScreen* splash;
  TapUIScreen* home;
  TapUIScreen* msg_preview;
  TapUIScreen* name_edit;
  TapUIScreen* chats_list;
  TapUIScreen* chat_thread;
  TapUIScreen* chat_compose;
  TapUIScreen* display_settings;
  TapUIScreen* number_input;
  TapUIScreen* option_input;
  uint8_t _option_input_kind;
  ChatStore _chat;
  bool _resume_compose = false;  // the message screen covers an unsent text
  TapUIScreen* curr;

  bool isDisplayOff() const { return _display != NULL && !_display->isOn(); }
  void openMsgPreview();
  void userLedHandler();

  // Button action handlers
  char checkDisplayOn(char c);
  char handleLongPress(char c);
  char handleDoubleClick(char c);
  char handleTripleClick(char c);

  void setCurrScreen(TapUIScreen* c);

public:

  UITask(mesh::MainBoard* board, DisplayDriver* display = NULL) : AbstractUITask(board), _display(display), _sensors(NULL) {
    next_batt_chck = _next_refresh = 0;
    ui_started_at = 0;
    curr = NULL;
    name_edit = NULL;
    chats_list = NULL;
    chat_thread = NULL;
    chat_compose = NULL;
    display_settings = NULL;
    number_input = NULL;
    option_input = NULL;
    _option_input_kind = 0;
  }
  void begin(DisplayDriver* display, SensorManager* sensors, NodePrefs* node_prefs, MultiSerialInterface* serial,
             BaseChatMesh* mesh, uint32_t ble_pin, const char* ver, const char* build_date);

  void gotoHomeScreen() { setCurrScreen(home); }
  bool resumeCompose();
  void openNameEditor();
  void openChatsList();
  void openChatThread(uint8_t kind, const uint8_t* pubkey8, uint8_t channel_idx, const char* name);
  void openChatCompose();
  void openChatThreadFromCompose();
  void openDisplaySettings();
  void openAutoOffEditor();
  void acceptNumberInput(const char* text);
  void cancelNumberInput();
  void openKeepDisplayOnPicker();
  void openPreviewMessagesPicker();
  void acceptOptionInput(uint8_t index);
  void cancelOptionInput();
  void refreshAutoOff();
  bool usesNativePixels() const;
  bool sendChatText(const char* text);
  ChatStore& chatStore() { return _chat; }
  NodePrefs* getNodePrefs() const { return _node_prefs; }
  TapSettings& settings() { return _settings; }
  void showAlert(const char* text, int duration_millis);
  int  getMsgCount() const { return _msgcount; }
  bool hasDisplay() const { return _display != NULL; }
  bool isButtonPressed() const;

  BaseChatMesh* getMesh() const { return the_mesh; }
  uint32_t getBLEPin() const  { return _ble_pin; }

  bool getGPSState();
  void toggleGPS();
  void triggerGPS();

  // MeshEventListener
  void onMessageRecv(mesh::Packet *pkt, const ContactInfo &from, uint8_t txt_type, uint32_t sender_timestamp, const char* text) override;
  void onChannelMessageRecv(mesh::Packet *pkt, ChannelDetails& channel_details, const char* text) override;
  void onQueueSizeChanged(int offline_queue_size) override;
  void onDiscoveredContact(ContactInfo &contact, bool is_new, uint8_t path_len, const uint8_t* path) override;
  void onControlDataRecv(const mesh::Packet* pkt) override;

  // from AbstractUITask
  void notify(UIEventType t = UIEventType::none) override;
  void loop() override;

  void shutdown(bool restart = false);
};
