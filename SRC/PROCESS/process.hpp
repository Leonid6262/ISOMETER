#pragma once 
#include "bool_name.hpp"
#include "settings_eep.hpp"
#include "controllerDMA.hpp"
#include "adc.hpp"
#include "mb_rtu_slave.hpp" 
#include "mbDataProxy.hpp"
#include "out_4_20mA.hpp"
#include "pause_us.hpp"
#include "rtc.hpp"
#include "PeripheralsInit.hpp"
#include "event_log.hpp"

class CPROCESS {
  
public:  
  CPROCESS(CADC&, CEEPSettings&, CModbusDataProxy&, COUT_4_20&, CRTC&, CEVENT_LOG&);
  CModbusDataProxy& rModbusData;
  COUT_4_20& rCOUT_4_20;
  CEEPSettings& rSet;
  CADC& rAdc;
  CRTC& rRTC;
  CEVENT_LOG& rEventLog;
  
  inline float*          getPointerR1()      { return &ch_1.R;          }
  inline float*          getPointerR2()      { return &ch_2.R;          }
  inline float*          getPointerR3()      { return &ch_3.R;          }
  inline float*          getPointerUd_V()    { return &Ud_avr_V;        }
  inline signed short*   getPointerUd_d()    { return &Ud_avr_d;        }
  inline char*           getPointerDT()      { return date_time;        }
  inline char*           getPointerRES()     { return RES;              }
  inline float*          getPointerP5()      { return &P5_avr_V;        }
  inline float*          getPointerN5()      { return &N5_avr_V;        }
  inline bool*           getPointerC40()     { return &CP40V_PN;        }
  inline bool*           getPointerTest_4_20()      { return &test_4_20;     }
  inline signed short*   getPointerCh1_4_shift()    { return &ch_1._4_shift; }
  inline signed short*   getPointerCh2_4_shift()    { return &ch_2._4_shift; }
  inline signed short*   getPointerCh3_4_shift()    { return &ch_3._4_shift; }
  inline unsigned short* getPointerRTest_4_20()     { return &R_Test;        }

  static inline void FaultLedOn()  { P::G1->CLR  = (1UL << bg::B_LampFault); } 
  static inline void FaultLedOff() { P::G1->SET  = (1UL << bg::B_LampFault); }
  
  static inline bool get_С_P40V()    { return !(((P::G0->PIN) & (1UL << bg::C_P40)) != 0); }
  static inline bool get_Port_SBY()  { return !(((P::G0->PIN) & (1UL << bg::DIN_SBY)) != 0); }
  
  static inline void LampReadyOn()    { P::G1->CLR = (1UL << bg::B_LampReady);  }
  static inline void LampReadyOff()   { P::G1->SET = (1UL << bg::B_LampReady);  }
  static inline void LampAlarm1On()   { P::G1->CLR = (1UL << bg::B_LampAlarm1); }
  static inline void LampAlarm1Off()  { P::G1->SET = (1UL << bg::B_LampAlarm1); }
  static inline void LampAlarm2On()   { P::G1->CLR = (1UL << bg::B_LampAlarm2); }
  static inline void LampAlarm2Off()  { P::G1->SET = (1UL << bg::B_LampAlarm2); }
  
  static inline void RelReadyOn()     { P::G1->SET = (1UL << bg::B_RelReady); }
  static inline void RelReadyOff()    { P::G1->CLR = (1UL << bg::B_RelReady); }
  
  static constexpr unsigned short Rmax = 9999; // [кОм]

  unsigned int prev_TC0_Phase;
  
  // --- Статус ---
  union {
    unsigned short all;
    struct {
      unsigned char sWork      : 1; // Работа
      unsigned char sFault     : 1; // Неисправность
      unsigned char sLessMin   : 1; // R менише Rmin
      unsigned char sMoreMax   : 1; // R больше Rmax
      unsigned char sNormRange : 1; // R в диапазоне измерений
      unsigned char sAlarm1    : 1; // Alarm1
      unsigned char sAlarm2    : 1; // Alarm2
      unsigned char sFaultP5   : 1; // +5V
      unsigned char sFaultN5   : 1; // -5V
      unsigned char sFaultS40  : 1; // +/- 40V
      unsigned char sSBY       : 1; // SBY
    };
  } UStatus;
  
  unsigned short prevUStatus;
  
  // Установка/сброс битов статуса
  void bsWork(State state)      { UStatus.sWork      = static_cast<unsigned char>(state); }
  void bsFault(State state)     { UStatus.sFault     = static_cast<unsigned char>(state); }
  void bsLessMin(State state)   { UStatus.sLessMin   = static_cast<unsigned char>(state); }
  void bsMoreMax(State state)   { UStatus.sMoreMax   = static_cast<unsigned char>(state); }
  void bsNormRange(State state) { UStatus.sNormRange = static_cast<unsigned char>(state); }
  void bsAlarm1(State state)    { UStatus.sAlarm1    = static_cast<unsigned char>(state); }
  void bsAlarm2(State state)    { UStatus.sAlarm2    = static_cast<unsigned char>(state); }
  void bsFaultP5(State state)   { UStatus.sFaultP5   = static_cast<unsigned char>(state); }
  void bsFaultN5(State state)   { UStatus.sFaultN5   = static_cast<unsigned char>(state); }
  void bsFaultV40(State state)  { UStatus.sFaultS40  = static_cast<unsigned char>(state); }
  void bsSBY(State state)       { UStatus.sSBY       = static_cast<unsigned char>(state); }
  void clr_bs()                 { UStatus.all  = 0; }
  
