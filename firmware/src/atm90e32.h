#ifndef _ATM90E32_H
#define _ATM90E32_H

#include <Arduino.h>
#include <SPI.h>


namespace atm90e32 {

struct Calibration {
  uint16_t uOffset;
  uint16_t uGain;
  uint16_t iOffset;
  uint16_t iGain;
  uint16_t pOffset;
  uint16_t qOffset;
  uint16_t pqGain;
  uint16_t phi;
  uint16_t pOffsetF;
  uint16_t pGainF; };

double toFrequency (uint16_t v);
double toTemperature (uint16_t v);
double toCurrent (uint32_t v);
double toVoltage (uint32_t v);
double toAngle (uint16_t v);
double toPower (uint32_t v);
double toPowerFactor (uint16_t v);
double toEnergy (uint32_t v);

enum Register {
  /* STATUS REGISTERS */
  MeterEn        =0x00, // Metering Enable
  ChannelMapI    =0x01, // Current Channel Mapping Configuration
  ChannelMapU    =0x02, // Voltage Channel Mapping Configuration
  SagPeakDetCfg  =0x05, // Sag and Peak Detector Period Configuration
  OVth           =0x06, // Over Voltage Threshold
  ZXConfig       =0x07, // Zero-Crossing Config
  SagTh          =0x08, // Voltage Sag Th
  PhaseLossTh    =0x09, // Voltage Phase Losing Threshold
  INWarnTh       =0x0A, // Neutral Current (Calculated) Warning Threshold
  OIth           =0x0B, // Over Current Threshold
  FreqLoTh       =0x0C, // Low Threshold for Frequency Detection
  FreqHiTh       =0x0D, // High Threshold for Frequency Detection
  PMPwrCtrl      =0x0E, // Partial Measurement Mode Power Control
  IRQ0MergeCfg   =0x0F, // IRQ0 Merge Configuration

  /* EMM STATUS REGISTERS */
  SoftReset      =0x70, // Software Reset
  EMMState0      =0x71, // EMM State 0
  EMMState1      =0x72, // EMM State 1
  EMMIntState0   =0x73, // EMM Interrupt Status 0
  EMMIntState1   =0x74, // EMM Interrupt Status 1
  EMMIntEn0      =0x75, // EMM Interrupt Enable 0
  EMMIntEn1      =0x76, // EMM Interrupt Enable 1
  LastSPIData    =0x78, // Last Read/Write SPI Value
  CRCErrStatus   =0x79, // CRC Error Status
  CRCDigest      =0x7A, // CRC Digest
  CfgRegAccEn    =0x7F, // Configure Register Access Enable

  /* LOW POWER MODE REGISTERS */
  DetectCtrl     =0x10, // Current Detect Control
  DetectTh1      =0x11, // Channel 1 Current Threshold in Detection Mode
  DetectTh2      =0x12, // Channel 2 Current Threshold in Detection Mode
  DetectTh3      =0x13, // Channel 3 Current Threshold in Detection Mode
  IDCOffsetA     =0x14, // Phase A Current DC offset
  IDCOffsetB     =0x15, // Phase B Current DC offset
  IDCOffsetC     =0x16, // Phase C Current DC offset
  UDCOffsetA     =0x17, // Voltage DC offset for Channel A
  UDCOffsetB     =0x18, // Voltage DC offset for Channel B
  UDCOffsetC     =0x19, // Voltage DC offset for Channel C
  UGainTAB       =0x1A, // Voltage Gain Temperature Compensation for Phase A/B
  UGainTC        =0x1B, // Voltage Gain Temperature Compensation for Phase C
  PhiFreqComp    =0x1C, // Phase Compensation for Frequency

