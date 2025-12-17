#ifndef _METER_H
#define _METER_H

#include <esp_http_server.h>
#include <time.h>

namespace meter {

// at most, main board + 6 expansion boards, 2 ATM90E32 each
#define MAX_ATM90E32 14
#define MAX_CIRCUITS (3 * MAX_ATM90E32)

// circuits are numbered 0 through n-1
// c2a gives the 0-based index of the ATM90E32 for a circuit
// c2p gives the 0-based phase for a circuit
#define c2a(_circuit) ((_circuit) / 3)
#define c2p(_circuit) ((_circuit) % 3)

struct measurement_phase {
  uint32_t Urms;
  uint32_t Irms;
  uint16_t Pangle;
  uint32_t Pmean, Qmean, Smean;  // active, reactive, apparent power
  uint32_t PmeanF, PmeanH;       // fundamental and harmonic active power
  uint16_t PFmean;               // power factor
  uint16_t AP, AN, RP, RN, S;  // active +/-, reactive +/-, apparent energy
  uint16_t APF, APH, ANF, ANH; // active fundamental and harmonic +/-

  uint32_t sum_AP, sum_AN, sum_RP, sum_RN, sum_S; // cumulated energy
  uint32_t sum_APF, sum_APH, sum_ANF, sum_ANH;
};

struct measurement_atm90e32 {
  uint16_t freq;
  uint16_t temp;
  uint16_t EMMState0, EMMState1;
  struct measurement_phase phase [3]; };

struct measurement {
  time_t timestamp;
  int nb_atm90e32;

  struct measurement_atm90e32 atm90e32 [MAX_ATM90E32];
};

extern struct measurement last_measurement;

void setup();
void register_httpd_handlers ();
void loop (time_t now);

} // namespace
#endif // _METER_H
