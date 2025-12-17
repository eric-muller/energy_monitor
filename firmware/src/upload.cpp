#include "debug.h"
#include "datastore.h"
#include "web_server.h"
#include "upload.h"

#include <Preferences.h>
#include <esp_http_client.h>

namespace upload {

String base_url = "";
int upload_interval;
int last_upload_tick;

  // we want to behave just like
  // curl -v -H "Content-Type: application/octet-stream" --data-binary @functions.sh  http://efele.net/test/upload2.php?file=foo2
  // makes a POST request

int upload_data (time_t start, time_t end) {
  char url [1000];
  sprintf (url, "%s?file=%d-%d.dat", base_url.c_str (), start, end);

  esp_http_client_config_t config = {
    .url = url,
    .method = HTTP_METHOD_POST,
    .buffer_size = 4096,
    .buffer_size_tx = 4096  };

  esp_http_client_handle_t client = esp_http_client_init (&config);
  if (client == NULL) {
    DBUGF ("Cannot get http_client for upload");
    return -1; }

  esp_http_client_set_header (client,
                              "Content-Type",
                              "application/octet-stream");

  int tx_content_length = datastore::extract (start, end, 0);
  int tx_sent = 0;

  if (ESP_OK != esp_http_client_open (client, tx_content_length)) {
    int e = esp_http_client_get_errno (client);
    DBUGF ("Cannot open http_client for upload, %d", e);
    return e; }

  datastore::extract (start, end,
                      [&client, &tx_sent] (const void *data, size_t size) -> int {
                        const char *d = (const char *) data;
                        tx_sent += size;
                        int written = esp_http_client_write (client, d, size);
                        if (written != size) {
                          int e = esp_http_client_get_errno (client);
                          DBUGF ("Write failed for upload: %d instead of %d, errno=%d", written, size, e);
                          return e; }

                        DBUG (".");
                        return 0; });

  DBUGF ("\nUPLOAD: sent %d of %d", tx_sent, tx_content_length);

  // signals the end of the request data and get the response
  if (esp_http_client_fetch_headers (client) < 0) {
    DBUGF ("failed to fetch response headers"); }

  int status_code = esp_http_client_get_status_code (client);
  if (status_code != 200) {
    DBUGF ("upload status code %d", status_code); }

  esp_http_client_close(client);

  esp_http_client_cleanup(client);

  return status_code;
}

esp_err_t get_configuration (httpd_req_t *request) {
  web_server::requestPreProcess (request);

  char response [100 + base_url.length ()];

  sprintf (response,
           "{ \"upload\": { \"url\": \"%s\", \"interval\": %d }}",
           base_url.c_str (), upload_interval);

  httpd_json_response (request, response);

  return ESP_OK;
}

esp_err_t set_configuration (httpd_req_t *request) {
  web_server::requestPreProcess (request);

  httpd_query_string (request, qs);
  httpd_query_get_value (request, qs, "base_url", b);
  httpd_query_get_value (request, qs, "interval", i);

  base_url = String (b);
  upload_interval = atoi (i);

  Preferences preferences;
  preferences.begin ("http_upload", false);
  preferences.putString ("base_url", base_url);
  preferences.putInt    ("interval", upload_interval);
  preferences.end ();

  httpd_text_response (request, "saved");

  return ESP_OK;
}

esp_err_t upload_request (httpd_req_t *request) {
  web_server::requestPreProcess (request);

  httpd_query_string (request, qs);
  httpd_query_get_value (request, qs, "start", s);
  httpd_query_get_value (request, qs, "end", e);

  upload_data (atoi (s), atoi (e));

  // should reflect errors returned by upload_data
  httpd_text_response (request, "done");

  return ESP_OK;
}

void setup () {
  Preferences preferences;
  preferences.begin ("http_upload", false);
  base_url = preferences.getString ("base_url", "");
  upload_interval = preferences.getInt ("interval", 0);
  preferences.end ();
}

void register_httpd_handlers () {
  web_server::register_get_handler ("/upload/get-config", get_configuration);
  web_server::register_get_handler ("/upload/set-config", set_configuration);
  web_server::register_get_handler ("/upload/upload", upload_request);
}

void loop (time_t now) {
  if (upload_interval == 0) {
    return; }

  uint64_t upload_tick = (now / upload_interval) * upload_interval;
  if (upload_tick > last_upload_tick) {
    upload_data (last_upload_tick, upload_tick);
    last_upload_tick = upload_tick; }
}

} // namespace