  LOGIrms0       =0x20, // Current (Log Irms0) Configuration for Segment Compensation
  LOGIrms1       =0x21, // Current (Log Irms1) Configuration for Segment Compensation
  F0             =0x22, // Nominal Frequency
  T0             =0x23, // Nominal Temperature
  PhiAIrms01     =0x24, // Phase A Phase Compensation for Current Segment 0 and 1
  PhiAIrms2      =0x25, // Phase A Phase Compensation for Current Segment 2
  GainAIrms01    =0x26, // Phase A Gain Compensation for Current Segment 0 and 1
  GainAIrms2     =0x27, // Phase A Gain Compensation for Current Segment 2
  PhiBIrms01     =0x28, // Phase B Phase Compensation for Current Segment 0 and 1
  PhiBIrms2      =0x29, // Phase B Phase Compensation for Current Segment 2
  GainBIrms01    =0x2A, // Phase B Gain Compensation for Current Segment 0 and 1
  GainBIrms2     =0x2B, // Phase B Gain Compensation for Current Segment 2
  PhiCIrms01     =0x2C, // Phase C Phase Compensation for Current Segment 0 and 1
  PhiCIrms2      =0x2D, // Phase C Phase Compensation for Current Segment 2
  GainCIrms01    =0x2E, // Phase C Gain Compensation for Current Segment 0 and 1
  GainCIrms2     =0x2F, // Phase C Gain Compensation for Current Segment 2

  /* CONFIGURATION REGISTERS */
  PLconstH       =0x31, // High Word of PL_Constant
  PLconstL       =0x32, // Low Word of PL_Constant
  MMode0         =0x33, // Metering Mode Config
  MMode1         =0x34, // PGA Gain Configuration for Current Channels
  PStartTh       =0x35, // Startup Power Th (P)
  QStartTh       =0x36, // Startup Power Th (Q)
  SStartTh       =0x37, // Startup Power Th (S)
  PPhaseTh       =0x38, // Startup Power Accum Th (P)
  QPhaseTh       =0x39, // Startup Power Accum Th (Q)
  SPhaseTh       =0x3A, // Startup Power Accum Th (S)

  /* CALIBRATION REGISTERS */
  PoffsetA       =0x41, // Phase A Power Offset (P)
  QoffsetA       =0x42, // Phase A Power Offset (Q)
  PoffsetB       =0x43, // Phase B Power Offset (P)
  QoffsetB       =0x44, // Phase B Power Offset (Q)
  PoffsetC       =0x45, // Phase C Power Offset (P)
  QoffsetC       =0x46, // Phase C Power Offset (Q)
  PQGainA        =0x47, // Phase A Calibration Gain
  PhiA           =0x48, // Phase A Calibration Phase Angle
  PQGainB        =0x49, // Phase B Calibration Gain
  PhiB           =0x4A, // Phase B Calibration Phase Angle
  PQGainC        =0x4B, // Phase C Calibration Gain
  PhiC           =0x4C, // Phase C Calibration Phase Angle

  /* FUNDAMENTAL/HARMONIC ENERGY CALIBRATION REGISTERS */
  POffsetAF      =0x51, // Phase A Fundamental Active Power Offset
  POffsetBF      =0x52, // Phase B Fundamental Active Power Offset
  POffsetCF      =0x53, // Phase C Fundamental Active Power Offset
  PGainAF        =0x54, // Phase A Fundamental Calibration Gain
  PGainBF        =0x55, // Phase B Fundamental Calibration Gain
  PGainCF        =0x56, // Phase C Fundamental Calibration Gain

  /* MEASUREMENT CALIBRATION REGISTERS */
  UgainA         =0x61, // Phase A Voltage RMS Gain
  IgainA         =0x62, // Phase A Current RMS Gain
  UoffsetA       =0x63, // Phase A Voltage Offset
  IoffsetA       =0x64, // Phase A Current Offset
  UgainB         =0x65, // Phase B Voltage RMS Gain
  IgainB         =0x66, // Phase B Current RMS Gain
  UoffsetB       =0x67, // Phase B Voltage Offset
  IoffsetB       =0x68, // Phase B Current Offset
  UgainC         =0x69, // Phase C Voltage RMS Gain
  IgainC         =0x6A, // Phase C Current RMS Gain
  UoffsetC       =0x6B, // Phase C Voltage Offset
  IoffsetC       =0x6C, // Phase C Current Offset

