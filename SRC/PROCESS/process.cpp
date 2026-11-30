#include "process.hpp" 
#include "Config.hpp" 
#include <math.h>

CPROCESS::CPROCESS(CADC& rAdc, CEEPSettings& rSet, CModbusDataProxy& rModbusData, COUT_4_20& rCOUT_4_20, CRTC& rRTC, CEVENT_LOG& rEventLog) :   
  rAdc(rAdc), rSet(rSet), rModbusData(rModbusData), rCOUT_4_20(rCOUT_4_20), rRTC(rRTC), rEventLog(rEventLog) {   
  prev_TC0_Phase = SysT::TC(); 
  phases = EPhases::PhaseP;
  wait_number = WAIT_NUMBER;
  pause_counter = 0;
  clr_bs();
  bsWork(State::ON);
  bsNormRange(State::ON);
  prevUStatus = UStatus.all;
  
  start_test();
}

void CPROCESS::step() {
  
  dTrsPhase = SysT::TC() - prev_TC0_Phase; 
  
  switch (phases) {
  case EPhases::PhaseP:
    if(UStatus.sWork) LampReadyOn();
    if(dTrsPhase > MEAS_PAUSED) { prev_TC0_Phase = SysT::TC(); wait(); } 
    break;   
  case EPhases::MeasP:
    LampReadyOff();
    if(dTrsPhase > MEAS_PAUSED) { prev_TC0_Phase = SysT::TC(); conv_data(); }    
    break; 
  case EPhases::PhaseN:
    if(UStatus.sWork) LampReadyOn();
    if(dTrsPhase > MEAS_PAUSED) { prev_TC0_Phase = SysT::TC(); wait(); } 
    break;   
  case EPhases::MeasN:
    LampReadyOff();
    if(dTrsPhase > MEAS_PAUSED) { prev_TC0_Phase = SysT::TC(); conv_data(); }    
    break;
  }
  
  rRTC.update_now();                  // Обновление экземпляра структуы SDateTime данными из RTC
  auto now = rRTC.get_now();    
  snprintf(date_time, sizeof(date_time), "%02u.%02u.%02u %02u:%02u", now.day, now.month, now.year, now.hour, now.minute);   
  
  update_modbus_data(); // Обновление данных для MoBus (F03, F04), запись по F06

#ifdef OUT_4_20   
  // Обновление 4...20мА
  if(test_4_20){
    rCOUT_4_20.update(R_Test);  
  }else{
    rCOUT_4_20.update(static_cast<unsigned short>(R + 0.5f));
  }
#endif
  
}

void CPROCESS::wait() {
  switch (phases) {
  case EPhases::PhaseP:   
    if(++pause_counter > wait_number) {
      clear_data();
      phases = EPhases::MeasP;
    }
    break; 
  case EPhases::PhaseN:  
    if(++pause_counter > wait_number) {
      clear_data();
      phases = EPhases::MeasN;
    }
    break; 
  case EPhases::MeasP:
  case EPhases::MeasN:
    break;
  }
}

