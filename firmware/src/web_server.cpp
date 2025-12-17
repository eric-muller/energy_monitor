#include "debug.h"
#include "web_server.h"

#include <nvs_flash.h>
#include <time.h>
#include <FS.h>         // SPIFFS file-system: store web server html, CSS etc.
#include <SPIFFS.h>
#include <WiFi.h>


extern unsigned long systemRestartTime;

namespace web_server {

httpd_handle_t server = NULL;

bool enableCors = true;

#define TEXTIFY(A) #A
#define ESCAPEQUOTE(A) TEXTIFY(A)
String currentfirmware = ESCAPEQUOTE(BUILD_TAG);

void dumpRequest (httpd_req_t *request) {
#if 0
  if (request->method == HTTP_GET) {
    DBUGF("GET"); }
  else if (request->method == HTTP_POST) {
    DBUGF("POST"); }
 else if (request->method == HTTP_DELETE) {
    DBUGF("DELETE"); }
 else if (request->method == HTTP_PUT) {
    DBUGF("PUT"); }
 else if (request->method == HTTP_PATCH) {
    DBUGF("PATCH"); }
 else if (request->method == HTTP_HEAD) {
    DBUGF("HEAD"); }
 else if (request->method == HTTP_OPTIONS) {
    DBUGF("OPTIONS"); }
 else {
    DBUGF("UNKNOWN"); }
  DBUGF(" uri: %s", request->uri);

  if (request->content_len) {
    DBUGF(" content length: %u", request->content_len); }

  char qs [2000];
  httpd_req_get_url_query_str (request, qs, sizeof (qs));
  DBUGF ("  query string: '%s'", qs);
#endif
}

// -------------------------------------------------------------------
// Helper function to perform the standard operations on a request
// -------------------------------------------------------------------
void requestPreProcess (httpd_req_t *request) {

  //  dumpRequest (request);

  if (enableCors) {
    httpd_resp_set_hdr (request, "Access-Control-Allow-Origin", "*"); }

  httpd_resp_set_hdr (request,
                      "Cache-Control",
                      "no-cache, private, no-store, must-revalidate, max-stale=0, post-check=0, pre-check=0");
}


#define IS_FILE_EXT(filename, ext) \
    (strcasecmp(&filename[strlen(filename) - sizeof(ext) + 1], ext) == 0)

esp_err_t set_content_type_from_filename (httpd_req_t *request, const char *filename)
{
    if (IS_FILE_EXT (filename, ".pdf")) {
      return httpd_resp_set_type (request, "application/pdf"); }
    else if (IS_FILE_EXT (filename, ".html")) {
      return httpd_resp_set_type (request, "text/html"); }
    else if (IS_FILE_EXT (filename, ".jpeg")) {
      return httpd_resp_set_type (request, "image/jpeg"); }
    else if (IS_FILE_EXT (filename, ".ico")) {
      return httpd_resp_set_type (request, "image/x-icon"); }

    return httpd_resp_set_type(request, "text/plain");
}

esp_err_t file_handler (httpd_req_t *request, const char *filename) {
  if (! SPIFFS.exists (filename)) {
    char msg [100];
    sprintf (msg, "File '%s' does not exist", filename);
    httpd_resp_send_err (request, HTTPD_404_NOT_FOUND, msg);
    return ESP_FAIL; }

  File f = SPIFFS.open (filename);
  if (!f) {
    httpd_resp_send_err (request, HTTPD_500_INTERNAL_SERVER_ERROR,
                         "Failed to read existing file");
    return ESP_FAIL; }

  set_content_type_from_filename (request, request->uri);

  char chunk[4096];
  size_t chunksize;
  do {
    /* Read file in chunks into the scratch buffer */
    chunksize = f.readBytes (chunk, sizeof (chunk));

    if (chunksize > 0) {
      if (httpd_resp_send_chunk (request, chunk, chunksize) != ESP_OK) {
        f.close ();
        httpd_resp_sendstr_chunk (request, NULL);
        httpd_resp_send_err(request, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to send file");
        return ESP_FAIL; }}

  } while (chunksize != 0);

  f.close ();

  httpd_resp_send_chunk(request, NULL, 0);
  return ESP_OK;
}


// -------------------------------------------------------------------
// Load Home page
// url: /
// -------------------------------------------------------------------
esp_err_t handleHome (httpd_req_t *request) {

  if (SPIFFS.exists ("/home.html")) {
    file_handler (request, "/home.html"); }
  else {
    httpd_text_response (request, "/home.html not found, have you flashed the SPIFFS?"); }

  return ESP_OK;
}

esp_err_t handleDefault (httpd_req_t *request) {
  return file_handler (request, request->uri);
}

bool myUriMatcher (const char *reference_uri, const char *uri_to_match, size_t match_upto) {

  DBUGF ("URI matching: upto %d", match_upto);
  DBUGF ("  %s", reference_uri);
  DBUGF ("  %s", uri_to_match);

  bool result = httpd_uri_match_wildcard (reference_uri, uri_to_match, match_upto);

  DBUGF ("  %s", result ? "true" : "false");

  return result;
}


void register_handler (httpd_method_t method,
                       const char *uri,
                       esp_err_t (*handler)(httpd_req_t *)) {

  httpd_uri_t h = {
    .uri = uri,
    .method = method,
    .handler = handler,
    .user_ctx = NULL };

  httpd_register_uri_handler ((server), &h);
}

void register_get_handler (const char *uri,
                           esp_err_t (*handler)(httpd_req_t *)) {
  register_handler (HTTP_GET, uri, handler);
}

void register_post_handler (const char *uri,
                            esp_err_t (*handler)(httpd_req_t *)) {
  register_handler (HTTP_POST, uri, handler);
}

void setup() {
  SPIFFS.begin(); // mount the fs

  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.stack_size = 40 * 1024;
  config.uri_match_fn = httpd_uri_match_wildcard;
  config.max_uri_handlers = 30;

  if (httpd_start (&server, &config) != ESP_OK) {
    return; }
}

void register_httpd_handlers () {
  register_get_handler ("/", handleHome);
  register_get_handler ("/*", handleDefault);
}


void loop() {
}

} // namespace
