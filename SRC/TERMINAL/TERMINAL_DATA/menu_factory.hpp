#pragma once
#include "Config.hpp" 
#include "settings_eep.hpp"
#include "version.hpp"

namespace menu_alias {
  using vt   = EVarType;
  using o    = CMenuNavigation::MenuNode;
  using nm   = CMenuNavigation::ENodeMode;
}

// таблица переводов (масштабируемая)
static const struct {
    const char* INDICATION[G_CONST::Nlang]     = {"ИНДИКАЦИЯ",       "INDICATION",       "IНДИКАЦIЯ"   };
    const char* SETTINGS[G_CONST::Nlang]       = {"УСТАВКИ",         "SETPOINT",         "УСТАВКИ"     };
    const char* PARAMS[G_CONST::Nlang]         = {"ПАРАМЕТРЫ",       "PARAMETERS",       "ПАРАМЕТРИ"   };
    const char* SETTING_UP[G_CONST::Nlang]     = {"НАСТРОЙКА",       "SETTING UP",       "НАЛАШТУВАННЯ"};
    const char* CLOCK_SETUP[G_CONST::Nlang]    = {"УСТАНОВКА ЧАСОВ", "CLOCK SETUP",      "ГОДИННИК"    };
    const char* INFO[G_CONST::Nlang]           = {"ИНФОРМАЦИЯ",      "INFO",             "IНФОРМАЦIЯ"};
    const char* LANGUAGE[G_CONST::Nlang]       = {"ЯЗЫК",            "LANGUAGE",         "МОВА"        };  
} Mn;


