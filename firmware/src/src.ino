// If USE_SERIAL_INPUT is defined, EmonESP will check the serial port for
// input. Only enable this if there is input expected on the serial port;
// otherwise it seems to read garbage data.
//#define USE_SERIAL_INPUT

#include "datastore.h"
#include "debug.h"
#include "eem_wifi.h"
#include "meter.h"
#include "upload.h"
#include "web_server.h"

#include <esp_sntp.h>
#include <esp_task_wdt.h>
#include <FS.h>
#include <nvs_flash.h>
#include <Preferences.h>
#include <Update.h>

unsigned long systemRestartTime = 0;


//--------------------------------------------------------------------- time ---

static time_t last_sntp_update = 0;

void sntp_update_received (struct timeval *t)
{
  last_sntp_update = time (0);
  DBUGF ("Time Sync Notification %lu", last_sntp_update);
}

//----------------------------------------------------------------- firmware ---

esp_err_t update_firmware (httpd_req_t *request) {
  char qs [100];
  char filename [100];

  httpd_req_get_url_query_str (request, qs, sizeof (qs));
  httpd_query_key_value (qs, "filename", filename, sizeof (filename));

  int cmd = (strstr (filename, "spiffs") > 0) ? U_SPIFFS : U_FLASH;

  if (!Update.begin (UPDATE_SIZE_UNKNOWN, cmd)) {
    httpd_resp_send_err (request, HTTPD_500_INTERNAL_SERVER_ERROR,
                         Update.errorString ()); }

  /* For receiving data */
  uint8_t buf[8192];
  int received;

  /* Content length of the request gives
   * the size of the file being uploaded */
  int remaining = request->content_len;

  // DBUGF ("remaining: %d", remaining);

  while (remaining > 0) {
    int consume = remaining < sizeof (buf) ? remaining : sizeof (buf);
    /* Receive the file part by part into a buffer */
    if ((received = httpd_req_recv (request, (char *)buf, consume)) <= 0) {
      if (received == HTTPD_SOCK_ERR_TIMEOUT) {
        /* Retry if timeout occurred */
        continue; }

      /* In case of unrecoverable error, abort */
      Update.abort ();
      httpd_resp_send_err (request, HTTPD_500_INTERNAL_SERVER_ERROR,
                           "Failed to receive file");
      return ESP_FAIL; }

    // DBUGF ("received: %d, first %x %x %x %x", received, buf[0], buf [1], buf[2], buf[3]);

    int written;

    /* Write buffer content to file on storage */
    if (   received > 0
           && (received != (written = Update.write (buf, received)))) {
      /* Couldn't write everything to file!
       * Storage may be full? */
      DBUGF ("written: %d", written);
      DBUGF ("error '%s'", Update.errorString ());
      Update.abort ();
      httpd_resp_send_err (request, HTTPD_500_INTERNAL_SERVER_ERROR,
                           "Failed to write file");
      return ESP_FAIL; }

    /* Keep track of remaining size of
     * the file left to be uploaded */
    remaining -= received;
    DBUG (".");
  }
  DBUG ("\n");

  if (Update.end (true)) {
    bool shouldRestart = ! Update.hasError ();
    httpd_resp_set_hdr (request, "Refresh", "20");
    httpd_resp_set_hdr (request, "Location", "/");
    httpd_text_response (request, "reboot in 20 seconds");

    if (shouldRestart) {
      systemRestartTime = millis() + 1000; }}

  else {
    httpd_resp_send_err (request, HTTPD_500_INTERNAL_SERVER_ERROR,
                         "Update.end() failed");
    return ESP_FAIL; }

  return ESP_OK;
}

//-----------------------------------------------------------------------------

esp_err_t get_status (httpd_req_t *request) {
  char response [2000];
  response [0] = 0;

  char *c = response;

  c += sprintf (c, R"-({)-");

  c += sprintf (c, R"-("firmware": ")-" __DATE__ " "  __TIME__ R"-(",)-");

  c += sprintf (c, R"-("millis": %d,)-", millis ());

  c += sprintf (c, R"-("sntp": {)-");
  c += sprintf (c, R"-("sizeof (time_t)": %d,)-", sizeof (time_t));
  c += sprintf (c, R"-("unsigned (time_t)": "%s",)-", ((time_t)0 - 1 > 0) ? "yes" : "no");
  c += sprintf (c, R"-("now" : %u,)-", time (0));
  c += sprintf (c, R"-("last sntp update" : %u,)-", last_sntp_update);

  const char *status;
  switch (sntp_get_sync_status ()) {
  case SNTP_SYNC_STATUS_RESET: status = "reset"; break;
  case SNTP_SYNC_STATUS_COMPLETED: status = "completed"; break;
  case SNTP_SYNC_STATUS_IN_PROGRESS: status = "inprogress"; break; }
  c += sprintf (c, R"-("sntp sync status" : "%s" })-", status);

  c += sprintf (c, R"-(})-");

  httpd_json_response (request, response);

  return ESP_OK;
}

esp_err_t handle_restart (httpd_req_t *request)  {
  web_server::requestPreProcess (request);

  httpd_text_response (request, "1");

  systemRestartTime = millis() + 1000;

  return ESP_OK;
}

esp_err_t handle_reset (httpd_req_t *request) {
  web_server::requestPreProcess (request);

  nvs_flash_erase ();
  nvs_flash_init ();

  WiFi.disconnect (false, true);

  httpd_text_response (request, "1");

  systemRestartTime = millis() + 1000;

  return ESP_OK;
}

//------------------------------------------------------------------- system ---

void setup() {

  Serial.begin (115200);
#ifdef DEBUG_SERIAL1
  Serial1.begin (115200);
#endif
  delay(200);

  randomSeed (analogRead (0));

  //--------------------------------------------------------- wifi ---
  sntp_servermode_dhcp (1);  // will get NTP server from DHCP
  sntp_set_time_sync_notification_cb (sntp_update_received);
  wifi::setup ();

  //--------------------------------------------------------- sntp ---
  esp_sntp_init ();
  esp_sntp_setservername (1, "pool.ntp.org");

  //--------------------------------------------------- web server ---
  web_server::setup ();
  delay(200);

  //---------------------------------------------- energy metering ---
  meter::setup ();
  datastore::setup ();
  upload::setup ();

  //----------------------------------------------- httpd handlers ---

  web_server::register_get_handler ("/get-status", get_status);
  web_server::register_get_handler ("/reset", handle_reset);
  web_server::register_get_handler ("/restart", handle_restart);

  web_server::register_post_handler ("/firmware/update", update_firmware);

  wifi::register_httpd_handlers ();
  meter::register_httpd_handlers ();
  datastore::register_httpd_handlers ();
  upload::register_httpd_handlers ();

  // must come after all the other handlers are registered
  web_server::register_httpd_handlers ();

  DBUGLN("System started");
}


void loop() {
  uint64_t now = time (0);

  // Do we need to restart the system?
  if (systemRestartTime > 0 && millis() > systemRestartTime) {
    systemRestartTime = 0;
    wifi::disconnect ();
    esp_restart (); }

  wifi::loop ();
  web_server::loop ();

  // proceed beyond this point only when we have a time
  if (last_sntp_update == 0) {
    return; }

  meter::loop (now);
  datastore::loop (now);
  upload::loop (now);
}