void CPROCESS::conv_data() {
  switch (phases) {
  case EPhases::MeasP:   
    conv_adc();
    sum_data();
    //ch_1.sumILeak += rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::ILeak1));
    //ch_2.sumILeak += rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::ILeak2));
    //ch_3.sumILeak += rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::ILeak3)); 
    //ILeak1[pause_counter] = rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::ILeak1));
    //ILeak2[pause_counter] = rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::ILeak2));
    //ILeak3[pause_counter] = rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::ILeak3)); 
    //Ud[pause_counter]     = rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::Ud));
    //sumUd += rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::Ud));
    //sumP5V += rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::P5V));
    //sumN5V += rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::N5V));
 //   if(pause_counter < N_AVR_5V){
 //     P5V[pause_counter] = rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::P5V));
 //     N5V[pause_counter] = rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::N5V));
 //   }
       
    

    
    if(UStatus.sFault) { LampAlarm1On(); LampAlarm2On(); }
    
    if(++pause_counter > N_AVR - 1) {
      pause_counter = 0;
      CP40V_PN = get_С_P40V();
      Positive_phase_On();
      calc_avr();
      phases = EPhases::PhaseN;
      if(UStatus.sFault) { LampAlarm1Off(); LampAlarm2Off(); }
    }
    break; 
  case EPhases::MeasN:  
    conv_adc();
    sum_data();
    //ch_1.sumILeak += rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::ILeak1));
    //ch_2.sumILeak += rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::ILeak2));
    //ch_3.sumILeak += rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::ILeak3));
    //ILeak1[pause_counter] = rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::ILeak1)); 
    //ILeak2[pause_counter] = rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::ILeak2));
    //ILeak3[pause_counter] = rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::ILeak3));
    //Ud[pause_counter]     = rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::Ud));
    //sumUd += rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::Ud));
    //sumP5V += rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::P5V));
    //sumN5V += rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::N5V));
 //   if(pause_counter < N_AVR_5V){
 //     P5V[pause_counter] = rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::P5V));
 //     N5V[pause_counter] = rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::N5V));
 //   }
    

    
    if(UStatus.sFault) { LampAlarm1On(); LampAlarm2On(); }
    
    if(++pause_counter > N_AVR - 1) {
      pause_counter = 0;
      CP40V_PN = get_С_P40V();
      Negative_phase_On();    
      calc_avr();
      phases = EPhases::PhaseP;
      if(UStatus.sFault) { LampAlarm1Off(); LampAlarm2Off(); }
    }
    break; 
  case EPhases::PhaseP:
  case EPhases::PhaseN:
    break;
  }
}


