#include "atm90e32.h"

namespace atm90e32 {

#define WRITE 0 // WRITE SPI
#define READ 1 	// READ SPI
#define DEBUG_SERIAL 1

Chip::Chip (void){
}

Chip::~Chip () {
}

int Chip::begin (int pin, uint16_t mmode0, uint16_t mmode1) {
  _cs = pin;  // SS PIN

  unsigned short vSagTh;
  unsigned short sagV;
  unsigned short freqHiThresh;
  unsigned short freqLoThresh;
  /*
  if (mmode0 & 0x1000) {
    sagV = 90;
    freqHiThresh = 61 * 100;
    freqLoThresh = 59 * 100; }
  else {
    sagV = 190;
    freqHiThresh = 51 * 100;
    freqLoThresh = 49 * 100; }

  vSagTh = (sagV * 100 * sqrt(2)) / (2 * _ugain / 32768);
  */


  pinMode (_cs, OUTPUT);

  /* Enable SPI */
  SPI.begin();

  Serial.println("Connecting to ATM90E32");
#if defined(ENERGIA)
  SPI.setBitOrder(MSBFIRST);
  SPI.setDataMode(SPI_MODE0);
  SPI.setClockDivider(SPI_CLOCK_DIV16);
#endif

  //Initialize registers
  setRegister16 (atm90e32::SoftReset, 0x789A);       // 70 Perform soft reset
  setRegister16 (atm90e32::CfgRegAccEn, 0x55AA);     // 7F enable register config access
  setRegister16 (atm90e32::MeterEn, 0x0001);         // 00 Enable Metering

  setRegister16 (atm90e32::SagPeakDetCfg, 0x143F);   // 05 Sag detect period 0x3F = 63 ms
                                                     //    Voltage peak detect period = 0x14 = 20 ms
  setRegister16 (atm90e32::SagTh, vSagTh);           // 08 Voltage sag threshold
  setRegister16 (atm90e32::FreqHiTh, freqHiThresh);  // 0D High frequency threshold
  setRegister16 (atm90e32::FreqLoTh, freqLoThresh);  // 0C Lo frequency threshold
  //eric b76f
  setRegister16 (atm90e32::EMMIntEn0, 0xB76F);       // 75 Enable interrupts

  //eric ddfd
  setRegister16 (atm90e32::EMMIntEn1, 0xDDFD);       // 76 Enable interrupts

  setRegister16 (atm90e32::EMMIntState0, 0x0001);    // 73 Clear interrupt flags
  setRegister16 (atm90e32::EMMIntState1, 0x0001);    // 74 Clear interrupt flags

  //eric d654
  setRegister16 (atm90e32::ZXConfig, 0xD654);        // 07 ZX pins

  //Set metering config values (CONFIG)
  setRegister16 (atm90e32::PLconstH, 0x0861);    // 31 PL Constant MSB (default) - Meter Constant = 3200 - PL Constant = 140625000
  setRegister16 (atm90e32::PLconstL, 0xC468);    // 32 PL Constant LSB (default) - this is 4C68 in the application note, which is incorrect
  setRegister16 (atm90e32::MMode0, mmode0);      // 33 Metering Method Configuration
  setRegister16 (atm90e32::MMode1, mmode1);      // 34 PGA Gain Configuration for Current Channels - 0x002A (x4) // 0x0015 (x2) // 0x0000 (1x)

  /* It can be that ATM90E32 sees a small current when there is really
     none. To counteract this, one can set power thresholds to prevent
     energy counting in those cases. This is described in the Application
     Note, 5.1 Startup Current Configuration.

     There are separate thresholds for P, Q and S.

     One set of thresholds, {P/Q/S}PhaseTh, apply to each individual
     phase. Another set, {P/Q/S}StartTh apply to the inputs considered
     to form a three-phase circuit.

     The code in the CircuitSetup/ATM93E32 repository sets *StartTh to
     0.02A * 120V = 2.4 W/VAR/VA, which in units of 0.00032 is 7500,
     or 0x1D4C. Similarly, *PhaseTh is set to 0.002A * 120V = 0.24
     W/VAR/VA, which in units of 0.00032 is 750 or 0x2EE.

     In our case, because we measure three independant monophased
     circuits, rather than one three-phased circuit, we need to set
     the {P/Q/S}StartTh to 0; otherwise, we may suppress energy
     measuring accidentally (e.g. equal loads on opposite phases).

     We also use a higher phase threshold of 0.05A.
  */

  setRegister16 (atm90e32::PStartTh, 0);    // 35 All phase Active Startup Power Threshold
  setRegister16 (atm90e32::QStartTh, 0);    // 36 All phase Reactive Startup Power Threshold
  setRegister16 (atm90e32::SStartTh, 0);    // 37 All phase Apparent Startup Power Threshold
  setRegister16 (atm90e32::PPhaseTh, 18750);    // 38 Each phase Active Phase Threshold
  setRegister16 (atm90e32::QPhaseTh, 18750);    // 39 Each phase Reactive Phase Threshold
  setRegister16 (atm90e32::SPhaseTh, 18750);    // 3A Each phase Apparent Phase Threshold

  // Set metering calibration values (CALIBRATION)
  setRegister16 (atm90e32::PQGainA, 0x0000);     // 47 Line calibration gain
  setRegister16 (atm90e32::PhiA, 0x0000);        // 48 Line calibration angle
  setRegister16 (atm90e32::PQGainB, 0x0000);     // 49 Line calibration gain
  setRegister16 (atm90e32::PhiB, 0x0000);        // 4A Line calibration angle
  setRegister16 (atm90e32::PQGainC, 0x0000);     // 4B Line calibration gain
  setRegister16 (atm90e32::PhiC, 0x0000);        // 4C Line calibration angle
  setRegister16 (atm90e32::PoffsetA, 0x0000);    // 41 A line active power offset FFDC
  setRegister16 (atm90e32::QoffsetA, 0x0000);    // 42 A line reactive power offset
  setRegister16 (atm90e32::PoffsetB, 0x0000);    // 43 B line active power offset
  setRegister16 (atm90e32::QoffsetB, 0x0000);    // 44 B line reactive power offset
  setRegister16 (atm90e32::PoffsetC, 0x0000);    // 45 C line active power offset
  setRegister16 (atm90e32::QoffsetC, 0x0000);    // 46 C line reactive power offset

  // Set metering calibration values (HARMONIC)
  setRegister16 (atm90e32::POffsetAF, 0x0000);   // 51 A Fund. active power offset
  setRegister16 (atm90e32::POffsetBF, 0x0000);   // 52 B Fund. active power offset
  setRegister16 (atm90e32::POffsetCF, 0x0000);   // 53 C Fund. active power offset
  setRegister16 (atm90e32::PGainAF, 0x0000);     // 54 A Fund. active power gain
  setRegister16 (atm90e32::PGainBF, 0x0000);     // 55 B Fund. active power gain
  setRegister16 (atm90e32::PGainCF, 0x0000);     // 56 C Fund. active power gain

  // Set measurement calibration values
  setRegister16 (atm90e32::UgainA, 0x8000);      // 61 A Voltage rms gain
  setRegister16 (atm90e32::IgainA, 0x8000);      // 62 A line current gain
  setRegister16 (atm90e32::UoffsetA, 0x0000);    // 63 A Voltage offset
  setRegister16 (atm90e32::IoffsetA, 0x0000);    // 64 A line current offset
  setRegister16 (atm90e32::UgainB, 0x8000);      // 65 B Voltage rms gain
  setRegister16 (atm90e32::IgainB, 0x8000);      // 66 B line current gain
  setRegister16 (atm90e32::UoffsetB, 0x0000);    // 67 B Voltage offset
  setRegister16 (atm90e32::IoffsetB, 0x0000);    // 68 B line current offset
  setRegister16 (atm90e32::UgainC, 0x8000);      // 69 C Voltage rms gain
  setRegister16 (atm90e32::IgainC, 0x8000);      // 6A C line current gain
  setRegister16 (atm90e32::UoffsetC, 0x0000);    // 6B C Voltage offset - 1D4C
  setRegister16 (atm90e32::IoffsetC, 0x0000);    // 6C C line current offset

  //  setRegister16 (atm90e32::CfgRegAccEn, 0x0000); // 7F end configuration

  delay (100);

  // return 1 if the chip is ok, 0 otherwise
  return getRegister16 (atm90e32::EMMState0) != 0xFFFF;
}

uint16_t Chip::CommEnergyIC (int RW, int address, uint16_t val)
{
  uint16_t output;
  uint16_t address1;

  //SPI interface rate is 200 to 160k bps. It will need to be slowed down for EnergyIC
#if !defined(ENERGIA) && !defined(ESP8266) && !defined(ESP32) && !defined(ARDUINO_ARCH_SAMD)
  SPISettings settings(200000, MSBFIRST, SPI_MODE0);
#endif

#if defined(ESP8266)
  SPISettings settings(200000, MSBFIRST, SPI_MODE1);
#endif

#if defined(ESP32)
  SPISettings settings(200000, MSBFIRST, SPI_MODE3);
#endif

#if defined(ARDUINO_ARCH_SAMD)
  SPISettings settings(200000, MSBFIRST, SPI_MODE3);
#endif

  // Switch MSB and LSB of value
  output = (val >> 8) | (val << 8);
  val = output;

  // Set R/W flag
  address |= RW << 15;

  // Swap byte address
  address1 = (address >> 8) | (address << 8);
  address = address1;

  // Transmit & Receive Data
#if !defined(ENERGIA)
  SPI.beginTransaction(settings);
#endif

  // Chip enable and wait for SPI activation
  digitalWrite(_cs, LOW);
  delayMicroseconds(10);

  // Write address byte by byte
  { unsigned char* adata = (unsigned char*)&address;
    for (byte i = 0; i < 2; i++) {
      SPI.transfer(*adata);
      adata++;
    }}

  /* Must wait 4 us for data to become valid */
  delayMicroseconds(4);

  // read or write the datA
  { unsigned char* data = (unsigned char*)&val;
    if (RW) {
      for (byte i = 0; i < 2; i++) {
      *data = SPI.transfer(0x00);
      data++; }}
    else {
      for (byte i = 0; i < 2; i++) {
        SPI.transfer(*data);
        data++; }}}

  // Chip enable and wait for transaction to end
  digitalWrite(_cs, HIGH);
  delayMicroseconds(10);
#if !defined(ENERGIA)
  SPI.endTransaction();
#endif

  output = (val >> 8) | (val << 8); // reverse MSB and LSB
  return output;
}

double toFrequency (uint16_t v) {
  return ((double) v) / 100.0;
}

double toTemperature (uint16_t v) {
  return (double) v;
}

double toCurrent (uint32_t v) {
  // really: 16.16, bottom 8 bits = 0, unit = 0.001A
  return ((double) (v >> 8)) / (256 * 1000);
}

double toVoltage (uint32_t v) {
  // really: 16.16, bottom 8 bits = 0, unit = 0.01V
  return ((double) (v >> 8)) / (256 * 100);
}

double toAngle (uint16_t v) {
  // unit = 0.1 degree
  return ((double) (v)) / 10;
}

double toPower (uint32_t v) {
  return ((double) ((int32_t) v)) * 0.00032;
}

double toPowerFactor (uint16_t v) {
  return ((double) ((int16_t) v)) / 1000.0;
}

double toEnergy (uint32_t v) {
  // the registers are 16 bits, but we cumulate in 32 bits,
  // hence the signature of this function

  // in Wh
  // unit is 0.01 CF, and 1 CF = 1/3200 kWh.
  // note that CF can be changed
  return ((double) v) / 100 / 3.2;
}



//------------------------------------------------ Calibration ---

void Chip::getCalibration (int phase, Calibration *c)
{
  c->uOffset  = getRegister16 (atm90e32::UoffsetA + phase*4);
  c->uGain    = getRegister16 (atm90e32::UgainA + phase*4);
  c->iOffset  = getRegister16 (atm90e32::IoffsetA + phase*4);
  c->iGain    = getRegister16 (atm90e32::IgainA + phase*4);
  c->pOffset  = getRegister16 (atm90e32::PoffsetA + phase*2);
  c->qOffset  = getRegister16 (atm90e32::QoffsetA + phase*2);
  c->pqGain   = getRegister16 (atm90e32::PQGainA + phase*2);
  c->phi      = getRegister16 (atm90e32::PhiA + phase*2);
  c->pOffsetF = getRegister16 (atm90e32::POffsetAF + phase);
  c->pGainF   = getRegister16 (atm90e32::PGainAF + phase);
 }

void Chip::setCalibration (int phase, Calibration *c)
{
  setRegister16 (atm90e32::UoffsetA  + phase*4, c->uOffset);
  setRegister16 (atm90e32::UgainA    + phase*4, c->uGain);
  setRegister16 (atm90e32::IoffsetA  + phase*4, c->iOffset);
  setRegister16 (atm90e32::IgainA    + phase*4, c->iGain);
  setRegister16 (atm90e32::PoffsetA  + phase*2, c->pOffset);
  setRegister16 (atm90e32::QoffsetA  + phase*2, c->qOffset);
  setRegister16 (atm90e32::PQGainA   + phase*2, c->pqGain);
  setRegister16 (atm90e32::PhiA      + phase*2, c->phi);
  setRegister16 (atm90e32::POffsetAF + phase,   c->pOffsetF);
  setRegister16 (atm90e32::PGainAF   + phase,   c->pGainF );
}

void Chip::calibrateUIOffset (int r, int roffset) {
  setRegister16 (roffset, 0);

  uint32_t measured = 0;
  for (int i = 0; i < 8; i++) {
    delay (500);
    measured += getRegister32 (r); }
  measured /= 8;

  uint16_t offset = (uint16_t) (~(measured >> 7) + 1);

  setRegister16 (roffset, offset);
}

void Chip::calibrateUOffset (int phase) {
  calibrateUIOffset (atm90e32::UrmsA + phase,
                     atm90e32::UoffsetA + phase*4);
}

void Chip::calibrateIOffset (int phase) {
  calibrateUIOffset (atm90e32::IrmsA + phase,
                     atm90e32::IoffsetA + phase*4);
}


void Chip::calibrateUIGain (int r, double actual, int rgain) {

  // reset the gain, in case we have a funky value like 0,
  // which would make the measured value 0 and a divide by 0
  uint16_t old_gain = 27000;
  setRegister16 (rgain, old_gain);

  double measured = 0;
  for (int i = 0; i < 8; i++) {
    delay (500);
    measured += getRegister32 (r); }
  measured /= 8;
  measured /= 65536.0;  // 16.16 to double

  uint16_t new_gain =  (uint16_t) (actual * old_gain / measured);

  setRegister16 (rgain, new_gain);
}

void Chip::calibrateUGain (int phase, double actual) {
  calibrateUIGain (atm90e32::UrmsA + phase,
                   actual * 100,
                   atm90e32::UgainA + phase*4);
}

void Chip::calibrateIGain (int phase, double actual) {
  calibrateUIGain (atm90e32::IrmsA + phase,
                   actual * 1000,
                   atm90e32::IgainA + phase*4);
}


void Chip::calibratePQOffset (int phase) {
  int r_p  = atm90e32::PmeanA + phase;
  int roffset_p = atm90e32::PoffsetA + phase*2;

  int r_q  = atm90e32::QmeanA + phase;
  int roffset_q = atm90e32::QoffsetA + phase*2;

  setRegister16 (roffset_p, 0);
  setRegister16 (roffset_q, 0);

  uint32_t measured_p = 0;
  uint32_t measured_q = 0;
  for (int i = 0; i < 8; i++) {
    delay (500);
    measured_p += getRegister32 (r_p);
    measured_q += getRegister32 (r_q); }
  measured_p /= 8;
  measured_q /= 8;

  setRegister16 (roffset_p, (uint16_t) (~measured_p + 1));
  setRegister16 (roffset_q, (uint16_t) (~measured_q + 1));
}

void Chip::calibratePQGain (int phase, double actual) {
  int r  = atm90e32::PmeanA + phase;
  int rgain = atm90e32::PQGainA + phase*2;

  setRegister16 (rgain, 0); // that's the default value

  double measured = toPower (getRegister32 (r));

  setRegister16 (rgain, (int) (32738 * (actual - measured) / measured));
}

void Chip::calibratePhi (int phase, double actual) {
  // The phase calibration angles registers hold, according to
  // the datasheet:
  //
  // - bit 15,   0: apply to current
  //             1: apply to voltage
  // - bits 0:7  number of cycles to delay,
  //             unsigned
  //             2.048 MHz frequency

  int r = atm90e32::PmeanA + phase;
  int rphi = atm90e32::PhiA + 2*phase;
  double measured = toEnergy (getRegister32 (r));

  // what is not entirely clear is where the constants
  // come from, and in particular, whether they are specific to a
  // pf of 0.5.

  double frequency = toFrequency (getRegister16 (atm90e32::Freq));

  setRegister16 (rphi,
                 (uint16_t) (((measured - actual) / actual)
                             * (frequency < 55 ? 3763.739 : 3136.449)));
}

} // namespace