//--- Фабрика дерева меню ---
/*
  Структура узла:

  { "Name", {children}, &var, un, cd, p, vt, nm, min, max }

  un - размерност
  cd - коэффициент отображения
  p  - точность
  vt - тип переменной
  nm - тип узла
*/
inline std::vector<menu_alias::o> MENU_Factory(CPROCESS& rProcess, CEEPSettings& rSet, CRTC& rRTC ) {
                                                   
  auto& set = rSet.getSettings();  
  using namespace menu_alias;  
  unsigned short l = set.Language - 1;                          // Установка языка отображения согласно уставке 
  enum Precision : unsigned char { p0, p1, p2, p3, p4 };        // количество знаков после запятой p4->0.0001 
  constexpr float cd  =  1.0f;
 
  std::vector<o> MENU = {
  o(Mn.INDICATION[l],{
      o("Current data:", {}, rProcess.getPointerRES(),  "",     cd, p0, vt::text,   nm::In1V),
      o::Dual("Alarm-1",     &set.RAlarm1,              "kOhm", cd, p0, vt::ushort,
              "Alarm-2",     &set.RAlarm2,              "kOhm", cd, p0, vt::ushort, nm::In2V),
      o::Dual("P5",          rProcess.getPointerP5(),   "V",    cd, p1, vt::vfloat,
              "N5",          rProcess.getPointerN5(),   "V",    cd, p1, vt::vfloat, nm::In2V),
      o("Control 40V",   {}, rProcess.getPointerC40(),  "b",    cd, p0, vt::vbool,  nm::In1V),
#ifdef U_CHANNEL      
      o("U DC-NET",      {}, rProcess.getPointerUd_V(), "V",    cd, p0, vt::vfloat, nm::In1V),
#endif 
      o("Date-Time",     {}, rProcess.getPointerDT(),  "",     cd, p0, vt::text,   nm::In1V),}),
  o(Mn.SETTINGS[l],{
      o(Mn.PARAMS[l],{
          o("Alarm1",  {}, &set.RAlarm1,     "kOhm", cd, p0, vt::ushort, nm::Ed1V, 0, 500  ),
          o("Alarm2",  {}, &set.RAlarm2,     "kOhm", cd, p0, vt::ushort, nm::Ed1V, 0, 500  ),
#ifdef OUT_4_20          
          o("20mA->R", {}, &set.Rmax_20mA,   "kOhm", cd, p0, vt::ushort, nm::Ed1V, 0, 2000 ),
          o("Ramp 20mA", {}, &set.Ramp_20mA, "b",    cd, p0, vt::vbool,  nm::Ed1V, 0, 1 ),
#endif          
      }),
      o(Mn.SETTING_UP[l],{
          o(      "RTadd",{},&set.RTadd,                       "kOhm",   cd, p4, vt::vfloat, nm::Ed1V, 0, 200000 ),
#ifdef U_CHANNEL        
          o::Dual("Ud",      rProcess.getPointerUd_V(),        "V",      cd, p2, vt::vfloat,
                  "k-Ud",    &set.k_Ud,                         "",      cd, p4, vt::vfloat, nm::IE2V, 0, 100   ),
#endif         
          o::Dual("R-ch1",   rProcess.getPointerR1(),          "kOhm",   cd, p2, vt::vfloat,
                  "k-ch1",   &set.k_ch1,                       "",       cd, p3, vt::vfloat, nm::IE2V,   0.1f, 100 ),
          o::Dual("R-ch2",   rProcess.getPointerR2(),          "kOhm",   cd, p2, vt::vfloat,
                  "k-ch2",   &set.k_ch2,                        "",      cd, p3, vt::vfloat, nm::IE2V,   0.1f, 100 ),
          o::Dual("R-ch3",   rProcess.getPointerR3(),          "kOhm",   cd, p2, vt::vfloat,
                  "k-ch3",   &set.k_ch3,                        "",      cd, p3, vt::vfloat, nm::IE2V,   0.1f, 100 ),
          o::Dual("R-ch2",   rProcess.getPointerR2(),          "kOhm",   cd, p2, vt::vfloat,
                  "corCh2",  &set.k_cor_ch2,                    "",      cd, p3, vt::vfloat, nm::IE2V,   0.01f, 1.0f ),
          o::Dual("R-ch3",   rProcess.getPointerR3(),          "kOhm",   cd, p2, vt::vfloat,
                  "corCh3",  &set.k_cor_ch3,                    "",      cd, p3, vt::vfloat, nm::IE2V,   0.01f, 1.0f ),
#ifdef U_CHANNEL             
          o::Dual("Ud",      rProcess.getPointerUd_d(),        "d",      cd, p0, vt::sshort,
                  "shift",   &set.shift_Ud,                    "d",      cd, p0, vt::sshort, nm::IE2V, -100, 100   ),
          o::Dual("ch1",     rProcess.getPointerCh1_4_shift(), "d",      cd, p0, vt::sshort,
                  "shift",   &set.shift_ch1,                   "d",      cd, p0, vt::sshort, nm::IE2V, -100, 100   ),
          o::Dual("ch2",     rProcess.getPointerCh2_4_shift(), "d",      cd, p0, vt::sshort,
                  "shift",   &set.shift_ch2,                   "d",      cd, p0, vt::sshort, nm::IE2V, -100, 100   ),
          o::Dual("ch3",     rProcess.getPointerCh3_4_shift(), "d",      cd, p0, vt::sshort,
                  "shift",   &set.shift_ch3,                   "d",      cd, p0, vt::sshort, nm::IE2V, -100, 100   ),
          o("comp dUd",{},   &set.comp_dUd,                    "b",      cd, p0, vt::vbool,  nm::Ed1V, 0, 1   ),
#endif       
      }),
#ifdef OUT_4_20 
      o("TEST 4...20",{
          o("Test",    {}, rProcess.getPointerTest_4_20(),   "b",    cd, p0, vt::vbool,  nm::Ed1V, 0, 1  ),
          o("R test",  {}, rProcess.getPointerRTest_4_20(),  "kOhm", cd, p0, vt::ushort, nm::Ed1V, 0,   10000  ),}),
#endif
#ifdef MB_RS485
      o("MB-RS-485",{
          o("Slave address",    {}, &set.AddressRTU, "", cd, p0, vt::ushort, nm::Ed1V, 1, 247  ),
          o("Baud 9600-115200", {}, &set.Baud_rate,  "", cd, p0, vt::ushort, nm::Ed1V, 1,   5  ),}), 
#endif
#ifdef UDP_SERVER
      o("MB-TCP/IP",{
          o("IP:",{
            o("ip-3",    {}, &set.ip3,   "", cd, p0, vt::ushort, nm::Ed1V, 0, 255  ),
            o("ip-2",    {}, &set.ip2,   "", cd, p0, vt::ushort, nm::Ed1V, 0, 255  ),
            o("ip-1",    {}, &set.ip1,   "", cd, p0, vt::ushort, nm::Ed1V, 0, 255  ),
            o("ip-0",    {}, &set.ip0,   "", cd, p0, vt::ushort, nm::Ed1V, 0, 255  ),}), 
          o("Slave address",{
            o("Address",    {}, &set.AddressTCP, "", cd, p0, vt::ushort, nm::Ed1V, 1, 247  ),}),}),
#endif
      o(Mn.CLOCK_SETUP[l],{
          o("Year:",        {}, &rRTC.DateTimeForSet.year,  "", cd, p0, vt::ushort, nm::Ed1V, 26, 99),
          o("Month:",       {}, &rRTC.DateTimeForSet.month, "", cd, p0, vt::ushort, nm::Ed1V,  1, 12),
          o("Day:",         {}, &rRTC.DateTimeForSet.day,   "", cd, p0, vt::ushort, nm::Ed1V,  1, 31),
          o("Hour:",        {}, &rRTC.DateTimeForSet.hour,  "", cd, p0, vt::ushort, nm::Ed1V,  0, 23),
          o("Minute:",      {}, &rRTC.DateTimeForSet.minute,"", cd, p0, vt::ushort, nm::Ed1V,  0, 60),
          o("SET",          {}, &rRTC.set_date_time,        "", cd, p0, vt::vbool,  nm::Ed1V,  0, 1),}),
      o(Mn.LANGUAGE[l],{
          o("Language:", {}, &set.Language,"", 1, p0, vt::ushort, nm::Ed1V, 1, G_CONST::Nlang),}),}),
  o(Mn.INFO[l],{
      o("Description:", {}, static_cast<void*>(const_cast<char*>(BuildInfo::Description)), "", cd, p0,vt::text, nm::In1V),      
      o("Commit Date:", {}, static_cast<void*>(const_cast<char*>(BuildInfo::CommitDate)),  "", cd, p0,vt::text, nm::In1V),
      o("Build Date:",  {}, static_cast<void*>(const_cast<char*>(BuildInfo::BuildDate)),   "", cd, p0,vt::text, nm::In1V),
  })};
  
  return MENU;
}
