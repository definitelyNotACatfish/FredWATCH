//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of RemoteControlClass
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 07.02.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "RemoteControlApp.hpp"
#include "HAL/HalTWatch.hpp"
#include "ui.h"
#include "HelperLibraries/JsonLoader/JsonLoader.hpp"


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
RemoteControlClass *RemoteControlClass::_instance = 0;                         // Instance to 0
SsdpClient ssdpClient("ir control ssdp client");


//==============================================================================
// Functions
//------------------------------------------------------------------------------
RemoteControlClass::RemoteControlClass()
{
  // WARNING do nothing other here, registering starts when classes are instanciated before the code starts
  registerApp(RemoteControlClass::begin,RemoteControlClass::loop,RemoteControlClass::stop,(char*)"TV remote control",&ui_img_remotecontrolicon_png);
}


RemoteControlClass::~RemoteControlClass()
{
  unregisterApp();
}


void RemoteControlClass::begin(void)
{
  // Init GUI here, when this function is called, the lvgl stack has been initialized before. Else it would cause a ESP reset
  // Do not use lvgl generated init, themes are not cleared and fill the RAM
  ui_remoteControlAppRoot_screen_init();
  ui_ScanUpnp_screen_init();
  lv_disp_load_scr(ui_remoteControlAppRoot);
  RemoteControlClass::getInstance()->loadSettingsFromJson();
  RemoteControlClass::getInstance()->_loopStateMachine = idle;

  ssdpClient.setScanTime(2000);
  ssdpClient.begin();

  REMOTE_CONTROL_LOG("TV Remote App: begin");
}


void RemoteControlClass::loop(void)
{
  switch(RemoteControlClass::getInstance()->_loopStateMachine)
  {
    case idle:
    default:

    break;


    case scanSsdp:
      if(!ssdpClient.startDiscovery())
      {
        RemoteControlClass::getInstance()->_loopStateMachine = idle;
        REMOTE_CONTROL_LOG("TV Remote App: SSDP scan failed");
        break;
      }
      RemoteControlClass::getInstance()->_loopStateMachine = scanWait;
      lv_obj_clear_flag(ui_scanWaitPanel, LV_OBJ_FLAG_HIDDEN);
      REMOTE_CONTROL_LOG("TV Remote App: SSDP scan triggered");
    break;


    case scanWait:
      if(!ssdpClient.isDiscoveryRunning() && ssdpClient.areDiscoveryResultsReady())
      {
        RemoteControlClass::getInstance()->_loopStateMachine = scanResult;
      }
    break;


    case scanResult:
      char entry[514];
      lv_dropdown_clear_options(ui_foundTvsDropdown);
      for(uint32_t device=0, listPosition=0; ssdpClient.foundDevices[device].Server != nullptr; device++)
      {
        if(strstr(ssdpClient.foundDevices[device].Server, "Samsung") != nullptr)
        {
          strncpy(entry, ssdpClient.foundDevices[device].BaseAddress, sizeof(entry));
          strncat(entry, " - ", sizeof(entry) - strlen(entry));
          strncat(entry, ssdpClient.foundDevices[device].FriendlyName, sizeof(entry) - strlen(entry));
          lv_dropdown_add_option(ui_foundTvsDropdown, entry, listPosition++);
          REMOTE_CONTROL_LOG("TV Remote App: Found tv \"%s\"", entry);
        }
      }
      lv_obj_add_flag(ui_scanWaitPanel, LV_OBJ_FLAG_HIDDEN);
      RemoteControlClass::getInstance()->_loopStateMachine = idle;
      REMOTE_CONTROL_LOG("TV Remote App: SSDP scan finished");
    break;
  }
}


void RemoteControlClass::stop(void)
{
  lv_obj_del(ui_ScanUpnp);
  lv_obj_del(ui_remoteControlAppRoot);
  REMOTE_CONTROL_LOG("TV Remote App: stop"); 
}


bool RemoteControlClass::loadSettingsFromJson(void)
{
  JsonLoader remoteControlJSON;                                                 // JSON loader helper
  DynamicJsonDocument config(REMOTE_CONTROL_JSON_BUFFER_SIZE);

  if(!remoteControlJSON.load(REMOTE_CONTROL_CONFIG,config))
  {
    REMOTE_CONTROL_LOG("TV Remote App: Could not load config JSON");
    return false;                        
  }

  // Copy remote tv address into variable
  _remoteTvAddress = config["remoteTvAddress"]|"";

  REMOTE_CONTROL_LOG("TV Remote App: Loaded _remoteTvAddress \"%s\"", _remoteTvAddress.c_str());

  // Free the memory afterwards
  remoteControlJSON.unload();
  return true;
}


bool RemoteControlClass::saveSettingsToJson(void)
{
  JsonLoader remoteControlJSON;                                                 // JSON loader helper
  DynamicJsonDocument config(REMOTE_CONTROL_JSON_BUFFER_SIZE);

  if(!remoteControlJSON.load(REMOTE_CONTROL_CONFIG,config))
  {
    REMOTE_CONTROL_LOG("TV Remote App: Could not load config JSON");
    return false;                        
  }

  // Copy remote tv address into variable
  config["remoteTvAddress"] = _remoteTvAddress;

  if(!remoteControlJSON.save(config))
  {
    REMOTE_CONTROL_LOG("TV Remote App: Could not save config JSON");
    return false;                        
  }

  REMOTE_CONTROL_LOG("TV Remote App: Saved settings");

  // Free the memory afterwards
  remoteControlJSON.unload();
  return true;
}


bool RemoteControlClass::updateRemoteTvAddress(String remoteTvAddress)
{
  _remoteTvAddress = remoteTvAddress;
  if(!saveSettingsToJson())
  {
      REMOTE_CONTROL_LOG("TV Remote App: Couldn't save TV to JSON");
      return false;
  }
  REMOTE_CONTROL_LOG("TV Remote App: Saving new TV to JSON");
  return true;
}