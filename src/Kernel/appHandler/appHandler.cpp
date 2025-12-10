//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of appHandler
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 29.01.2023$
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "appHandler.hpp"
#include "hal/HalTWatch.hpp"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::AppHandlerClass *Kernel::AppHandlerClass::_instance = 0;                           // Initialize the _instance with 0, important, that the getInstance() can create one

//==============================================================================
// Functions
//------------------------------------------------------------------------------
Kernel::AppHandlerClass::AppHandlerClass()
{
  // All apps get registered before the code starts, so set the _appList to 0, when the first time the AppHandlerClass is called
  memset(_appList,0,sizeof(_appList));

  _currentRunningAppId = 0;
  _appListCount = 0;
  _intermediateScreen = lv_obj_create(NULL);
}

int32_t Kernel::AppHandlerClass::registerApp(void (*begin)(void), void (*loop)(void), void (*stop)(void), char *description,const lv_img_dsc_t *icon)
{
  for(uint32_t g=0;g<APP_HANDLER_MAX_APPS;g++)                                            // Find a possible function slot
  {
    // If unused slot is found
    if(!_appList[g].isUsed)
    {
      strncpy(_appList[g].description,description,sizeof(_appList[g].description)-1);       // Copy description into slot, -1 to prevent overflow
      _appList[g].description[APP_HANDLER_MAX_LENGTH_DESCRIPTION-1] = 0;                   // Add a null termination at end of string to prevent an overflow
      _appList[g].icon = icon;                                                             // Save the start of the icon
      _appList[g].loop = loop;                                                             // Save loop pointer
      _appList[g].begin = begin;                                                           // Save begin pointer
      _appList[g].stop = stop;                                                             // Save stop pointer
      _appList[g].isUsed = true;                                                           // Set slot as used
      _appList[g].isActive = false;                                                        // Not currently used

      _appListCount++;                                                                     // Increase app list count

      // Log not available at this point
      //APP_HANDLER_LOG("App handler: Registered service with id: %u, \"%s\"", g, _appList[g].description);
      return g;                                                                             // Return id back
    }
  }
  // Log not available at this point
  //APP_HANDLER_LOG("App handler: Could not register service \"%s\", list is full",description);
  return -1;
}

void Kernel::AppHandlerClass::unregisterApp(uint32_t id)
{
  if(_appList[id].isUsed)                                                                 // Do only if actually used
  {
    memset(&_appList[id],0,sizeof(appListStruct));                                        // Reset entry
    APP_HANDLER_LOG("App handler: Unregistered service with id: %u, \"%s\"", id, _appList[id].description);

    if(_appListCount > 0 )
      { _appListCount--; }
  }
}

void Kernel::AppHandlerClass::begin()
{
}

void Kernel::AppHandlerClass::loop()
{
  // If used and active loop app
  if(_appList[_currentRunningAppId].isActive && _appList[_currentRunningAppId].isUsed)
  {
    // APP_HANDLER_LOG("App handler: running app id %u, \"%s\"",_currentRunningAppId,_appList[_currentRunningAppId].description);

    // Run loop if not null and _currentRunningAppId seems valid
    if(_appList[_currentRunningAppId].loop && _currentRunningAppId <= APP_HANDLER_MAX_APPS)
    {
      _appList[_currentRunningAppId].loop();                                                       // Execute function
    }
  }
}

bool Kernel::AppHandlerClass::isAppRunning(void)
{
  for(uint32_t g=0;g<APP_HANDLER_MAX_APPS;g++)                                             // Find a possible function slot
  {
    if(_appList[g].isActive && _appList[g].isUsed)                                           // If at least one is active and used, return true
    {
      return true;
    }
  }
  return false;
}

void Kernel::AppHandlerClass::startApp(uint32_t id)
{
  if((id < APP_HANDLER_MAX_APPS) && (Kernel::AppHandlerClass::getInstance()->_appList[id].isUsed))
  {
    APP_HANDLER_LOG("App handler: Starting app with id %u, \"%s\"", 
                                id, Kernel::AppHandlerClass::getInstance()->_appList[id].description);
    Kernel::AppHandlerClass::getInstance()->_currentRunningAppId = id;
  
    Kernel::AppHandlerClass::getInstance()->_appList[id].isActive = true;
    
    if(Kernel::AppHandlerClass::getInstance()->_appList[id].begin)
      { Kernel::AppHandlerClass::getInstance()->_appList[id].begin(); }
    return;
  }
  APP_HANDLER_LOG("App handler: Could not start app with id %u", id);
}

void Kernel::AppHandlerClass::stopApp(void)
{
  // Get current running app
  uint32_t id = Kernel::AppHandlerClass::getInstance()->_currentRunningAppId;

  APP_HANDLER_LOG("App handler: Stopping app with id %u, \"%s\"", id, _appList[id].description);
  _appList[id].isActive = false;

  // Intermediate screen is mandatory to avoid LVGL panicing, intermediate screen is set as active screen and app can finally free its memory
  lv_scr_load(_intermediateScreen);
  lv_disp_set_bg_color(lv_disp_get_default(), lv_color_black());

  // Run stop function of app
  if(_appList[id].stop)
  {
    _appList[id].stop();
  }
}

void Kernel::AppHandlerClass::printList(void)
{
  APP_HANDLER_LOG("Apphandler: List of installed apps:");

  // Print all installed apps
  for(uint32_t g=0;g<APP_HANDLER_MAX_APPS;g++)
  {
    if(_appList[g].isUsed)
    {
      APP_HANDLER_LOG("Apphandler: id: %u, \"%s\"", g, _appList[g].description);
    }
  }
  
  APP_HANDLER_LOG("Apphandler: ---------------------------------------------------------------");
}