#ifndef _WEB_SERVER_H
#define _WEB_SERVER_H

#include <esp_http_server.h>
#include <Arduino.h>

namespace web_server {

extern String currentfirmware;

void register_get_handler (const char *uri,
                           esp_err_t (*handler)(httpd_req_t *));

void register_post_handler (const char *uri,
                            esp_err_t (*handler)(httpd_req_t *));


void setup();
void register_httpd_handlers ();
void loop();

void dumpRequest (httpd_req_t *request);

void requestPreProcess (httpd_req_t *request);

#define httpd_query_string(_request, _qs) \
  char _qs [httpd_req_get_url_query_len (_request) + 1];        \
  do {                                                          \
    if (ESP_OK != httpd_req_get_url_query_str ((_request), \
                                               _qs, sizeof (_qs))) { \
      httpd_resp_set_status ((_request), "500 Internal Server Error");  \
      httpd_text_response ((_request), "Failed to get query string");   \
      return ESP_OK; }} while (0)

#define httpd_query_get_value(_request, _qs, _name, _dest) \
  char _dest [httpd_req_get_url_query_len (_request) + 1];         \
  do { \
    if (ESP_OK != httpd_query_key_value (_qs, (_name),             \
                                         _dest, sizeof (_dest))) { \
      httpd_resp_set_status ((_request), "400 Bad Request");       \
      httpd_text_response ((_request), "Missing " _name); \
      return ESP_OK; }} while (0)

#define httpd_text_response(_request, _response) do { \
  httpd_resp_set_type ((_request), "text/plain"); \
  httpd_resp_sendstr ((_request), (_response)); } while (0)

#define httpd_json_response(_request, _response) do {      \
  httpd_resp_set_type ((_request), "text/json"); \
  httpd_resp_sendstr ((_request), (_response)); } while (0)


} // namespace

#endif // _WEB_SERVER_H
