#include "config.h"
#include "debug.h"
#include "eem_wifi.h"
#include "web_server.h"

#include <esp_sntp.h>
#include <nvs_flash.h>
#include <Preferences.h>

namespace wifi {

#ifndef WIFI_BUTTON
#define WIFI_BUTTON 3
#endif

#ifndef WIFI_BUTTON_AP_TIMEOUT
#define WIFI_BUTTON_AP_TIMEOUT              (5 * 1000)
#endif

#ifndef WIFI_BUTTON_FACTORY_RESET_TIMEOUT
#define WIFI_BUTTON_FACTORY_RESET_TIMEOUT   (10 * 1000)
#endif

#ifndef WIFI_CLIENT_DISCONNECT_RETRY
#define WIFI_CLIENT_DISCONNECT_RETRY         (10 * 1000)
#endif

#ifndef WIFI_CLIENT_RETRY_TIMEOUT
#define WIFI_CLIENT_RETRY_TIMEOUT           (5 * 60 * 1000) //5 min
#endif

unsigned long restartTime = 0;



// Access Point SSID, password & IP address. SSID will be softAP_ssid + chipID to make SSID unique
const char *softAP_ssid = "eem";
const char *softAP_password = "";
IPAddress apIP (192, 168, 4, 1);
IPAddress netMsk (255, 255, 255, 0);
int apClients = 0;

//set this to false if you do not want the ESP to go into SoftAP mode
//when the connection to the previously configured main AP is lost.
//By default it will try to reconnect 3 times within 30 seconds after
//the connection to wifi is lost, turn on the soft AP, and then
//try to reconnect to the main AP every 5 min.
bool startAPonWifiDisconnect = true;

const char *esp_hostname = "eem";

// Wifi Network Strings
String connected_network = "";
String status_string = "";
String ipaddress = "";

int client_disconnects = 0;
bool client_retry = false;
unsigned long client_retry_time = 0;

String st, rssi;

int wifiButtonState = HIGH;
unsigned long wifiButtonTimeOut = millis ();
bool apMessage = false;


// -------------------------------------------------------------------
// Start Access Point
// Access point is used for wifi network selection
// -------------------------------------------------------------------
void startAP () {
  DBUGS.println ("Starting AP");

  disconnect ();

  scan ();
  delay (100);
  WiFi.enableAP (true);
  delay (100);
  WiFi.softAPConfig (apIP, apIP, netMsk);

  // Create Unique SSID e.g "eem_XXXXXX"
  String softAP_ssid_ID =
    String (softAP_ssid) + "_" + String ( (uint32_t)ESP.getEfuseMac ());

  // Pick a random channel out of 1, 6 or 11
  int channel = (random (3) * 5) + 1;
  WiFi.softAP (softAP_ssid_ID.c_str (), softAP_password, channel);
  delay (200); // Without delay the IP address is sometimes blank

  IPAddress myIP = WiFi.softAPIP ();
  char tmpStr[40];
  sprintf (tmpStr, "%d.%d.%d.%d", myIP[0], myIP[1], myIP[2], myIP[3]);
  DBUGS.print ("AP IP Address: ");
  DBUGS.println (tmpStr);
  ipaddress = tmpStr;

  apClients = 0;
}

static void start ()
{
  Preferences preferences;
  preferences.begin ("wifi", false);
  String s_ssid = preferences.getString ("ssid");
  String s_pass = preferences.getString ("pass");
  const char *ssid = s_ssid.c_str ();
  const char *pass = s_pass.c_str ();
  preferences.end ();

  DBUGF ("ssid = '%s' pass = '%s'",  ssid, pass);

  if (ssid == 0 || ssid[0] == 0)  {
    DBUGF ("Starting AP");
    // If no network configured start up access point
    startAP (); }

  else  {
    DBUGF ("Connecting to SSID: %s", ssid);

    WiFi.enableSTA (true);
    delay (100);
    WiFi.begin (ssid, pass);
    WiFi.waitForConnectResult (); //yields until wifi connects or not
    WiFi.setHostname (esp_hostname);

    delay (50); }
}


void WiFiEvent (WiFiEvent_t event)
{
  switch (event) {
    case SYSTEM_EVENT_WIFI_READY:
      DBUGS.println ("WiFi interface ready");
      break;
    case SYSTEM_EVENT_SCAN_DONE:
      DBUGS.println ("Completed scan for access points");
      break;
    case SYSTEM_EVENT_STA_START:
      DBUGS.println ("WiFi client started");
      break;
    case SYSTEM_EVENT_STA_STOP:
      DBUGS.println ("WiFi clients stopped");
      break;
    case SYSTEM_EVENT_STA_CONNECTED:
      DBUGS.print ("Connected");
      client_disconnects = 0;
      break;
    case SYSTEM_EVENT_STA_DISCONNECTED:
      DBUGS.println ("Disconnected from WiFi access point");
      break;
    case SYSTEM_EVENT_STA_AUTHMODE_CHANGE:
      DBUGS.println ("Authentication mode of access point has changed");
      break;
    case SYSTEM_EVENT_STA_GOT_IP: {
        IPAddress myAddress = WiFi.localIP ();
        char tmpStr[40];
        sprintf (tmpStr, "%d.%d.%d.%d", myAddress[0], myAddress[1], myAddress[2], myAddress[3]);
        ipaddress = tmpStr;
        DBUGS.print ("eem IP: ");
        DBUGS.println (tmpStr);

        // Copy the connected network and ipaddress to global strings for use in status request
        //ERIC        connected_network = esid;

        // Clear any error state
        client_disconnects = 0;
        client_retry = false;
      }
      break;
    case SYSTEM_EVENT_STA_LOST_IP:
      DBUGS.println ("Lost IP address and IP address is reset to 0");
      break;
    case SYSTEM_EVENT_STA_WPS_ER_SUCCESS:
      DBUGS.println ("WiFi Protected Setup (WPS): succeeded in enrollee mode");
      break;
    case SYSTEM_EVENT_STA_WPS_ER_FAILED:
      DBUGS.println ("WiFi Protected Setup (WPS): failed in enrollee mode");
      break;
    case SYSTEM_EVENT_STA_WPS_ER_TIMEOUT:
      DBUGS.println ("WiFi Protected Setup (WPS): timeout in enrollee mode");
      break;
    case SYSTEM_EVENT_STA_WPS_ER_PIN:
      DBUGS.println ("WiFi Protected Setup (WPS): pin code in enrollee mode");
      break;
    case SYSTEM_EVENT_AP_START:
      DBUGS.println ("WiFi access point started");
      break;
    case SYSTEM_EVENT_AP_STOP:
      DBUGS.println ("WiFi access point stopped");
      break;
    case SYSTEM_EVENT_AP_STACONNECTED:
      DBUGS.println ("Client connected");
      apClients++;
      break;
    case SYSTEM_EVENT_AP_STADISCONNECTED:
      DBUGS.println ("Client disconnected");
      apClients--;
      break;
    case SYSTEM_EVENT_AP_STAIPASSIGNED:
      DBUGS.println ("Assigned IP address to client");
      break;
    case SYSTEM_EVENT_AP_PROBEREQRECVED:
      DBUGS.println ("Received probe request");
      break;
    default:
      break; }
}


void scan () {
  int n = WiFi.scanNetworks ();
  DBUGS.print (n);
  DBUGS.println (" networks found");
  st = "";
  rssi = "";
  for (int i = 0; i < n; ++i) {
    st += "\"" + WiFi.SSID (i) + "\"";
    rssi += "\"" + String (WiFi.RSSI (i)) + "\"";
    if (i < n - 1) {
      st += ","; }
    if (i < n - 1) {
      rssi += ","; }}
}

void restart () {
  DBUGS.println ("WiFi restart called");
  disconnect ();
  delay (50);
  start ();
}

void disconnect () {
  if (mode_is_sta ()) {
    DBUGS.println ("WiFi disconnect called");
    WiFi.persistent (false);
    delay (50);
    WiFi.disconnect ();   }
}

void turn_off_ap () {
  if (mode_is_ap ())  {
    DBUGS.println ("WiFi turn off AP called");
    WiFi.softAPdisconnect (); }
}

void turn_on_ap () {
  DBUGF ("WiFi turn on AP called %d", WiFi.getMode ());
  if (!mode_is_ap ()) {
    startAP ();   }
}

bool client_connected ()
{
  return WiFi.isConnected () && (WIFI_STA == (WiFi.getMode () & WIFI_STA));
}



esp_err_t set_config_request (httpd_req_t *request) {
  web_server::requestPreProcess (request);

  char qs [100];
  char ssid [100];
  char pass [100];

  httpd_req_get_url_query_str (request, qs, sizeof (qs));
  httpd_query_key_value (qs, "ssid", ssid, sizeof (ssid));
  httpd_query_key_value (qs, "pass", pass, sizeof (pass));

  if (*ssid) {
    Preferences preferences;
    preferences.begin ("wifi", false);
    preferences.putString ("ssid", ssid);
    preferences.putString ("pass", pass);
    preferences.end ();

    httpd_text_response (request, "saved");
    restartTime = millis() + 2000; }

  else {
    httpd_text_response (request, "missing ssid"); }

  return ESP_OK;
}

void setup () {
  WiFi.onEvent (WiFiEvent);

  start ();

  if (MDNS.begin (esp_hostname)) {
    MDNS.addService ("http", "tcp", 80); }
}

void register_httpd_handlers () {
  web_server::register_get_handler ("/wifi/set-config", set_config_request);
}

void loop ()
{
  if (restartTime > 0 && millis() > restartTime) {
    restartTime = 0;
    restart(); }

  bool isClientOnly = mode_is_sta_only ();
  bool isApOnly = mode_is_ap_only ();

  // Pressing the boot button for 5 seconds will turn on AP mode, 10 seconds will factory reset
  int button = digitalRead (WIFI_BUTTON);

  if (wifiButtonState != button) {
    wifiButtonState = button;
    if (LOW == button) {
      DBUGS.println ("Button pressed");
      wifiButtonTimeOut = millis ();
      apMessage = false; }
    else {
      DBUGS.println ("Button released");
      if (millis () > wifiButtonTimeOut + WIFI_BUTTON_AP_TIMEOUT) {
        turn_on_ap (); }}}

  if (   LOW == wifiButtonState
      && millis () > wifiButtonTimeOut + WIFI_BUTTON_FACTORY_RESET_TIMEOUT) {
    DBUGS.println ("Factory reset");
    delay (1000);

    nvs_flash_erase ();
    nvs_flash_init ();

    WiFi.disconnect (false, true);
    delay (50);
    esp_restart ();   }

  else if (false == apMessage && LOW == wifiButtonState && millis () > wifiButtonTimeOut + WIFI_BUTTON_AP_TIMEOUT) {
    DBUGS.println ("Access point");
    apMessage = true;  }

  // Manage state while connecting

  if (startAPonWifiDisconnect) {
    while (mode_is_sta_only () && !mode_is_ap_only () && !WiFi.isConnected ()) {
      client_disconnects++; //set to 0 when connection to AP is made

      // If we have failed to connect 3 times, turn on the AP
      if (client_disconnects > 2) {
        DBUGS.println ("Start AP if WiFi can not reconnect to AP");
        startAP ();
        client_retry = true;
        client_retry_time = millis () + WIFI_CLIENT_RETRY_TIMEOUT;
        client_disconnects = 0; }
      else {
        // wait 10 seconds and retry
        delay (WIFI_CLIENT_DISCONNECT_RETRY);
        restart (); }
    }}

  // Remain in AP mode if no one is connected for 5 Minutes before resetting
  if (isApOnly && 0 == apClients && client_retry && millis () > client_retry_time) {
    DBUGS.println ("Try to connect to client again - resetting");
    delay (50);
    turn_off_ap ();
    delay (50);
    restart (); }
}

} // namespace
