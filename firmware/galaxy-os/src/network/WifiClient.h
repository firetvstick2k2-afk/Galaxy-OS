#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include "WifiScanner.h"
#include <WebServer.h>
#include <Preferences.h>
#include "../weather/WeatherService.h"

class NetworkWorkerCoordinator;

class TcpRemoteService;
class WebReceiver;
namespace CwTrainer { class Service; }

class WifiClient {
public:
  enum class Mode : uint8_t { OFF = 0, AP_ONLY = 1, AP_CONNECT = 2, CONNECT = 3, SYNC_ONLY = 4 };

  enum class UiConnection : uint8_t { Idle, Connecting, Connected, Setup, NoProfile, Failed };
  void begin();
  // Boot applies only an explicitly saved non-OFF mode, once the splash has
  // been dismissed; do not change the default on-demand networking policy.
  void startSavedModeAfterSplash();
  UiConnection uiConnection() const;
  bool mdnsActive() const { return mdnsStarted_; }
  static const char* localHostName() { return "galaxy-os.local"; }
  bool ensureStarted();
  void suspend();
  void suspendAndWait();
  bool isOff() const { return !started_ || mode_ == Mode::OFF; }
  bool setMode(Mode mode);
  bool tcpRemoteEnabled() const { return tcpRemoteEnabled_; }
  bool setTcpRemoteEnabled(bool enabled);
  Mode mode() const { return mode_; }
  bool dataServicesAllowed() const { return started_ && (mode_ == Mode::AP_CONNECT || mode_ == Mode::CONNECT); }
  String networkName() const;
  String ipAddress() const;
  void setWeatherService(WeatherService* service);
  void setCwTrainer(CwTrainer::Service* trainer){cwTrainer_=trainer;}
  bool cwTrainerNetworkAvailable() const {return started_&&mode_!=Mode::OFF&&mode_!=Mode::SYNC_ONLY&&serverStarted_&&!modeChangePending_&&!suspendPending_&&(connected()||apActive_);}
  void setNetworkWorkerCoordinator(NetworkWorkerCoordinator* coordinator);
  void setTcpRemoteService(TcpRemoteService* service);
  void setWebReceiver(WebReceiver* receiver){webReceiver_=receiver;}
  void update(bool timeSynchronized = false);
  bool connected() const;
  bool setupAccessPointActive() const { return apActive_; }
  bool syncOnlyStartPending() const { return syncOnlyStartPending_; }
  bool modeTransitionPending() const { return modeChangePending_; }
  bool networkWorkerStartsAllowed() const { return !modeChangePending_ && !suspendPending_; }

private:
  static constexpr uint8_t NETWORK_COUNT = 3;
  static constexpr uint32_t TOTAL_CONNECT_TIMEOUT_MS = 30000;
  static constexpr uint32_t ATTEMPT_TIMEOUT_MS = 5000;
  static constexpr uint32_t RESCAN_DELAY_MS = 1000;
  static constexpr uint32_t RECONNECT_DELAY_MS = 10000;
  static constexpr uint32_t SYNC_TIME_TIMEOUT_MS = 5000;
  WebServer server_{80};
  Preferences preferences_;
  WifiScanner scanner_;
  char ssid_[NETWORK_COUNT][33] = {};
  char password_[NETWORK_COUNT][65] = {};
  WeatherService* weatherService_ = nullptr;
  CwTrainer::Service* cwTrainer_ = nullptr;
  TcpRemoteService* tcpRemoteService_ = nullptr;
  WebReceiver* webReceiver_=nullptr;
  struct Login {char user[33]={};char password[65]={};} login_;
  uint8_t activeNetwork_ = 0;
  wl_status_t lastStatus_ = WL_IDLE_STATUS;
  uint32_t lastLogMs_ = 0;
  uint32_t lastAttemptMs_ = 0;
  uint32_t connectCycleStartedMs_ = 0;
  bool connectCycleActive_ = false;
  bool attemptInProgress_ = false;
  bool wifiScanHidden_ = false;
  uint8_t hiddenProbeIndex_ = 0;
  bool hiddenProbeCompleted_ = false;
  bool tcpRemoteEnabled_ = false;
  uint32_t syncOnlyStartedMs_ = 0;
  uint32_t syncOnlyConnectedAtMs_ = 0;
  uint32_t mdnsRetryMs_ = 0;
  bool preferencesReady_ = false;
  bool serverStarted_ = false;
  bool routesRegistered_ = false;
  bool mdnsStarted_ = false;
  NetworkWorkerCoordinator* networkWorkers_ = nullptr;
  bool apActive_ = false;
  bool started_ = false;
  bool bootSavedModePending_ = false;
  bool syncOnlyStartPending_ = false;
  bool modeChangePending_ = false;
  bool suspendPending_ = false;
  Mode requestedMode_ = Mode::AP_CONNECT;
  Mode mode_ = Mode::AP_CONNECT;

  bool stationEnabled() const;
  bool accessPointEnabled() const;
  void applyMode();
  void finishSuspend();
  void updateMdns();
  void stopMdns();

  void loadNetworks();
  bool saveNetworks();
  void connectNextNetwork();
  void startNetworkScan();
  void tryNextScannedNetwork();
  void startWebServer();
  void handleRoot();
  bool webGuard(bool write=false);
  void handleConfig();
  void handleConfigSave();
  void handleDisplayConfigSave();
  void handlePatchSave();
  void handleSplashPreview();
  void handleWebCommand(uint8_t kind);
  void handleWebTuneStatus();
  void handleWebRds();
  void handleWebMemories();
  void handleMemoryData();
  void handleMemorySave();
  void handleFtxLogs(bool download);
  void handleWebSweep(bool fm,bool start);
  void handleWebSection(const char* path);
  void handleSave();
  void handleStatus();
  void handleWeatherSave();
  static String htmlEscape(const String& value);
};
