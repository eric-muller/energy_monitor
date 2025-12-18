#include "atm90e32.h"
#include "datastore.h"
#include "debug.h"
#include "meter.h"
#include "web_server.h"

#include <Preferences.h>
#include <SPI.h>

namespace meter {

int nb_atm90e32;
int nb_circuits;

const int chip_select_pin [] =
  {  5,  4,    // must be 5 and 4 for main board
     0, 16,
    27, 17,
     2, 21,
    13, 22,
    14, 25,
    15, 26 };

atm90e32::Chip atm90e32 [MAX_ATM90E32];

struct measurement last_measurement;

esp_err_t get_last_values (httpd_req_t *request) {
  web_server::requestPreProcess (request);

  DBUGF ("last_values");
  int first_circuit = 0;
  int last_circuit = nb_circuits - 1;

  httpd_resp_set_type (request, "text/json");

#define m last_measurement

  char buffer [4000];
  char *b = buffer;

  b += sprintf (b, R"({ "t": %d, )",
                m.timestamp);
  httpd_resp_send_chunk (request, buffer, b-buffer);
  b = buffer;

  const char *prefix = R"("chips": [)";
  for (int a = c2a (first_circuit); a <= c2a (last_circuit); a++) {
    b += sprintf (b, R"(%s{"chip": %d, "freq": %.2f, "temp": %.0f, "state0": "0x%hx", "state1": "0x%hx"})",
                  prefix,
                  a,
                  atm90e32::toFrequency (m.atm90e32[a].freq),
                  atm90e32::toTemperature (m.atm90e32[a].temp),
                  m.atm90e32[a].EMMState0,
                  m.atm90e32[a].EMMState1);
    prefix = ", "; }
  b += sprintf (b, "],");
  httpd_resp_send_chunk (request, buffer, b - buffer);
  b = buffer;

  prefix = R"("circuits": [)";
  for (int c = first_circuit; c <= last_circuit; c++) {
    int a = c2a (c);
    int p = c2p (c);
    b += sprintf (b, R"(%s{"circuit": %d, "u": %.2f, "i": %.3f, "angle": %3.1f, )",
                  prefix,
                  c,
                  atm90e32::toVoltage (m.atm90e32[a].phase[p].Urms),
                  atm90e32::toCurrent (m.atm90e32[a].phase[p].Irms),
                  atm90e32::toAngle (m.atm90e32[a].phase[p].Pangle));
    b += sprintf (b, R"("pmean": %.2f,"pmeanF": %.2f, "pmeanH": %.2f, "qmean": %.2f, "smean": %.2f, "pf": %.2f, )",
                  atm90e32::toPower (m.atm90e32[a].phase[p].Pmean),
                  atm90e32::toPower (m.atm90e32[a].phase[p].PmeanF),
                  atm90e32::toPower (m.atm90e32[a].phase[p].PmeanH),
                  atm90e32::toPower (m.atm90e32[a].phase[p].Qmean),
                  atm90e32::toPower (m.atm90e32[a].phase[p].Smean),
                  atm90e32::toPowerFactor (m.atm90e32[a].phase[p].PFmean));
    b += sprintf (b, R"("ap": %.2f, "an": %.2f, "rp": %.2f, "rn": %.2f, "s": %.2f, )",
                  atm90e32::toEnergy (m.atm90e32[a].phase[p].sum_AP),
                  atm90e32::toEnergy (m.atm90e32[a].phase[p].sum_AN),
                  atm90e32::toEnergy (m.atm90e32[a].phase[p].sum_RP),
                  atm90e32::toEnergy (m.atm90e32[a].phase[p].sum_RN),
                  atm90e32::toEnergy (m.atm90e32[a].phase[p].sum_S));
    b += sprintf (b, R"("apf": %.2f, "aph": %.2f, "anf": %.2f, "anh": %.2f})",
                  atm90e32::toEnergy (m.atm90e32[a].phase[p].sum_APF),
                  atm90e32::toEnergy (m.atm90e32[a].phase[p].sum_APH),
                  atm90e32::toEnergy (m.atm90e32[a].phase[p].sum_ANF),
                  atm90e32::toEnergy (m.atm90e32[a].phase[p].sum_ANH));

    httpd_resp_send_chunk (request, buffer, b - buffer);
    b = buffer;
    prefix = ","; }

  httpd_resp_send_chunk (request, "]}", 2);

  httpd_resp_send_chunk(request, NULL, 0);

  return ESP_OK;

#undef m
}

esp_err_t return_calibration (httpd_req_t *request, int circuit) {

  atm90e32::Calibration c;
  int a = c2a (circuit);
  int p = c2p (circuit);
  atm90e32 [a].getCalibration (p, &c);

  char buffer [1000];
  char *b = buffer;
  b += sprintf (b, R"({"uOffset": %d, "uGain": %d, "iOffset": %d, "iGain": %d, "pOffset": %d, "qOffset": %d, "pqGain": %d, "phi": %d, "pOffsetF": %d, "pGainF": %d })",
                c.uOffset, c.uGain, c.iOffset, c.iGain, c.pOffset, c.qOffset, c.pqGain, c.phi, c.pOffsetF, c.pGainF);

  httpd_json_response (request, buffer);

  return ESP_OK;
}

esp_err_t get_calibration (httpd_req_t *request) {
  web_server::requestPreProcess (request);

  httpd_query_string (request, qs);
  httpd_query_get_value (request, qs, "circuit", cs);

  int circuit = atoi (cs);
  if (circuit < 0 ||  nb_circuits <= circuit) {
    httpd_resp_set_status (request, "400 Bad Request");
    httpd_text_response (request, "Invalid circuit number");
    return ESP_OK; }

  return return_calibration (request, circuit);
}

esp_err_t calibrate (httpd_req_t *request) {
  web_server::requestPreProcess (request);

  httpd_query_string (request, qs);
  httpd_query_get_value (request, qs, "what", what);

  httpd_query_get_value (request, qs, "circuit", cs);
  int circuit = atoi (cs);
  if (circuit < 0 ||  nb_circuits <= circuit) {
    httpd_resp_set_status (request, "400 Bad Request");
    httpd_text_response (request, "Invalid circuit number");
    return ESP_OK; }

  double actual = 0.0;
  if (   strcmp (what, "ioffset") != 0
      && strcmp (what, "pqoffset") != 0) {
    httpd_query_get_value (request, qs, "actual", actual_s);
    actual = atof (actual_s); }

  httpd_resp_set_type (request, "text/json");

  int a = c2a (circuit);
  int p = c2p (circuit);

  if (strcmp (what, "ioffset") == 0) {
    atm90e32 [a].calibrateIOffset (p); }

  else if (strcmp (what, "ugain") == 0) {
    atm90e32 [a].calibrateUGain (p, actual); }

  else if (strcmp (what, "igain") == 0) {
    atm90e32 [a].calibrateIGain (p, actual); }

  else if (strcmp (what, "pqoffset") == 0) {
    atm90e32 [a].calibratePQOffset (p); }

  else if (strcmp (what, "pqgain") == 0) {
    atm90e32 [a].calibratePQGain (p, actual); }

  else if (strcmp (what, "phi") == 0) {
    atm90e32 [a].calibratePhi (p, actual); }

  else {
    httpd_resp_set_status (request, "400 Bad Request");
    httpd_text_response (request, "Invalid command");
    return ESP_OK; }

  return return_calibration (request, circuit);
}


uint32_t s2i (const char *s) {
  uint32_t v = 0;


  if (s[0] == '0' && s[1] == 'x') {
    s += 2;
    while (*s) {
      if ('0' <= *s && *s <= '9') {
        v = (v << 4) + (*s - '0'); }
      else if ('a' <= *s && *s <= 'f') {
        v = (v << 4) + (*s - 'a' + 10 ); }
      else if ('A' <= *s && *s <= 'F') {
        v = (v << 4) + (*s - 'A' + 10); }
      s++; }}

  else {
    while (*s) {
      v = v * 10 + (*s - '0');
      s++; }}

  return v;
}

esp_err_t get_register (httpd_req_t *request) {
  web_server::requestPreProcess (request);

  httpd_query_string (request, qs);
  httpd_query_get_value (request, qs, "a", as);
  httpd_query_get_value (request, qs, "r", rs);
  int a = atoi (as);
  uint8_t r = s2i (rs);
  if (a < 0 ||  nb_atm90e32 <= a) {
    httpd_resp_set_status (request, "400 Bad Request");
    httpd_text_response (request, "Invalid atm9032 number");
    return ESP_OK; }

  uint16_t v = atm90e32 [a].getRegister16 (r);

  char response [100];
  sprintf (response, "%d/%xH = %d = 0x%x\n", a, r, v, v);
  httpd_text_response (request, response);

  return ESP_OK;
}

esp_err_t set_register (httpd_req_t *request) {
  web_server::requestPreProcess (request);

  httpd_query_string (request, qs);
  httpd_query_get_value (request, qs, "a", as);
  httpd_query_get_value (request, qs, "r", rs);
  httpd_query_get_value (request, qs, "v", vs);
  int a = atoi (as);
  uint8_t r = s2i (rs);
  uint16_t v = s2i (vs);
  if (a < 0 ||  nb_atm90e32 <= a) {
    httpd_resp_set_status (request, "400 Bad Request");
    httpd_text_response (request, "Invalid atm9032 number");
    return ESP_OK; }

  atm90e32 [a].setRegister16 (r, v);

  httpd_text_response (request, "ok\n");

  return ESP_OK;
}

esp_err_t save_calibration (httpd_req_t *request) {
  web_server::requestPreProcess (request);

  httpd_query_string (request, qs);

  httpd_query_get_value (request, qs, "circuit", cs);
  int circuit = atoi (cs);
  if (circuit < 0 ||  nb_circuits <= circuit) {
    httpd_resp_set_status (request, "400 Bad Request");
    httpd_text_response (request, "Invalid circuit number");
    return ESP_OK; }

  Preferences preferences;
  preferences.begin ("calibration", false);
  char key[100];
  sprintf (key, "circuit-%d", circuit);

  atm90e32::Calibration calibration;
  atm90e32 [c2a (circuit)].getCalibration (c2p (circuit), &calibration);
  preferences.putBytes (key, &calibration, sizeof (calibration));

  preferences.end ();

  httpd_text_response (request, "calibration saved");

  return ESP_OK;
}

void load_calibration () {
  Preferences preferences;
  preferences.begin ("calibration", false);

  for (int c = 0; c < nb_circuits; c++) {
    char key[100];
    sprintf (key, "circuit-%d", c);

    atm90e32::Calibration calibration;
    if (preferences.getBytes (key, &calibration, sizeof (calibration))) {
      atm90e32 [c2a (c)].setCalibration (c2p (c), &calibration); }}

  preferences.end ();
}

esp_err_t clear_energy_accumulators (httpd_req_t *request) {
  web_server::requestPreProcess (request);

  httpd_query_string (request, qs);
  httpd_query_get_value (request, qs, "c", circuit);

  int first_c, limit_c;
  if (*circuit == 'a') {
    first_c = 0;
    limit_c = nb_circuits; }
  else {
    first_c = atoi (circuit);
    limit_c = first_c + 1; }


  for (int c = first_c; c <  limit_c; c++) {
    int a = c2a (c);
    int p = c2p (c);
    last_measurement.atm90e32 [a].phase [p].sum_AP = 0;
    last_measurement.atm90e32 [a].phase [p].sum_AN = 0;
    last_measurement.atm90e32 [a].phase [p].sum_RP = 0;
    last_measurement.atm90e32 [a].phase [p].sum_RN = 0;
    last_measurement.atm90e32 [a].phase [p].sum_S = 0;
    last_measurement.atm90e32 [a].phase [p].sum_APF = 0;
    last_measurement.atm90e32 [a].phase [p].sum_APH = 0;
    last_measurement.atm90e32 [a].phase [p].sum_ANF = 0;
    last_measurement.atm90e32 [a].phase [p].sum_ANH = 0; }

  httpd_text_response (request, "done");

  return ESP_OK;
}

void refresh_measurement () {
  last_measurement.timestamp = time (0);

  for (int a = 0; a < nb_atm90e32; a++) {
    struct measurement_atm90e32 *mc = & (last_measurement.atm90e32 [a]);

    mc->freq      = atm90e32[a].getRegister16 (atm90e32::Freq);
    mc->temp      = atm90e32[a].getRegister16 (atm90e32::Temp);
    mc->EMMState0 = atm90e32[a].getRegister16 (atm90e32::EMMState0);
    mc->EMMState1 = atm90e32[a].getRegister16 (atm90e32::EMMState1);

    for (int p = 0; p < 3; p++) {
      struct measurement_phase *mi = & (mc->phase [p]);

      mi->Urms = atm90e32[a].getRegister32 (atm90e32::UrmsA + p);
      mi->Irms = atm90e32[a].getRegister32 (atm90e32::IrmsA + p);
      mi->Pangle = atm90e32[a].getRegister16 (atm90e32::PAngleA + p);

      mi->Pmean = atm90e32[a].getRegister32 (atm90e32::PmeanA + p);
      mi->PmeanF = atm90e32[a].getRegister32 (atm90e32::PmeanAF + p);
      mi->PmeanH = atm90e32[a].getRegister32 (atm90e32::PmeanAH + p);
      mi->Qmean = atm90e32[a].getRegister32 (atm90e32::QmeanA + p);
      mi->Smean = atm90e32[a].getRegister32 (atm90e32::SmeanA + p);

      mi->PFmean = atm90e32[a].getRegister16 (atm90e32::PFmeanA + p);

      mi->AP = atm90e32[a].getRegister16 (atm90e32::APenergyA + p);
      mi->AN = atm90e32[a].getRegister16 (atm90e32::ANenergyA + p);
      mi->RP = atm90e32[a].getRegister16 (atm90e32::RPenergyA + p);
      mi->RN = atm90e32[a].getRegister16 (atm90e32::RNenergyA + p);
      mi->S  = atm90e32[a].getRegister16 (atm90e32::SenergyA  + p);

      mi->APF = atm90e32[a].getRegister16 (atm90e32::APenergyAF + p);
      mi->ANF = atm90e32[a].getRegister16 (atm90e32::ANenergyAF + p);
      mi->APH = atm90e32[a].getRegister16 (atm90e32::APenergyAH + p);
      mi->ANH = atm90e32[a].getRegister16 (atm90e32::ANenergyAH + p);

      mi->sum_AP += mi->AP;
      mi->sum_AN += mi->AN;
      mi->sum_RP += mi->RP;
      mi->sum_RN += mi->RN;
      mi->sum_S  += mi->S ;

      mi->sum_APF += mi->APF;
      mi->sum_ANF += mi->ANF;
      mi->sum_APH += mi->APH;
      mi->sum_ANH += mi->ANH; }}
}



void setup ()
{
  nb_atm90e32 = 0;

  for (int a = 0; a < MAX_ATM90E32; a++) {
    nb_atm90e32 += atm90e32[a].begin (chip_select_pin [a],
                                      (uint16_t) 0x101F, (uint16_t) 0x0000); }

  nb_circuits = nb_atm90e32 * 3;

  load_calibration ();
}

void register_httpd_handlers () {
  web_server::register_get_handler ("/meter/get-register", get_register);
  web_server::register_get_handler ("/meter/set-register", set_register);

  web_server::register_get_handler ("/meter/get-calibration", get_calibration);
  web_server::register_get_handler ("/meter/calibrate", calibrate);
  web_server::register_get_handler ("/meter/save-calibration", save_calibration);

  web_server::register_get_handler ("/meter/get-last-values", get_last_values);
  web_server::register_get_handler ("/meter/clear-energy-accumulators", clear_energy_accumulators);
}


time_t measure_interval = 1;
time_t last_measure_tick = 0;

void loop (time_t now) {
  uint64_t measure_tick = (now / measure_interval) * measure_interval;
  if (measure_tick > last_measure_tick) {
    refresh_measurement ();
    last_measure_tick = measure_tick; }
}

} // namespace
