//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of BatteryAppClass
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 03.02.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "BatteryApp.hpp"
#include "HAL/HalTWatch.hpp"
#include "ui.h"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
BatteryAppClass *BatteryAppClass::_instance = 0;                               // Instance to 0


//==============================================================================
// Constructor
//------------------------------------------------------------------------------
BatteryAppClass::BatteryAppClass()
{
  // WARNING do nothing other here, registering starts when classes are instanciated before the code starts
  registerApp(BatteryAppClass::begin,BatteryAppClass::loop,BatteryAppClass::stop,(char*)"Batterie",&ui_img_batterysymbol_png);
}

BatteryAppClass::~BatteryAppClass()
{
  unregisterApp();
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void BatteryAppClass::begin(void)
{
  // Init GUI here, when this function is called, the lvgl stack has been initialized before. Else it would cause a ESP reset
  // Do not use lvgl generated init, themes are not cleared and fill the RAM
  ui_batteryApp_screen_init();
  lv_disp_load_scr(ui_batteryApp);
  _instance->_lastSecond = 0;
  BATTERY_APP_LOG("Batterie App: begin");
}

void BatteryAppClass::loop(void)
{
  if(_instance->_lastSecond != HalTWatch::getInstance()->currentRtcTimestamp.second())
  {
    _instance->_lastSecond = HalTWatch::getInstance()->currentRtcTimestamp.second();

    lv_label_set_text_fmt(ui_labelChargingLevel,"Ladezustand: #00ff00 %3u %%#",HalTWatch::getInstance()->power.getBattPercentage());
    lv_label_set_text_fmt(ui_labelBatteryVoltage,"Vbat: #00ff00 %4.0f mV#",HalTWatch::getInstance()->power.getBattVoltage());
    lv_label_set_text_fmt(ui_labelBatteryChargeCurrent,"Ilade: #00ff00 %3.0f mA#",HalTWatch::getInstance()->power.getBattChargeCurrent());
    lv_label_set_text_fmt(ui_labelBatteryDischargeCurrent,"Ientlade: #00ff00 %3.0f mA#",HalTWatch::getInstance()->power.getBattDischargeCurrent());
    lv_label_set_text_fmt(ui_labelBatteryTemp,"Tbat: #00ff00 %2.1f °C#",HalTWatch::getInstance()->power.getTemp());
    lv_label_set_text_fmt(ui_labelIsCharging,"Lädt: #00ff00 %s#",HalTWatch::getInstance()->power.isChargeing()?"wahr":"falsch");

    lv_label_set_text_fmt(ui_labelChargingVoltage,"Vusb: #00ff00 %1.3f V#",HalTWatch::getInstance()->power.getVbusVoltage()/1000.0);
    lv_label_set_text_fmt(ui_labelChargingCurrent,"Iusb: #00ff00 %3.0f mA#",HalTWatch::getInstance()->power.getVbusCurrent());
    lv_label_set_text_fmt(ui_labelChargerConnected,"Verbunden: #00ff00 %s#",HalTWatch::getInstance()->power.isVBUSPlug()?"wahr":"falsch");

    lv_obj_set_height(ui_ImageBatteryFilling,HalTWatch::getInstance()->power.getBattPercentage() * 111 / 100);

    // BATTERY_APP_LOG("Batterie App: loop");
  } 
}

void BatteryAppClass::stop(void)
{
  // Delete GUI
  lv_obj_del(ui_batteryApp);
  BATTERY_APP_LOG("Batterie App: stop"); 
}
