//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of CalculatorAppClass
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 07.06.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "calculatorApp.hpp"
#include "HAL/HalTWatch.hpp"
#include "ui.h"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
CalculatorAppClass *CalculatorAppClass::_instance = 0;                               // Instance to 0


//==============================================================================
// Constructor
//------------------------------------------------------------------------------
CalculatorAppClass::CalculatorAppClass()
{
  // WARNING do nothing other here, registering starts when classes are instanciated before the code starts
  registerApp(CalculatorAppClass::beginApp,CalculatorAppClass::loopApp,CalculatorAppClass::stopApp,(char*)"Taschenrechner",&ui_img_calculator_png);
}

CalculatorAppClass::~CalculatorAppClass()
{
  unregisterApp();
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void CalculatorAppClass::beginApp(void)
{
  // Init GUI here, when this function is called, the lvgl stack has been initialized before. Else it would cause a ESP reset
  // Do not use lvgl generated init, themes are not cleared and fill the RAM
  ui_calcAppRoot_screen_init();
  ui____initial_actions0 = lv_obj_create(NULL);
  lv_obj_add_event_cb(ui____initial_actions0, ui_event____initial_actions0, LV_EVENT_ALL, NULL);

  lv_disp_load_scr(ui____initial_actions0);
  lv_disp_load_scr(ui_calcAppRoot);
  lv_obj_del(ui____initial_actions0);
  
  CALCULATOR_APP_LOG("Calculator App: begin");
}

void CalculatorAppClass::loopApp(void)
{ 
}

void CalculatorAppClass::stopApp(void)
{
  lv_obj_del(ui_calcAppRoot);
  CALCULATOR_APP_LOG("Calculator App: stop"); 
}