  void start_test();
  void step();
  
  unsigned short R;
  unsigned short R_Test = 0;
  
  signed short Ud_avr_d;
  float Ud_avr_V;
  float P5_avr_V;
  float N5_avr_V;
  
private:

  unsigned int dTrsPhase;
  bool start_log = false;
  bool first_meas_full = false;
  
  static inline void Negative_phase_On()     { P::G1->CLR = (1UL << bg::B_TP); Pause_us(5); P::G1->SET = (1UL << bg::B_TN); }
  static inline void Positive_phase_On()     { P::G1->CLR = (1UL << bg::B_TN); Pause_us(5); P::G1->SET = (1UL << bg::B_TP); }
  static inline void phase_Off()             { P::G1->CLR = (1UL << bg::B_TN);              P::G1->CLR = (1UL << bg::B_TP); }
  
  static inline void RelAlarm1On()     { P::G1->SET = (1UL << bg::B_RelAlarm1); }
  static inline void RelAlarm1Off()    { P::G1->CLR = (1UL << bg::B_RelAlarm1); }
  static inline void RelAlarm2On()     { P::G1->SET = (1UL << bg::B_RelAlarm2); }
  static inline void RelAlarm2Off()    { P::G1->CLR = (1UL << bg::B_RelAlarm2); }
  static inline void RelSBYOn()        { P::G2->SET = (1UL << bg::B_RelSBY);    }
  static inline void RelSBYOff()       { P::G2->CLR = (1UL << bg::B_RelSBY);    }
  
  static constexpr float P5_MIN  =  4.5;    // [V]
  static constexpr float N5_MIN  = -4.5;    // [V]
  
  static constexpr unsigned short MEAS_PAUSED  = 8000;    // 0.8ms - пауза между выборками
  static constexpr unsigned short WAIT_NUMBER  = 5000;    // Время заряда - 0.8ms * 5000 = 4s
  static constexpr unsigned short N_AVR        = 500;     // Количество выборок. 0.8ms * 500 = 400ms
  
  static constexpr unsigned short gis_const    = 2;       // 2kOhm - гитерезис 1-го диапазона 
  static constexpr unsigned short range        = 50;      // 50kOhm - 1-й диапазон от 0 до range
  static constexpr unsigned short gis_percent  = 15;      // 15% - гитерезис 2-го диапазона (от range_1 и выше) 

  static constexpr unsigned short d_max        = 3890;    // дискрет считающихся насыщеним
  static constexpr unsigned short d_min        = 205;     // дискрет считающихся насыщеним
  static constexpr unsigned short ch1_dL_min_100k  = 5;       // дискрет дельты при Rдоп=100к
  static constexpr unsigned short ch2_dL_min_100k  = 30;      // дискрет дельты при Rдоп=100к
  static constexpr unsigned short ch3_dL_min_100k  = 150;     // дискрет дельты при Rдоп=100к
  
  //С учётом Uop=3V и делителя 10к/10к -> (3V * 2) / 4095 = 0.0014652015
  static constexpr float K_P5 = 0.0014652015f;  
  //С учётом Uop=3V и делителя 10к/30к между +5V и -5V -> (3V * 4) / 4095 = 0.0029304029
  static constexpr float K_N5 = 0.0029304029f;
  
  static constexpr float u      = 40000.0f;               // u [mV]
  static constexpr float RT     = 51.0f + 5.1f + 5.1f;    // RT [kOhm]
  static constexpr float Rs     = 1.0f;                   // R шунта [kOhm]
  
  static constexpr unsigned short Ud_min     = 10; // [V]
  static constexpr unsigned short gis_Ud_min =  5; // [V]
  
  static constexpr char POL_POS = 'U';
  static constexpr char POL_NEG = static_cast<char>(0xCF); // Символ "П"

  unsigned short pause_counter;
  unsigned short wait_number;
  char date_time[G_CONST::disp_l + 1];
  char RES[G_CONST::disp_l + 1];
  char polarity;
  char N_ch;
  
  bool CP40V_PN = true;
  bool test_4_20 = false;
   
  enum class EPhases {
    PhaseP,
    MeasP,
    PhaseN,
    MeasN
  };
  
  EPhases phases;
  
  void conv_adc();
  void wait();
  void conv_data();
  void calc_avr();
  bool is_saturated(float, float);
  void clear_data();
  void sum_data();
  
  void update_modbus_data();
  void SaveEvent(CEVENT_LOG::EEvent);
    
  signed int sumUd;
  signed int sumP5V;
  signed int sumN5V;
  
  float UdP_avr;
  float UdN_avr;
  
  float P5V_avr; 
  float N5V_avr;
  
  struct SChannel {   
    signed int sumILeak;   
    float ILeakP_avr;
    float ILeakN_avr;   
    float R;    
    signed short _4_shift;
    bool up_limit = false;
  };
  
  SChannel ch_1;
  SChannel ch_2;
  SChannel ch_3;
  
  bool mode_no_ucor = true;
  

};