void CPROCESS::calc_avr() { 
  //signed int ud = 0;
  //signed int ileak1 = 0;
//  signed int ileak2 = 0;
//  signed int ileak3 = 0;
//  signed int p5v = 0;
//  signed int n5v = 0;
  switch (phases) {
  case EPhases::MeasP:
    polarity = POL_POS; //'U';
    //for(unsigned short n = 0; n < N_AVR; n++) {
    //  ileak1 += ILeak1[n];
    //  ileak2 += ILeak2[n];
    //  ileak3 += ILeak3[n];
    //  ud += Ud[n];
    //}
//    for(unsigned short n = 0; n < N_AVR_5V; n++) {
//      p5v += P5V[n];
//      n5v += N5V[n];
//    }   
    ch_1.ILeakP_avr = static_cast<float>(ch_1.sumILeak) / N_AVR;
    ch_2.ILeakP_avr = static_cast<float>(ch_2.sumILeak) / N_AVR;
    ch_3.ILeakP_avr = static_cast<float>(ch_3.sumILeak) / N_AVR; 
    UdP_avr = static_cast<float>(sumUd) / N_AVR;
    P5V_avr = static_cast<float>(sumP5V) / N_AVR;
    N5V_avr = static_cast<float>(sumN5V) / N_AVR;
    break; 
  case EPhases::MeasN:
    polarity = POL_NEG; //0xCF - 'П';
    //for(unsigned short n = 0; n < N_AVR; n++) {     
      //ileak1 += ILeak1[n];
      //ileak2 += ILeak2[n];
      //ileak3 += ILeak3[n];
      //ud += Ud[n];
    //}
 //   for(unsigned short n = 0; n < N_AVR_5V; n++) {
 //     p5v += P5V[n];
 //     n5v += N5V[n];
 //   }
    ch_1.ILeakN_avr = static_cast<float>(ch_1.sumILeak) / N_AVR;
    ch_2.ILeakN_avr = static_cast<float>(ch_2.sumILeak) / N_AVR;
    ch_3.ILeakN_avr = static_cast<float>(ch_3.sumILeak) / N_AVR;
    UdN_avr = static_cast<float>(sumUd) / N_AVR;
    P5V_avr = static_cast<float>(sumP5V) / N_AVR;
    N5V_avr = static_cast<float>(sumN5V) / N_AVR; 
    
    first_meas_full = true; 
    
    break; 
  case EPhases::PhaseP:
  case EPhases::PhaseN:
    break;
  }
  
  if(!first_meas_full) return;
  if(!start_log) { start_log = true; rEventLog.clear_log(); }
  
  P5_avr_V = K_P5 * P5V_avr;
  N5_avr_V = (K_N5 * N5V_avr) - (3 * P5_avr_V);
  
  if(P5_avr_V < P5_MIN) bsFaultP5(State::ON);
  else bsFaultP5(State::OFF);
 
  if(N5_avr_V > N5_MIN) bsFaultN5(State::ON);
  else bsFaultN5(State::OFF);
  
  //if(!CP40V_PN) bsFaultV40(State::ON);
  //else bsFaultV40(State::OFF);
  
  if(UStatus.sFaultP5 || UStatus.sFaultN5 || UStatus.sFaultS40) {
    bsWork(State::OFF);
    bsFault(State::ON);
  }
  else {
    bsWork(State::ON);
    bsFault(State::OFF);
  }  
 
  if(UStatus.sWork) {
    
    float dIL1 = (ch_1.ILeakN_avr > ch_1.ILeakP_avr) ? (ch_1.ILeakN_avr - ch_1.ILeakP_avr) : 0.1f;
    float dIL2 = (ch_2.ILeakN_avr > ch_2.ILeakP_avr) ? (ch_2.ILeakN_avr - ch_2.ILeakP_avr) : 0.1f;
    float dIL3 = (ch_3.ILeakN_avr > ch_3.ILeakP_avr) ? (ch_3.ILeakN_avr - ch_3.ILeakP_avr) : 0.1f;
    
    float Ucor1 = 1; 
    float Ucor2 = 1; 
    float Ucor3 = 1;
#ifdef U_CHANNEL    
    float pIL1 = ILeak1N_avr + ILeak1P_avr - 4095 + rSet.getSettings().shift_ch1;    
    float pIL2 = ILeak2N_avr + ILeak2P_avr - 4095 + rSet.getSettings().shift_ch2;
    float pIL3 = ILeak3N_avr + ILeak3P_avr - 4095 + rSet.getSettings().shift_ch3; 
    
    ch_1._4_shift = static_cast<signed short>(round(pIL1 / 2.0f)); 
    ch_2._4_shift = static_cast<signed short>(round(pIL2 / 2.0f));  
    ch_3._4_shift = static_cast<signed short>(round(pIL3 / 2.0f));   
    
    Ud_avr_d = lroundf((UdN_avr + UdP_avr) / 2.0f ) + rSet.getSettings().shift_Ud;
    Ud_avr_V = ((UdN_avr + UdP_avr + 2.0f * rSet.getSettings().shift_Ud) / 2.0f) * rSet.getSettings().k_Ud;
    
    float dUd = UdN_avr - UdP_avr;
    float pUd = UdN_avr + UdP_avr;
    
    Ucor1 = 1 - ((pIL1 * dUd) / ((pIL1 * dUd) - (dIL1 * pUd)));
    Ucor2 = 1 - ((pIL2 * dUd) / ((pIL2 * dUd) - (dIL2 * pUd)));
    Ucor3 = 1 - ((pIL3 * dUd) / ((pIL3 * dUd) - (dIL3 * pUd)));
    
    if(!rSet.getSettings().comp_dUd)  { Ucor1 = 1; Ucor2 = 1; Ucor3 = 1;}
#endif 
   
    //bool top_ch1 = false;
    //bool top_ch2 = false;
    //bool top_ch3 = false;
    
    //if(((ILeak1N_avr > d_max) || (ILeak1P_avr > d_max)) || ((ILeak1N_avr < d_min) || (ILeak1P_avr < d_min))) { top_ch1 = true; }
    //if(((ILeak2N_avr > d_max) || (ILeak2P_avr > d_max)) || ((ILeak2N_avr < d_min) || (ILeak2P_avr < d_min))) { top_ch2 = true; }
    //if(((ILeak3N_avr > d_max) || (ILeak3P_avr > d_max)) || ((ILeak3N_avr < d_min) || (ILeak3P_avr < d_min))) { top_ch3 = true; }
    
    bool top_ch1 = is_saturated(ch_1.ILeakP_avr, ch_1.ILeakN_avr);
    bool top_ch2 = is_saturated(ch_2.ILeakP_avr, ch_2.ILeakN_avr);
    bool top_ch3 = is_saturated(ch_3.ILeakP_avr, ch_3.ILeakN_avr);
    
    ch_1.R = (((rSet.getSettings().k_ch1 * ((2 * u * Ucor1))) / dIL1) - ((RT + rSet.getSettings().RTadd) / 2.0f) - Rs);
    ch_2.R = (((rSet.getSettings().k_ch2 * ((2 * u * Ucor2))) / dIL2) - ((RT + rSet.getSettings().RTadd) / 2.0f) - Rs);
    ch_3.R = (((rSet.getSettings().k_ch3 * ((2 * u * Ucor3))) / dIL3) - ((RT + rSet.getSettings().RTadd) / 2.0f) - Rs);  
 
    // Из за биений на больших токах (при КЗ) R может оказаться немного меньше ((RTadd/2)-Rs) и стать меньше нуля
    if(ch_1.R < 0) ch_1.R = 0;
    if(ch_2.R < 0) ch_2.R = 0;
    if(ch_3.R < 0) ch_3.R = 0;
    
    float r;
    
    //if(!top_ch3)        {r = ch_3.R; N_ch  = '3';}
    //else if(!top_ch2)   {r = ch_2.R; N_ch  = '2';}
    //else if(!top_ch1)   {r = ch_1.R; N_ch  = '1';}
    //else                {r = 0;      N_ch  = '-';}
    
    
    if(!top_ch2)        {r = ch_2.R; N_ch  = '2';}
    else if(!top_ch1)   {r = ch_1.R; N_ch  = '1';}
    else                {r = 0;      N_ch  = '-';}
    
    if(r < 1.0f) { r = 0; }
    
    char r_buf[10];
    if((r > Rmax)) { 
      R = Rmax;
      bsMoreMax(State::ON);
      bsNormRange(State::OFF);
      snprintf(r_buf, sizeof(r_buf), "R>%uk", Rmax);
      SaveEvent(CEVENT_LOG::EEvent::MoreMax);
    } else {  
      R = round(r);
      bsMoreMax(State::OFF);
      bsLessMin(State::OFF);
      bsNormRange(State::ON);
      
      if(R == 0) {
        snprintf(r_buf, sizeof(r_buf), "SHORT");       
      }else {
        snprintf(r_buf, sizeof(r_buf), "R=%uk", R);
      } 
      SaveEvent(CEVENT_LOG::EEvent::NormRange);
    }
    
    rRTC.update_now();
    auto now = rRTC.get_now();
    snprintf(RES, sizeof(RES), "%-7s %c%c %02u:%02u", 
             r_buf, 
             N_ch, 
             polarity, 
             now.hour, 
             now.minute);    
    
    unsigned short gis = gis_const;
    if(R > range) gis = static_cast<unsigned short>(((gis_percent * R) / 100.0f) + 0.5f);
    
    if( R < rSet.getSettings().RAlarm1) {
      LampAlarm1On();
      RelAlarm1On();
      bsAlarm1(State::ON);    
      SaveEvent(CEVENT_LOG::EEvent::Alarm1_On);
    } else if(R > (rSet.getSettings().RAlarm1 + gis)) {
      LampAlarm1Off();
      RelAlarm1Off();
      bsAlarm1(State::OFF);
      SaveEvent(CEVENT_LOG::EEvent::Alarm1_Off);
    }
    if( R < rSet.getSettings().RAlarm2) {
      LampAlarm2On();
      RelAlarm2On();
      bsAlarm2(State::ON);
      SaveEvent(CEVENT_LOG::EEvent::Alarm2_On);
    } else if(R > (rSet.getSettings().RAlarm2 + gis)) {
      LampAlarm2Off();
      RelAlarm2Off();
      bsAlarm2(State::OFF);
      SaveEvent(CEVENT_LOG::EEvent::Alarm2_Off);
    }
    CPROCESS::FaultLedOff();
  } else if(UStatus.sFault) { 
    R = 0;
    RelAlarm1Off();
    RelAlarm2Off();
    RelReadyOff();
    LampAlarm1Off();
    LampAlarm2Off();
    LampReadyOff();
    CPROCESS::FaultLedOn();
    SaveEvent(CEVENT_LOG::EEvent::Fault_On);
    
    if(UStatus.sFaultP5) {
      snprintf(RES, sizeof(RES), "   FAULT P5     ");    
    }else if(UStatus.sFaultN5) {
      snprintf(RES, sizeof(RES), "   FAULT N5     ");   
    }else if(UStatus.sFaultS40) {
      snprintf(RES, sizeof(RES), "   FAULT P50    ");   
    }
  } 
  
}

