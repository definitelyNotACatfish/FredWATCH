//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of StepcounterAppClass
///
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 24.02.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "stepcounterApp.hpp"
#include "ui.h"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
StepcounterAppClass *StepcounterAppClass::_instance = 0;                               // Instance to 0

//==============================================================================
// Constructor
//------------------------------------------------------------------------------
StepcounterAppClass::StepcounterAppClass()
{
  // WARNING do nothing other here, registering starts when classes are instanciated before the code starts
  registerApp(StepcounterAppClass::begin,StepcounterAppClass::loop,StepcounterAppClass::stop,(char*)"Schrittezähler",&ui_img_step_png);
}

StepcounterAppClass::~StepcounterAppClass()
{
  unregisterApp();
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void StepcounterAppClass::begin(void)
{
  // Init GUI here, when this function is called, the lvgl stack has been initialized before. Else it would cause a ESP reset
  // Do not use lvgl generated init, themes are not cleared and fill the RAM
  ui_stepcounterApp_screen_init();
  lv_disp_load_scr(ui_stepcounterApp);

  lv_event_t dummyEvent;
  loadDaysFromDropdown(&dummyEvent);
  
  STEPCOUNTER_APP_LOG("Stepcounter App: begin");
}

void StepcounterAppClass::loop(void)
{
}

void StepcounterAppClass::stop(void)
{
  lv_obj_del(ui_stepcounterApp);
  STEPCOUNTER_APP_LOG("Stepcounter App: stop"); 
}
