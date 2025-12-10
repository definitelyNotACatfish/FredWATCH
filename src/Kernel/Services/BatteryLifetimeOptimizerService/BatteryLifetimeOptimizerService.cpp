//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of BatteryLifetimeOptimizerServiceClass
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 11.02.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "BatteryLifetimeOptimizerService.hpp"
#include "ArduinoJson.h"
#include "HelperLibraries/JsonLoader/JsonLoader.hpp"


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::BatteryLifetimeOptimizerServiceClass *Kernel::BatteryLifetimeOptimizerServiceClass::_instance = 0;

//==============================================================================
// Constructor
//------------------------------------------------------------------------------
Kernel::BatteryLifetimeOptimizerServiceClass::BatteryLifetimeOptimizerServiceClass()
{
  registerService(Kernel::BatteryLifetimeOptimizerServiceClass::loop,(char*)"Battery lifetime optimizer");
}

Kernel::BatteryLifetimeOptimizerServiceClass::~BatteryLifetimeOptimizerServiceClass()
{
  unregisterService();
  BATTERY_LIFETIME_OPTIMIZER_SERVICE_LOG("Battery lifetime optimizer: Unregistered");
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void Kernel::BatteryLifetimeOptimizerServiceClass::begin(void)
{  
  JsonLoader batteryLifetimeOptimizerJsonLoader;
  DynamicJsonDocument config(BATTERY_LIFETIME_OPTIMIZER_SERVICE_JSON_SIZE);

  if(!batteryLifetimeOptimizerJsonLoader.load(BATTERY_LIFETIME_OPTIMIZER_SERVICE_JSON, config)) 
  {
    BATTERY_LIFETIME_OPTIMIZER_SERVICE_LOG("Battery lifetime optimizer: Could not load JSON file to read settings");
    return;                        
  }

  _enabled = config["enabled"] | BATTERY_LIFETIME_OPTIMIZER_SERVICE_ENABLED;
  _maximumChargePercent = config["maximumChargePercent"] | BATTERY_LIFETIME_OPTIMIZER_SERVICE_MAXIMUM_CHARGE;
  _maximumDischargePercent = config["maximumDischargePercent"] | BATTERY_LIFETIME_OPTIMIZER_SERVICE_MAXIMUM_DISCHARGE;

  batteryLifetimeOptimizerJsonLoader.unload();
  
  BATTERY_LIFETIME_OPTIMIZER_SERVICE_LOG("Battery lifetime optimizer: Begin watching. Max charge: %u %%, max discharge: %u %%, enabled: %u", 
                _maximumChargePercent, 
                _maximumDischargePercent, 
                _enabled);
}

void Kernel::BatteryLifetimeOptimizerServiceClass::loop(void)
{
  static uint32_t lastSecondLoopExecuted = 0;
  static bool isChargingEnabled = false;

  if(HalTWatch::getInstance()->currentRtcTimestamp.second() != lastSecondLoopExecuted 
    && Kernel::BatteryLifetimeOptimizerServiceClass::getInstance()->_enabled)
  {
      lastSecondLoopExecuted = HalTWatch::getInstance()->currentRtcTimestamp.second();

      int actualBatterySoC = HalTWatch::getInstance()->power.getBattPercentage();
      if(actualBatterySoC < 0)
      {
        BATTERY_LIFETIME_OPTIMIZER_SERVICE_LOG("Battery lifetime optimizer: Could not read actual battery value");
        return;
      }

      isChargingEnabled = HalTWatch::getInstance()->power.isChargeingEnable();

      if((actualBatterySoC >= Kernel::BatteryLifetimeOptimizerServiceClass::getInstance()->_maximumChargePercent)
         && isChargingEnabled)
      {
        BATTERY_LIFETIME_OPTIMIZER_SERVICE_LOG("Battery lifetime optimizer: Battery charge %u && >= %u && maximum allowed, disable charging",
          actualBatterySoC,
          Kernel::BatteryLifetimeOptimizerServiceClass::getInstance()->_maximumChargePercent);
        
        HalTWatch::getInstance()->power.enableChargeing(false);
      }

      if((actualBatterySoC <= Kernel::BatteryLifetimeOptimizerServiceClass::getInstance()->_maximumChargePercent) 
          && !isChargingEnabled)
      {
        BATTERY_LIFETIME_OPTIMIZER_SERVICE_LOG("Battery lifetime optimizer: Battery discharged to %u, enable charging", actualBatterySoC);
        HalTWatch::getInstance()->power.enableChargeing(true);
      }

      if(actualBatterySoC <= Kernel::BatteryLifetimeOptimizerServiceClass::getInstance()->_maximumDischargePercent
        && HalTWatch::getInstance()->power.isBatteryConnect())
      {
        BATTERY_LIFETIME_OPTIMIZER_SERVICE_LOG("Battery lifetime optimizer: Battery discharged to %u, shutting down watch", actualBatterySoC);
        Kernel::getInstance()->shutdown();
      }
  }
}