bool CPROCESS::is_saturated(float p, float n){
  return p > d_max || n > d_max || p < d_min || n < d_min;
}

void CPROCESS::sum_data(){
  ch_1.sumILeak += rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::ILeak1));
  ch_2.sumILeak += rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::ILeak2));
  ch_3.sumILeak += rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::ILeak3)); 
  sumUd += rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::Ud));
  sumP5V += rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::P5V));
  sumN5V += rAdc.getData(static_cast<unsigned char>(CADC::EADC_NameCh::N5V));
}

void CPROCESS::clear_data(){
  pause_counter = 0;   
  ch_1.sumILeak = 0;
  ch_2.sumILeak = 0;
  ch_3.sumILeak = 0;
  sumUd = 0;
  sumP5V = 0;
  sumN5V = 0;
}

void CPROCESS::SaveEvent(CEVENT_LOG::EEvent event) {
  if((prevUStatus != UStatus.all) & start_log) {
    prevUStatus = UStatus.all;
    rEventLog.save_event(event);
  }  
}

void CPROCESS::conv_adc() {
  rAdc.conv_tnf({     
    
    static_cast<unsigned char>(CADC::EADC_NameCh::ILeak1), 
    static_cast<unsigned char>(CADC::EADC_NameCh::ILeak2),
    static_cast<unsigned char>(CADC::EADC_NameCh::ILeak3),
    static_cast<unsigned char>(CADC::EADC_NameCh::Ud),
    static_cast<unsigned char>(CADC::EADC_NameCh::P5V),
    static_cast<unsigned char>(CADC::EADC_NameCh::N5V)
      
  });  
}

