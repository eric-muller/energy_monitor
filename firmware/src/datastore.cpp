#include "datastore.h"
#include "debug.h"
#include "meter.h"
#include "web_server.h"

#include <esp_partition.h>
#include <Preferences.h>

namespace datastore {

#define SLOT_SIZE 256
#define SLOT_HEADER 3   // store tick, format, timestamp
#define SLOT_MAX_VALUES ((SLOT_SIZE / 4) - SLOT_HEADER)

#define ERASE_SIZE 4096

const esp_partition_t *datastore = 0;
int32_t nb_slots;
size_t next_slot_offset;

int store_format = 0;
String values_to_store = "";
int store_interval;

time_t last_store_tick;
bool store_is_open = false;


void frozen_start () {
  DBUGF ("STORE: frozen start");
  datastore = esp_partition_find_first (ESP_PARTITION_TYPE_ANY,
                                        ESP_PARTITION_SUBTYPE_ANY,
                                        "datastore");
  esp_partition_erase_range (datastore, 0, datastore->size);

  nb_slots = datastore->size / SLOT_SIZE;
  next_slot_offset = 0;
  last_store_tick = 0;
}

#define L(c) (meter::last_measurement.atm90e32 [c2a (c)])
#define M(c) (meter::last_measurement.atm90e32 [c2a (c)].phase [c2p (c)])


void cold_start () {
  DBUGF ("STORE: cold start");
  datastore = esp_partition_find_first (ESP_PARTITION_TYPE_ANY,
                                        ESP_PARTITION_SUBTYPE_ANY,
                                        "datastore");

  nb_slots = datastore->size / SLOT_SIZE;

  // we may have some data in the store
  // we want to restore last_store_tick, next_slot_offset
  // and possibly the energy counters
  //
  // we want to find the slot with the highest
  // time stamp, and start from the next one
  //
  // if no slot is used at all, start with the first
  // slot

  next_slot_offset = 0;

  uint32_t largest_t = 0;
  uint32_t offset_of_largest_t;

  for (size_t offset = 0; offset < datastore->size; offset += SLOT_SIZE) {
    uint32_t t;
    esp_partition_read (datastore, offset, (void *) (&t), sizeof (t));

    if (largest_t < t && t != 0xffffffff) {
      largest_t = t;
      offset_of_largest_t = offset;
      next_slot_offset = (offset + SLOT_SIZE) % datastore->size; }}


  if (largest_t == 0) {
    last_store_tick = 0; }

  else {
    uint32_t slot [SLOT_SIZE / 4];

    // read the whole slot
    esp_partition_read (datastore, offset_of_largest_t,
                        (void *) slot, SLOT_SIZE);

    last_store_tick = slot [0];

    // try to restore the energy accumulators

    // is it the format we know about?
    if (slot [1] == store_format) {
      int i = SLOT_HEADER; // the three fixed slots
      int circuit = 0;

      for (const char *t = values_to_store.c_str (); *t; t++) {
        switch (*t) {
        case 'F':
        case 'T':
        case 'U':
        case 'I':
        case 'P':
        case 'p':
        case 'c':
        case 'd':
        case 'q':
        case 's':
        case 'f': i++; break;
        case 'A': M (circuit).sum_AP  = slot [i++]; break;
        case 'a': M (circuit).sum_AN  = slot [i++]; break;
        case 'R': M (circuit).sum_RP  = slot [i++]; break;
        case 'r': M (circuit).sum_RN  = slot [i++]; break;
        case 'S': M (circuit).sum_S   = slot [i++]; break;
        case 'L': M (circuit).sum_APF = slot [i++]; break;
        case 'l': M (circuit).sum_ANF = slot [i++]; break;
        case 'H': M (circuit).sum_APH = slot [i++]; break;
        case 'h': M (circuit).sum_ANH = slot [i++]; break;
        case ',': circuit++; break; }}}}
}

void store (const void *data, size_t size) {

  DBUGF ("STORE: %s, at t=%d, writing to store at offset %d",
         store_is_open ? "open" : "closed",
         last_store_tick, next_slot_offset);

  if (! store_is_open) {
    return; }

  if (size > SLOT_SIZE) {
    size = SLOT_SIZE; }

  if ((next_slot_offset % ERASE_SIZE) == 0) {
    esp_partition_erase_range (datastore, next_slot_offset, ERASE_SIZE); }

  esp_partition_write (datastore, next_slot_offset, data, size);

  next_slot_offset = (next_slot_offset + SLOT_SIZE) % datastore->size;
}

int extract (time_t start, time_t end,
             std::function<int(const void *, size_t)> consumer) {

  int total_size = 0;
  size_t offset;
  int slot;

  // the next used slot starting at next_slot_offet is the oldest
  // so by starting with it, we produce the records
  // in chronological order

  for (slot = 0, offset = next_slot_offset;
       slot < nb_slots;
       slot++, offset = (offset + SLOT_SIZE) % datastore->size) {

    uint32_t t;
    esp_partition_read (datastore, offset,
                        (void *)(&t), sizeof (uint32_t));

    if (t != 0xffffffff && start < t && t <= end) {
      if (consumer) {
        uint8_t buffer [SLOT_SIZE];
        esp_partition_read (datastore, offset, buffer, SLOT_SIZE);
        int e = consumer (buffer, SLOT_SIZE);
        if (e != 0) {
          return e; }}
      else {
        total_size += SLOT_SIZE; }}}

  return consumer ? 0 : total_size;
}

void store_last_measurement (uint64_t store_tick) {
  uint32_t data [SLOT_SIZE/4] = {0};
  int i = 0;

  // we keep only the bottom 32 bits of time stamps

  data [i++] = (uint32_t) store_tick;
  data [i++] = store_format;
  data [i++] = (uint32_t) meter::last_measurement.timestamp;

  int circuit = 0;
  for (const char *t = values_to_store.c_str (); *t; t++) {
    switch (*t) {
    case 'F': data [i++] = L (circuit).freq; break;
    case 'T': data [i++] = L (circuit).temp; break;
    case 'U': data [i++] = M (circuit).Urms; break;
    case 'I': data [i++] = M (circuit).Irms; break;
    case 'P': data [i++] = M (circuit).Pangle; break;
    case 'p': data [i++] = M (circuit).Pmean; break;
    case 'c': data [i++] = M (circuit).PmeanF; break;
    case 'd': data [i++] = M (circuit).PmeanH; break;
    case 'q': data [i++] = M (circuit).Qmean; break;
    case 's': data [i++] = M (circuit).Smean; break;
    case 'f': data [i++] = M (circuit).PFmean; break;
    case 'A': data [i++] = M (circuit).sum_AP; break;
    case 'a': data [i++] = M (circuit).sum_AN; break;
    case 'R': data [i++] = M (circuit).sum_RP; break;
    case 'r': data [i++] = M (circuit).sum_RN; break;
    case 'S': data [i++] = M (circuit).sum_S;  break;
    case 'L': data [i++] = M (circuit).sum_APF;  break;
    case 'l': data [i++] = M (circuit).sum_ANF;  break;
    case 'H': data [i++] = M (circuit).sum_APH;  break;
    case 'h': data [i++] = M (circuit).sum_ANH;  break;
    case ',': circuit++; break;
    default: break; }}

  store (data, i * sizeof (data[0]));
}

esp_err_t return_config (httpd_req_t *request) {
  char response [1000];

  sprintf (response,
           "{ \"format\": %d, \"values_to_store\": \"%s\", \"interval\": %d }",
           store_format, values_to_store.c_str(), store_interval);

  httpd_json_response (request, response);

  return ESP_OK;
}

esp_err_t get_config_request (httpd_req_t *request) {
  web_server::requestPreProcess (request);

  return return_config (request);
}

esp_err_t set_config_request (httpd_req_t *request) {
  web_server::requestPreProcess (request);

  httpd_query_string (request, qs);
  httpd_query_get_value (request, qs, "format", f);
  httpd_query_get_value (request, qs, "values_to_store", v);
  httpd_query_get_value (request, qs, "interval", i);

  // validate the arguments
  bool valid = true;
  int nb_values = SLOT_HEADER; // three fixed slots
  int circuit = 0;
  int l = 0;
  for (const char *x = v; *x; x++) {
    switch (*x) {
    case 'F':
    case 'T':
    case 'U':
    case 'I':
    case 'P':
    case 'p':
    case 'c':
    case 'd':
    case 'q':
    case 's':
    case 'f':
    case 'A':
    case 'a':
    case 'R':
    case 'r':
    case 'S':
    case 'L':
    case 'l':
    case 'H':
    case 'h': nb_values++; break;
    case ',': circuit++; break;
    case ' ': break;
    default: valid = false; break; }}

  if (circuit >= MAX_CIRCUITS) {
    httpd_resp_send_err (request, HTTPD_400_BAD_REQUEST,
                         "too many circuits");
    return ESP_FAIL; }

  if (nb_values > SLOT_MAX_VALUES) {
    httpd_resp_send_err (request, HTTPD_400_BAD_REQUEST,
                         "too many values to store");
    return ESP_FAIL; }

  store_format = atoi (f);
  values_to_store = String (v);
  store_interval = atoi (i);

  Preferences preferences;
  preferences.begin ("datastore", false);
  preferences.putInt    ("format", store_format);
  preferences.putString ("values_to_store", values_to_store);
  preferences.putInt    ("interval", store_interval);

  return return_config (request);
}

esp_err_t clear_datastore_request (httpd_req_t *request) {
  web_server::requestPreProcess (request);

  store_is_open = false;
  frozen_start ();

  Preferences preferences;
  preferences.begin ("datastore", false);
  preferences.putBool ("initialized", true);

  store_is_open = true;

  httpd_text_response (request, "done");

  return ESP_OK;
}

void setup () {
  Preferences preferences;
  preferences.begin ("datastore", false);

  store_format = preferences.getInt ("format", 0);
  values_to_store = preferences.getString ("values_to_store", "");
  store_interval = preferences.getInt ("interval", 0);

  if (preferences.getBool ("initialized", false) == false) {
    frozen_start ();
    preferences.putBool ("initialized", true); }
  else {
    cold_start (); }

  store_is_open = true;
}

void register_httpd_handlers () {
  web_server::register_get_handler ("/datastore/get-config", get_config_request);
  web_server::register_get_handler ("/datastore/set-config", set_config_request);
  web_server::register_get_handler ("/datastore/clear", clear_datastore_request);
}

void loop (time_t now) {
  if (0 == store_interval) {
    return; }

  uint64_t store_tick = (now / store_interval) * store_interval;
  if (store_tick != last_store_tick) {
    store_last_measurement (store_tick);
    last_store_tick = store_tick; }
}

} // namespace
