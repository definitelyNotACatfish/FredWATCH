//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of AppBaseClass
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 29.01.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "hal/HalTWatch.hpp"
#include "AppBaseClass.hpp"
#include "Kernel/appHandler/appHandler.hpp"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------


//==============================================================================
// Functions
//------------------------------------------------------------------------------
bool AppBaseClass::registerApp(void (*begin)(void), void (*loop)(), void (*stop)(), char *name, const lv_img_dsc_t *icon)
{
  if(loop == nullptr || begin == nullptr || stop == nullptr)
    { return false; }
  
  id = Kernel::AppHandlerClass::getInstance()->registerApp((void (*)(void))begin, (void (*)())loop, (void (*)())stop, name, icon);       // Register the app with loop and name
  return (id >= 0) ? true : false;
}

void AppBaseClass::unregisterApp(void)
{
  Kernel::AppHandlerClass::getInstance()->unregisterApp(id);                                                    // Unregister a service
}