  /* ENERGY REGISTERS */
  APenergyT      =0x80, // Total Forward Active Energy
  APenergyA      =0x81, // Phase A Forward Active Energy
  APenergyB      =0x82, // Phase B Forward Active Energy
  APenergyC      =0x83, // Phase C Forward Active Energy
  ANenergyT      =0x84, // Total Reverse Active Energy
  ANenergyA      =0x85, // Phase A Reverse Active Energy
  ANenergyB      =0x86, // Phase B Reverse Active Energy
  ANenergyC      =0x87, // Phase C Reverse Active Energy
  RPenergyT      =0x88, // Total Forward Reactive Energy
  RPenergyA      =0x89, // Phase A Forward Reactive Energy
  RPenergyB      =0x8A, // Phase B Forward Reactive Energy
  RPenergyC      =0x8B, // Phase C Forward Reactive Energy
  RNenergyT      =0x8C, // Total Reverse Reactive Energy
  RNenergyA      =0x8D, // Phase A Reverse Reactive Energy
  RNenergyB      =0x8E, // Phase B Reverse Reactive Energy
  RNenergyC      =0x8F, // Phase C Reverse Reactive Energy
  SAenergyT      =0x90, // Total (Arithmetic Sum) Apparent Energy
  SenergyA       =0x91, // Phase A Apparent Energy
  SenergyB       =0x92, // Phase B Apparent Energy
  SenergyC       =0x93, // Phase C Apparent Energy


  /* FUNDAMENTAL / HARMONIC ENERGY REGISTERS */
  APenergyTF     =0xA0, // Total Forward Active Fundamental Energy
  APenergyAF     =0xA1, // Phase A Forward Active Fundamental Energy
  APenergyBF     =0xA2, // Phase B Forward Active Fundamental Energy
  APenergyCF     =0xA3, // Phase C Forward Active Fundamental Energy
  ANenergyTF     =0xA4, // Total Reverse Fund Energy
  ANenergyAF     =0xA5, // Phase A Reverse Active Fundamental Energy
  ANenergyBF     =0xA6, // Phase B Reverse Active Fundamental Energy
  ANenergyCF     =0xA7, // Phase C Reverse Active Fundamental Energy
  APenergyTH     =0xA8, // Total Forward Active Harmonic Energy
  APenergyAH     =0xA9, // Phase A Forward Active Harmonic Energy
  APenergyBH     =0xAA, // Phase B Forward Active Harmonic Energy
  APenergyCH     =0xAB, // Phase C Forward Active Harmonic Energy
  ANenergyTH     =0xAC, // Total Reverse Active Harmonic Energy
  ANenergyAH     =0xAD, // Phase A Reverse Active Harmonic Energy
  ANenergyBH     =0xAE, // Phase B Reverse Active Harmonic Energy
  ANenergyCH     =0xAF, // Phase C Reverse Active Harmonic Energy

  /* POWER & P.F. REGISTERS */
  PmeanT         =0xB0, // Total (all-phase-sum) Active Power
  PmeanA         =0xB1, // Phase A Active Power
  PmeanB         =0xB2, // Phase B Active Power
  PmeanC         =0xB3, // Phase C Active Power
  QmeanT         =0xB4, // Total (all-phase-sum) Reactive Power
  QmeanA         =0xB5, // Phase A Reactive Power
  QmeanB         =0xB6, // Phase B Reactive Power
  QmeanC         =0xB7, // Phase C Reactive Power
  SmeanT         =0xB8, // Total (Arithmetic Sum) Apparent Power
  SmeanA         =0xB9, // Phase A Apparent Power
  SmeanB         =0xBA, // Phase B Apparent Power
  SmeanC         =0xBB, // Phase C Apparent Power
  PFmeanT        =0xBC, // Total Power Factor
  PFmeanA        =0xBD, // Phase A Power Factor
  PFmeanB        =0xBE, // Phase B Power Factor
  PFmeanC        =0xBF, // Phase C Power Factor

  PmeanTLSB      =0xC0, // Lower Word of PmeanT
  PmeanALSB      =0xC1, // Lower Word of PmeanA
  PmeanBLSB      =0xC2, // Lower Word of PmeanB
  PmeanCLSB      =0xC3, // Lower Word of PmeanC
  QmeanTLSB      =0xC4, // Lower Word of QmeanT
  QmeanALSB      =0xC5, // Lower Word of QmeanA
  QmeanBLSB      =0xC6, // Lower Word of QmeanB
  QmeanCLSB      =0xC7, // Lower Word of QmeanC
  SmeanTLSB      =0xC8, // Lower Word of SmeanT
  SmeanALSB      =0xC9, // Lower Word of SmeanA
  SmeanBLSB      =0xCA, // Lower Word of SmeanB
  SmeanCLSB      =0xCB, // Lower Word of SmeanC

