//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of TouchPadTesterAppClass
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 03.03.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "TouchpadTesterApp.hpp"
#include "ui.h"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
TouchPadTesterAppClass *TouchPadTesterAppClass::_instance = 0;                               // Instance to 0


//==============================================================================
// Constructor
//------------------------------------------------------------------------------
TouchPadTesterAppClass::TouchPadTesterAppClass()
{
  // WARNING do nothing other here, registering starts when classes are instanciated before the code starts
  registerApp(TouchPadTesterAppClass::begin,TouchPadTesterAppClass::loop,TouchPadTesterAppClass::stop,(char*)"Touchtester",&ui_img_pencil_png);
}

TouchPadTesterAppClass::~TouchPadTesterAppClass()
{
  unregisterApp();
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void TouchPadTesterAppClass::begin(void)
{
  // Init GUI here, when this function is called, the lvgl stack has been initialized before. Else it would cause a ESP reset
  // Do not use lvgl generated init, themes are not cleared and fill the RAM
  ui_touchPadTesterApp_screen_init();
  lv_disp_load_scr(ui_touchPadTesterApp);
  TOUCH_PAD_TESTER_APP_LOG("Touchtester: begin");
}

void TouchPadTesterAppClass::loop(void)
{
  // static uint32_t lastSecond=0;

  // if(lastSecond != testAppHal->currentRtcTimestamp.second())
  // {
  //   lastSecond = testAppHal->currentRtcTimestamp.second();
  //   TOUCH_PAD_TESTER_APP_LOG("Touchtester: loop");
  // } 
}

void TouchPadTesterAppClass::stop(void)
{
  lv_obj_del(ui_touchPadTesterApp);
  TOUCH_PAD_TESTER_APP_LOG("Touchtester: stop"); 
}
