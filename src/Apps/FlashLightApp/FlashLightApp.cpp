//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of flashLight
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 03.02.2022 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "FlashLightApp.hpp"
#include "HAL/HalTWatch.hpp"
#include "ui.h"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
FlashLightAppClass *FlashLightAppClass::_instance = 0;                               // Instance to 0

HalTWatch *flashLightHal = HalTWatch::getInstance();                   // HAL

//==============================================================================
// Constructor
//------------------------------------------------------------------------------
FlashLightAppClass::FlashLightAppClass()
{
  // WARNING do nothing other here, registering starts when classes are instanciated before the code starts
  registerApp(FlashLightAppClass::begin,FlashLightAppClass::loop,FlashLightAppClass::stop,(char*)"Taschenlampe",&ui_img_flashlight_png);
}

FlashLightAppClass::~FlashLightAppClass()
{
  unregisterApp();
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void FlashLightAppClass::begin(void)
{
  // Init GUI here, when this function is called, the lvgl stack has been initialized before. Else it would cause a ESP reset
  // Do not use lvgl generated init, themes are not cleared and fill the RAM
  ui_flashLight_screen_init();
  lv_disp_load_scr(ui_flashLight);
  // Save old brightness for later
  FlashLightAppClass::getInstance()->oldBrightness = lv_slider_get_value(ui_sliderBrightness);

  FLASHLIGHT_APP_LOG("Flash light: begin");
}

void FlashLightAppClass::loop(void)
{
  static uint32_t lastSecond=0;

  if(lastSecond != flashLightHal->currentRtcTimestamp.second())
  {
    lastSecond = flashLightHal->currentRtcTimestamp.second();
    
    // Print battery in percent
    lv_label_set_text_fmt(ui_labelBattery,"Batterie: %3u%%",flashLightHal->power.getBattPercentage());
    // FLASHLIGHT_APP_LOG("Flash light: loop");
  } 
}

void FlashLightAppClass::stop(void)
{
  // Set old brightness
	flashLightHal->setBacklightIntensity(FlashLightAppClass::getInstance()->oldBrightness);
  
  lv_obj_del(ui_flashLight);
  FLASHLIGHT_APP_LOG("Flash light: stop");
}
