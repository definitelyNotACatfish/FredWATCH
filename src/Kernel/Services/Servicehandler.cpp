//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of Servicehandler
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: Wednesday February 2nd 2022 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Servicehandler.hpp"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::ServicehandlerClass *Kernel::ServicehandlerClass::_instance = 0;                       // Initialize the _instance with 0, important, that the getInstance() can create one


//==============================================================================
// Functions
//------------------------------------------------------------------------------
Kernel::ServicehandlerClass::ServicehandlerClass()
{
  // Default values
  _registeredServiceCount = 0;

  // Unregister every service slot
  for(uint32_t g=0; g < SERVICEHANDLER_MAX_SERVICES; g++)
  {
    _servicelist[g].isUsed = false;                                                         // Mark as unusd
    _servicelist[g].loop = nullptr;                                                         // Remove function ptr
    memset(_servicelist[g].description,0,SERVICEHANDLER_MAX_LENGHT_DESCRIPTION);            // Reset description
  }
}

int32_t Kernel::ServicehandlerClass::registerService(void (*loop)(void), char *description)
{
  for(uint32_t g=0;g<SERVICEHANDLER_MAX_SERVICES;g++)                                          // Find a possible function slot
  {
    if(!_servicelist[g].isUsed)
    {
      strncpy(_servicelist[g].description,description,sizeof(_servicelist[g].description)-1);  // Copy description into slot, -1 to prevent overflow
      _servicelist[g].description[SERVICEHANDLER_MAX_LENGHT_DESCRIPTION-1] = 0;                // Add a null termination at end of string to prevent an overflow
      _servicelist[g].loop = loop;                                                             // Save loop pointer
      _servicelist[g].isUsed = true;                                                          // Set slot as used

      SERVICEHANDLER_LOG("Servicehandler: Registered service with id: %u, \"%s\"", g, _servicelist[g].description);

      _registeredServiceCount++;                                                             // Increment registered service count
      return g;                                                                             // Return id back
    }
  }
  SERVICEHANDLER_LOG("Servicehandler: Could not register service \"%s\", list is full",description);
  return -1;
}

void Kernel::ServicehandlerClass::unregisterService(uint32_t id)
{
  if(_servicelist[id].isUsed)                                                                // Do only if actually used
  {
    _servicelist[id].isUsed = false;                                                         // Mark as unusd
    _servicelist[id].loop = nullptr;                                                         // Remove function ptr
    memset(_servicelist[id].description,0,SERVICEHANDLER_MAX_LENGHT_DESCRIPTION);            // Reset description
    SERVICEHANDLER_LOG("Servicehandler: Unregistered service with id: %u, \"%s\"", id, _servicelist[id].description);

    // Decrement if neccessary, but dont underflow
    _registeredServiceCount = _registeredServiceCount == 0 ? 0 : _registeredServiceCount - 1; // Increment registered service count
    return;
  }
  SERVICEHANDLER_LOG("Servicehandler: Unregistered service for id: %u not neccessary", id);
}

void Kernel::ServicehandlerClass::loop()
{
  for(uint32_t g=0; g<SERVICEHANDLER_MAX_SERVICES; g++)                                       // Find a possible function slot
  {
    if(_servicelist[g].isUsed)
    {
      _servicelist[g].loop();                                                                // Execute function
    }
  }
}

bool Kernel::ServicehandlerClass::getServiceDescriptionById(uint32_t id, char *dst)       // Returns the description of a service by id, true = ok, error = empty or not found
{
  SERVICEHANDLER_LOG("Servicehandler: get_service_description_by_id id:%u", id);
  SERVICEHANDLER_FLUSH();
  if (id > (SERVICEHANDLER_MAX_SERVICES-1)) return false;                                 // Prevent from overrun

  if(_servicelist[id].isUsed)                                                            // If used
  {
    strcpy(dst, _servicelist[id].description);                                            // Copy description in return char
    return true;
  }
  strcpy(dst, "");                                                                        // else return false and set return char to ""
  return false;
}