void CPROCESS::start_test() { 
  CPROCESS::LampReadyOn();
#ifdef TEST_REL  
  RelAlarm1On();
#endif
  Pause_us(500000); 
  CPROCESS::LampReadyOff();  
  RelAlarm1Off();
  
  CPROCESS::LampAlarm1On();
#ifdef TEST_REL  
  RelAlarm2On();
#endif
  Pause_us(500000);
  CPROCESS::LampAlarm1Off();
  RelAlarm2Off();
  
  CPROCESS::LampAlarm2On(); 
#ifdef TEST_REL  
  RelReadyOn();
#endif
  Pause_us(500000);
  CPROCESS::LampAlarm2Off();
  RelReadyOff();
  
  Pause_us(500000);
  RelReadyOn();
}

void CPROCESS::update_modbus_data() {
  //--- Обновление данных для MoBus (F03, F04), запись по F06 ---
  if(rModbusData.getInstance().isDirty) {
    rModbusData.getInstance().isDirty = false;
    rSet.getSettings().RAlarm1 = rModbusData.getInstance().registers[CModbusDataProxy::RegAlarm1].value;
    rSet.getSettings().RAlarm2 = rModbusData.getInstance().registers[CModbusDataProxy::RegAlarm2].value;
  } 
  if(rModbusData.getInstance().registers[CModbusDataProxy::RegSaveEEP].value == CModbusDataProxy::SaveCode) {
    rModbusData.getInstance().registers[CModbusDataProxy::RegSaveEEP].value = 0;
    rSet.saveSettings();
  } 
  rModbusData.getInstance().registers[CModbusDataProxy::RegStatus].value = UStatus.all;
  rModbusData.getInstance().registers[CModbusDataProxy::RegR].value      = static_cast<unsigned short>(R + 0.5f);
  rModbusData.getInstance().registers[CModbusDataProxy::RegAlarm1].value = rSet.getSettings().RAlarm1;
  rModbusData.getInstance().registers[CModbusDataProxy::RegAlarm2].value = rSet.getSettings().RAlarm2; 
}
