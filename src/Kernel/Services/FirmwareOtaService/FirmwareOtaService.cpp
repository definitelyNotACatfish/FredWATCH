//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of firmewareOtaServiceClass
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: Thursday December 12th 2022 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "FirmwareOtaService.hpp"
#include "HelperLibraries/JsonLoader/JsonLoader.hpp"
#include "Kernel/Services/WifiService/WifiService.hpp"
#include "Kernel/Kernel.hpp"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::FirmwareOtaServiceClass *Kernel::FirmwareOtaServiceClass::_instance = 0;                 // Instance to 0
ArduinoOTAClass Kernel::FirmwareOtaServiceClass::_arduinoOta;                                    // Arduino OTA _instance


//==============================================================================
// Constructor
//------------------------------------------------------------------------------
Kernel::FirmwareOtaServiceClass::FirmwareOtaServiceClass()
{
  registerService(Kernel::FirmwareOtaServiceClass::loop,(char*)"FirmwareOTA Service");
}

Kernel::FirmwareOtaServiceClass::~FirmwareOtaServiceClass()
{
  unregisterService();
  FIRMWARE_OTA_SERVICE_LOG("FirmwareOTA Service: Unregistered");
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void Kernel::FirmwareOtaServiceClass::begin()
{
  JsonLoader firmwareOtaServiceJsLoader;                                          // JSON loader
  char password[32];
  uint32_t port = 0;
  bool autoRebootOnSuccess = false;
  DynamicJsonDocument config(FIRMWARE_OTA_JSON_SIZE);

  // Load JSON return if error occured
  if(!firmwareOtaServiceJsLoader.load(FIRMWARE_OTA_JSON, config))                        
  {
    FIRMWARE_OTA_SERVICE_LOG("FirmwareOTA Service: Starting server failed, could not read JSON from card");
    return;
  }

  // Copy stuff from json into local variables, if not set use default
  strncpy(password,config["password"]|FIRMWARE_OTA_SERVICE_PASSWORD,sizeof(password)-1);
  port = config["port"]|FIRMWARE_OTA_SERVICE_PORT;
  autoRebootOnSuccess = config["autoRebootOnSuccess"]|FIRMWARE_OTA_SERVICE_REBOOT;
  
  // Add OTA to mDNS
  Kernel::WifiServiceClass::getInstance()->addMdnsService("ota","udp",port,"Info","Firmware OTA server");
  
  // Configure _arduinoOta
  _arduinoOta.setMdnsEnabled(false);   // MDNS is allways false, its managed in WIFI service
  //_arduinoOta.setHostname(HalTWatch::getInstance()->WIFI_HAL->getHostname()); // Hostname must not be set, it is managed by MDNS in Wifi service
  _arduinoOta.setPassword(password);
  _arduinoOta.setRebootOnSuccess(false);
  _arduinoOta.setPort(port);

  // If reboot should happen, call kernel to reboot
  if(autoRebootOnSuccess)
  {
    _arduinoOta.onEnd([](){ 
    Kernel::getInstance()->restart();
    });
  }

  // Deallocate json loader
  firmwareOtaServiceJsLoader.unload();

  // Begin
  _arduinoOta.begin();

  FIRMWARE_OTA_SERVICE_LOG("FirmwareOTA Service: Starting server on port %u with pw \"%s\". Auto reboot: %u", port, password, autoRebootOnSuccess);
}

void Kernel::FirmwareOtaServiceClass::loop(void)
{
  _arduinoOta.handle();
}