  /* FUND/HARM POWER & V/I RMS REGISTERS */
  PmeanTF        =0xD0, // Total Active Fundamental Power
  PmeanAF        =0xD1, // Phase A Active Fundamental Power
  PmeanBF        =0xD2, // Phase B Active Fundamental Power
  PmeanCF        =0xD3, // Phase C Active Fundamental Power
  PmeanTH        =0xD4, // Total Active Harmonic Power
  PmeanAH        =0xD5, // Phase A Active Harmonic Power
  PmeanBH        =0xD6, // Phase B Active Harmonic Power
  PmeanCH        =0xD7, // Phase C Active Harmonic Power
  UrmsA          =0xD9, // Phase A Voltage RMS
  UrmsB          =0xDA, // Phase B Voltage RMS
  UrmsC          =0xDB, // Phase C Voltage RMS
  IrmsN          =0xDC, // N Line Calculated Current RMS
  IrmsA          =0xDD, // Phase A Current RMS
  IrmsB          =0xDE, // Phase B Current RMS
  IrmsC          =0xDF, // Phase C Current RMS

  PmeanTFLSB     =0xE0, // Lower Word of PmeanTF
  PmeanAFLSB     =0xE1, // Lower Word of PmeanAF
  PmeanBFLSB     =0xE2, // Lower Word of PmeanBF
  PmeanCFLSB     =0xE3, // Lower Word of PmeanCF
  PmeanTHLSB     =0xE4, // Lower Word of PmeanTH
  PmeanAHLSB     =0xE5, // Lower Word of PmeanAH
  PmeanBHLSB     =0xE6, // Lower Word of PmeanBH
  PmeanCHLSB     =0xE7, // Lower Word of PmeanCH
  UrmsALSB       =0xE9, // Lower Word of UrmsA
  UrmsBLSB       =0xEA, // Lower Word of UrmsB
  UrmsCLSB       =0xEB, // Lower Word of UrmsC
  IrmsALSB       =0xED, // Lower Word of IrmsA
  IrmsBLSB       =0xEE, // Lower Word of IrmsB
  IrmsCLSB       =0xEF, // Lower Word of IrmsC

  /* PEAK, FREQUENCY, ANGLE & TEMP REGISTERS*/
  UPeakA         =0xF1, // Phase A Voltage Peak
  UPeakB         =0xF2, // Phase B Voltage Peak
  UPeakC         =0xF3, // Phase C Voltage Peak
  IPeakA         =0xF5, // Phase A Current Peak
  IPeakB         =0xF6, // Phase B Current Peak
  IPeakC         =0xF7, // Phase C Current Peak
  Freq           =0xF8, // Frequency
  PAngleA        =0xF9, // Phase A Mean Phase Angle
  PAngleB        =0xFA, // Phase B Mean Phase Angle
  PAngleC        =0xFB, // Phase C Mean Phase Angle
  Temp           =0xFC, // Measured Temperature
  UangleA        =0xFD, // Phase A Voltage Phase Angle
  UangleB        =0xFE, // Phase B Voltage Phase Angle
  UangleC        =0xFF  // Phase C Voltage Phase Angle
};


class Chip {
private:
  unsigned short _cs;

  uint16_t CommEnergyIC (int RW, int r, uint16_t val);

public:
  Chip (void);
  ~Chip (void);

  int begin(int pin, uint16_t mmode0, uint16_t mmode1);

  inline uint16_t getRegister16 (int r) {
    return CommEnergyIC (1, r, 0xFFFF);
  }

  inline void setRegister16 (int r, uint16_t v) {
    CommEnergyIC (0, r, v);
  }

  inline uint32_t getRegister32 (int r) {
    // the LSB register is always at r + 0x10
    uint32_t v = getRegister16 (r);
    return v << 16 | getRegister16 (r + 0x10);
  }

  //------------------------------------------------ Calibration ---
  void getCalibration (int phase, Calibration *c);
  void setCalibration (int phase, Calibration *c);

  void calibrateUOffset (int phase);
  void calibrateIOffset (int phase);
  void calibrateUGain (int phase, double actual /* in V */);
  void calibrateIGain (int phase, double actual /* in A */);
  void calibratePQOffset (int phase);
  void calibratePQGain (int phase, double actual /* at PF=1.0, P in W */);
  void calibratePhi (int phase, double actual);
  void setPhi (int phase, uint16_t v);

private:
  void calibrateUIOffset (int r, int roffset);
  void calibrateUIGain (int r, double actual, int rg);
};

} // namespace
#endif // _ATM90E32_H
