#ifndef _EEM_WIFI_H
#define _EEM_WIFI_H

#include "web_server.h"

#include <Arduino.h>
#include <ESPmDNS.h>              // Resolve URL for update server etc.
#include <WiFi.h>

namespace wifi {

// Network state
extern String ipaddress;

// mDNS hostname
extern const char *esp_hostname;

void setup ();
void register_httpd_handlers ();
void loop ();

void scan ();
void restart ();
void disconnect ();

void turn_off_ap ();
void turn_on_ap ();
bool client_connected ();

inline bool is_client_configured () { return (WiFi.SSID() != ""); }

// Wifi mode
inline bool mode_is_sta () {
  return (WIFI_STA == (WiFi.getMode() & WIFI_STA));
}

inline bool mode_is_sta_only () {
  return (WIFI_STA == WiFi.getMode());
}

inline bool mode_is_ap () {
  return (WIFI_AP == (WiFi.getMode() & WIFI_AP));
}

// Performing a scan enables STA so we end up in AP+STA mode
// so treat AP+STA with no ssid set as AP only

inline bool mode_is_ap_only () {
  return (   (WIFI_AP == WiFi.getMode ())
          || (   WIFI_AP_STA == WiFi.getMode ()
              && ! is_client_configured ()));
}

} // namespace
#endif // _WIFI_H
