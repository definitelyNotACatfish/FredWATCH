//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of ServiceBaseClass
///
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: Sunday February 6nd 2022 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "ServiceBaseClass.hpp"
#include "Kernel/Services/Servicehandler.hpp"


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------


//==============================================================================
// Functions
//------------------------------------------------------------------------------
bool Kernel::ServiceBaseClass::registerService(void (*loop)(), char *Name)
{
  if(!loop) return false;                                                                                                 // IF pointer is NULL or a nullptr stop here
  id = Kernel::ServicehandlerClass::getInstance()->registerService((void (*)())loop,Name);                                // Register the service with loop and name
  return (id > 0) ? true : false;
}

void Kernel::ServiceBaseClass::unregisterService(void)
{
  Kernel::ServicehandlerClass::getInstance()->unregisterService(id);                                                      // Unregister a service
}