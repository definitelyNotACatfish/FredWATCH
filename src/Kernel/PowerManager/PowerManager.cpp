//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of PowerManagerClass
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Header: c:\Users\FKSN\Desktop\ESP32_Smart_Watch\ESPSmartWatch\src\powerManager\PowerManagerClass.cpp $
// $Author: FKSN $
// $Change: $
// $DateTime: Friday August 27th 2021 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include <Arduino.h>
#include "PowerManager.hpp"
#include "HAL/HalTWatch.hpp"
#include "Kernel/Services/WifiService/WifiService.hpp"
#include "Kernel/Services/BluetoothService/BluetoothService.hpp"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::PowerManagerClass *Kernel::PowerManagerClass::_instance = 0;                  // Initialize the _instance with 0, important, that the getInstance() can create one
HalTWatch *HAL_Watch = HalTWatch::getInstance();                                      // Global Class for the HAL of the watch


//==============================================================================
// Functions
//------------------------------------------------------------------------------


//////////////////////////////////////////////
// begin
//////////////////////////////////////////////
void Kernel::PowerManagerClass::begin()
{
  // Reset perhipheral struct array
  memset(_peripherals,0,sizeof(_peripherals));
  memset(_functionsBeforeSleep,0,sizeof(_functionsBeforeSleep));
  memset(_functionsAfterSleep,0,sizeof(_functionsAfterSleep));
}

//////////////////////////////////////////////
// loop()
//////////////////////////////////////////////
void Kernel::PowerManagerClass::loop()
{
    // for (size_t i = 0; i < POWER_MANAGER_NUMBER_OF_PER; i++)
    // {
    //     LOG("POWER MANAGER: %u, used: %u, ready: %u",i,_peripherals[i].subscribers ,_peripherals[i].isReady);
    // }

    // Before going to sleep, allow to execute of functions
    if(_peripherals[POWER_MANAGER_ESP_ACTIVE].subscribers == 0)
    {
        // Loop all functions, which are registers to execute before sleep
        loop_functionsBeforeSleep();
    }

    // Check state of Backlight
    if(_peripherals[POWER_MANAGER_PER_BACKLIGHT].subscribers > 0)
    {
        if(_peripherals[POWER_MANAGER_PER_BACKLIGHT].isReady==false)                          // If peripheral is already ready, skip activation
        {
            PM_LOG("POWER MANAGER: Turn on Backlight");
            _peripherals[POWER_MANAGER_PER_BACKLIGHT].isReady = HAL_Watch->setBacklight(true);
            _peripherals[POWER_MANAGER_PER_BACKLIGHT].isActive = true;
        }
    }
    else
    {
        if(_peripherals[POWER_MANAGER_PER_BACKLIGHT].isReady)                                       // If peripheral is already turned off, skip
        {
            PM_LOG("POWER MANAGER: Turn off Backlight");
            _peripherals[POWER_MANAGER_PER_BACKLIGHT].isReady = !HAL_Watch->setBacklight(false);  // invert return value, because a successful turn off returns true
            _peripherals[POWER_MANAGER_PER_BACKLIGHT].isActive = false;
        }
    }

    // Check state of Display/touch
    if(_peripherals[POWER_MANAGER_PER_DISP_TOUCH].subscribers > 0)
    {
        if(_peripherals[POWER_MANAGER_PER_DISP_TOUCH].isReady==false)                               // If peripheral is already ready, skip activation
        {
            PM_LOG("POWER MANAGER: Turn on Display/Touch");
            _peripherals[POWER_MANAGER_PER_DISP_TOUCH].isReady = HAL_Watch->switchDisplay(true);
            _peripherals[POWER_MANAGER_PER_DISP_TOUCH].isActive = true;
        }
    }
    else
    {
        if(_peripherals[POWER_MANAGER_PER_DISP_TOUCH].isReady)                                    // If peripheral is already turned off, skip
        {
            PM_LOG("POWER MANAGER: Turn off Display/Touch");
            _peripherals[POWER_MANAGER_PER_DISP_TOUCH].isReady = !HAL_Watch->switchDisplay(false);  // invert return value, because a successful turn off returns true
            _peripherals[POWER_MANAGER_PER_DISP_TOUCH].isActive = false;
        }
    }

    // Check state of GPS
    if(_peripherals[POWER_MANAGER_PER_GPS].subscribers > 0)
    {
        if(_peripherals[POWER_MANAGER_PER_GPS].isReady==false)                                            // If peripheral is already ready, skip activation
        {
            if(_peripherals[POWER_MANAGER_PER_GPS].currently_active > 0)                                   // If someone already wants gps data, start in acive mode
            {
                _peripherals[POWER_MANAGER_PER_GPS].isReady = HAL_Watch->switchGps(true,true);           // Turn on GPS
                _peripherals[POWER_MANAGER_PER_GPS].isActive = true;
                PM_LOG("POWER MANAGER: Turn on GPS in active mode");
            }
            else
            {
                _peripherals[POWER_MANAGER_PER_GPS].isReady = HAL_Watch->switchGps(true,false);          // Turn on GPS but in standby mode
                _peripherals[POWER_MANAGER_PER_GPS].isActive = false;
                PM_LOG("POWER MANAGER: Turn on GPS in standby mode");
            }
        }
        else    // If already ready but want to go from standby to currently_active or vice versa
        {
            if(_peripherals[POWER_MANAGER_PER_GPS].currently_active > 0)                                   // If someone already wants gps data, start in acive mode
            {
                if (_peripherals[POWER_MANAGER_PER_GPS].isActive == false)                                // Only toggle once
                {
                    HAL_Watch->wakeupGps(true);                                                                // Wakeup GPS
                    _peripherals[POWER_MANAGER_PER_GPS].isActive = true;
                    PM_LOG("POWER MANAGER: Toggle GPS in active mode");
                }
            }
            else
            {
                if (_peripherals[POWER_MANAGER_PER_GPS].isActive == true)                                // Only toggle once
                {
                    HAL_Watch->wakeupGps(false);                                                              // Standby GPS
                    _peripherals[POWER_MANAGER_PER_GPS].isActive = false;
                    PM_LOG("POWER MANAGER: Toggle GPS in standby mode");
                }
            }
        }
    }
    else
    {
        if(_peripherals[POWER_MANAGER_PER_GPS].isReady)                                                   // If peripheral is already turned off, skip
        {
            PM_LOG("POWER MANAGER: Turn off GPS");
            _peripherals[POWER_MANAGER_PER_GPS].isReady = !HAL_Watch->switchGps(false,false);            // invert return value, because a successful turn off returns true
            _peripherals[POWER_MANAGER_PER_GPS].isActive = false;
        }
    }

    // Check state of WIFI
    if(_peripherals[POWER_MANAGER_ESP_WIFI].subscribers > 0)
    {
        if(_peripherals[POWER_MANAGER_ESP_WIFI].isReady==false)                                            // If peripheral is already ready, skip activation
        {
            if(_peripherals[POWER_MANAGER_ESP_WIFI].currently_active > 0)                                   // If someone already wants WIFI data, start in acive mode
            {
                _peripherals[POWER_MANAGER_ESP_WIFI].isReady = Kernel::WifiServiceClass::getInstance()->setMode(WIFI_MODE_STA);           // Turn on WIFI
                _peripherals[POWER_MANAGER_ESP_WIFI].isActive = true;
                PM_LOG("POWER MANAGER: Turn on WIFI in active mode");
            }
            else
            {
                _peripherals[POWER_MANAGER_ESP_WIFI].isReady = Kernel::WifiServiceClass::getInstance()->setMode(WIFI_MODE_NULL);          // Turn on WIFI but in standby mode
                _peripherals[POWER_MANAGER_ESP_WIFI].isActive = false; 
                PM_LOG("POWER MANAGER: Turn on WIFI in standby mode");
            }
        }
        else    // If already ready but want to go from standby to currently_active or vice versa
        {
            if(_peripherals[POWER_MANAGER_ESP_WIFI].currently_active > 0)                                   // If someone already wants WIFI data, start in acive mode
            {
                if (_peripherals[POWER_MANAGER_ESP_WIFI].isActive == false)                                // Only toggle once
                {
                    Kernel::WifiServiceClass::getInstance()->setMode(WIFI_MODE_STA);                     // Wakeup WIFI
                    _peripherals[POWER_MANAGER_ESP_WIFI].isActive = true;
                    PM_LOG("POWER MANAGER: Toggle WIFI in active mode");
                }
            }
            else
            {
                if (_peripherals[POWER_MANAGER_ESP_WIFI].isActive == true)                                // Only toggle once
                {
                    Kernel::WifiServiceClass::getInstance()->setMode(WIFI_MODE_NULL);                    // Standby WIFI
                    _peripherals[POWER_MANAGER_ESP_WIFI].isActive = false;
                    PM_LOG("POWER MANAGER: Toggle WIFI in standby mode");
                }
            }
        }
    }
    else
    {
        if(_peripherals[POWER_MANAGER_ESP_WIFI].isReady)                                                   // If peripheral is already turned off, skip
        {
            PM_LOG("POWER MANAGER: Turn off WIFI");
            _peripherals[POWER_MANAGER_ESP_WIFI].isReady = !Kernel::WifiServiceClass::getInstance()->setMode(WIFI_MODE_NULL);            // invert return value, because a successful turn off returns true
            _peripherals[POWER_MANAGER_ESP_WIFI].isActive = false;
        }
    }

    // Check state of BLE
    if(_peripherals[POWER_MANAGER_ESP_BLUETOOTH].subscribers > 0)
    {
        if(_peripherals[POWER_MANAGER_ESP_BLUETOOTH].isReady==false)                                            // If peripheral is already ready, skip activation
        {
            if(_peripherals[POWER_MANAGER_ESP_BLUETOOTH].currently_active > 0)                                   // If someone already wants Bluetooth data, start in acive mode
            {
                _peripherals[POWER_MANAGER_ESP_BLUETOOTH].isReady = Kernel::BluetoothServiceClass::getInstance()->activate();           // Turn on Bluetooth
                _peripherals[POWER_MANAGER_ESP_BLUETOOTH].isActive = true;
                PM_LOG("POWER MANAGER: Turn on Bluetooth in active mode");
            }
            else
            {
                _peripherals[POWER_MANAGER_ESP_BLUETOOTH].isReady = Kernel::BluetoothServiceClass::getInstance()->deactivate();          // Turn on Bluetooth but in standby mode
                _peripherals[POWER_MANAGER_ESP_BLUETOOTH].isActive = false;
                PM_LOG("POWER MANAGER: Turn on Bluetooth in standby mode");
            }
        }
        else    // If already ready but want to go from standby to currently_active or vice versa
        {
            if(_peripherals[POWER_MANAGER_ESP_BLUETOOTH].currently_active > 0)                                   // If someone already wants Bluetooth data, start in acive mode
            {
                if (_peripherals[POWER_MANAGER_ESP_BLUETOOTH].isActive == false)                                // Only toggle once
                {
                    Kernel::BluetoothServiceClass::getInstance()->activate();
                    _peripherals[POWER_MANAGER_ESP_BLUETOOTH].isActive = true;
                    PM_LOG("POWER MANAGER: Toggle Bluetooth in active mode");
                }
            }
            else
            {
                if (_peripherals[POWER_MANAGER_ESP_BLUETOOTH].isActive == true)                                // Only toggle once
                {
                    Kernel::BluetoothServiceClass::getInstance()->deactivate();
                    _peripherals[POWER_MANAGER_ESP_BLUETOOTH].isActive = false;
                    PM_LOG("POWER MANAGER: Toggle Bluetooth in standby mode");
                }
            }
        }
    }
    else
    {
        if(_peripherals[POWER_MANAGER_ESP_BLUETOOTH].isReady)                                                   // If peripheral is already turned off, skip
        {
            PM_LOG("POWER MANAGER: Turn off Bluetooth");
            _peripherals[POWER_MANAGER_ESP_BLUETOOTH].isReady = !Kernel::BluetoothServiceClass::getInstance()->deactivate();            // invert return value, because a successful turn off returns true
            _peripherals[POWER_MANAGER_ESP_BLUETOOTH].isActive = false;
        }
    }
 
    // RTC is allways active and running, the read is only triggered once every wake up of the watch and read out in the next cycle
    // Subscription hardcoded, because the clock is needed that the watch functions properly
    _peripherals[POWER_MANAGER_PER_RTC].isReady = true;
    _peripherals[POWER_MANAGER_PER_RTC].isActive = true;
    _peripherals[POWER_MANAGER_PER_RTC].subscribers = (_peripherals[POWER_MANAGER_PER_RTC].subscribers == 0) ? 1 : _peripherals[POWER_MANAGER_PER_RTC].subscribers; // Allways one subscriber

    // Allways at end, check the other peripheral first before sleeping
    if(_peripherals[POWER_MANAGER_ESP_ACTIVE].subscribers == 0)
    {
        if(isActive(POWER_MANAGER_ESP_WIFI))                                               // If Wifi is active, disable it before sleep to prevent RTC WDT
        { 
           PM_LOG("POWER MANAGER: Disable WIFI before going to sleep");
           Kernel::WifiServiceClass::getInstance()->setMode(WIFI_MODE_NULL);             // Deactivate WIFI
        }
        if(isActive(POWER_MANAGER_ESP_BLUETOOTH))                                         // If BLE is active, disable it before sleep to prevent RTC WDT
        {
           PM_LOG("POWER MANAGER: Disable Bluetooth before going to sleep");
           Kernel::BluetoothServiceClass::getInstance()->deactivate();                    // Deactivate Bluetooth
        }

        PM_LOG("POWER MANAGER: ESP going to sleep");
        PM_FLUSH();
        HAL_Watch->putEspToSleep();                                                       // Put watch to sleep

        reinitAfterSleep();                                                               // Directly called after sleep to reinit hardware from power savings
    }
}

//////////////////////////////////////////////
// Reinit hardware after sleep
//////////////////////////////////////////////
void Kernel::PowerManagerClass::reinitAfterSleep(void)
{
    if(isActive(POWER_MANAGER_ESP_WIFI))
    {
        if(isReady(POWER_MANAGER_ESP_WIFI))                                                // Allow the WIFI to reconnect, if the hardware woke up from sleep and is ready
        {
            PM_LOG("POWER MANAGER: Reinit WIFI after sleep");
            _peripherals[POWER_MANAGER_ESP_WIFI].isReady = Kernel::WifiServiceClass::getInstance()->setMode(WIFI_MODE_STA);
        }
    }

    if(isActive(POWER_MANAGER_ESP_BLUETOOTH))
    {
        if(isReady(POWER_MANAGER_ESP_BLUETOOTH))                                           // Allow the BLE to reconnect, if the hardware woke up from sleep and is ready
        {
            PM_LOG("POWER MANAGER: Reinit BLE after sleep");
            _peripherals[POWER_MANAGER_ESP_BLUETOOTH].isReady = Kernel::BluetoothServiceClass::getInstance()->activate();
        }
    }

    if(isActive(POWER_MANAGER_PER_RTC))
    {
        if(isReady(POWER_MANAGER_PER_RTC))                                                     // Allow the PW to trigger the datetime read in HAL
        {
            PM_LOG("POWER MANAGER: Reinit RTC after sleep");
            HAL_Watch->rtcSet1sTrigger();                                                    // Set the trigger to read the RTC in next cycle
        }
    }

    // I don't know if its a bug, but I have to cyclc enable the auto calibration, to save 3mA in sleep
    HAL_Watch->touch.enableAutoCalibration();

    // Loop all functions, which are registers to execute after sleep
    loop_functionsAfterSleep();
}

//////////////////////////////////////////////
// peripheral subscribe
//////////////////////////////////////////////
bool Kernel::PowerManagerClass::subscribe(uint32_t peripheral)
{
    if(peripheral >= POWER_MANAGER_NUMBER_OF_PER) return false;                                 // Return false if not valid peripheral
    if(_peripherals[peripheral].subscribers >= POWER_MANAGER_MAX_NUMBER_OF_SUBS) return false;   // if max subs alredy reached return false

    _peripherals[peripheral].subscribers++;                                                      // sign to peripheral
    return true;                                                                                // return with true 
}

//////////////////////////////////////////////
// peripheral unsubscribe
//////////////////////////////////////////////
bool Kernel::PowerManagerClass::unsubscribe(uint32_t peripheral)
{
    if(peripheral >= POWER_MANAGER_NUMBER_OF_PER) return false;                         // Return false if not valid peripheral
    if(_peripherals[peripheral].subscribers == 0) return true;                           // If the peripheral is already not longer currently_active, protect against underflow

    _peripherals[peripheral].subscribers--;                                              // unsub from peripheral
    return true;                                                                        // return with true 
}

//////////////////////////////////////////////
// peripheral activate
//////////////////////////////////////////////
bool Kernel::PowerManagerClass::activate(uint32_t peripheral)
{
    if(peripheral >= POWER_MANAGER_NUMBER_OF_PER){ return false; }                                      // Return false if not valid peripheral
    if(_peripherals[peripheral].currently_active >= POWER_MANAGER_MAX_NUMBER_OF_SUBS){ return false; }   // if max subs alredy reached return false

    _peripherals[peripheral].currently_active++;                                                         // sign to peripheral
    return true;                                                                                        // return with true 
}

//////////////////////////////////////////////
// peripheral deactivate
//////////////////////////////////////////////
bool Kernel::PowerManagerClass::deactivate(uint32_t peripheral)
{
    if(peripheral >= POWER_MANAGER_NUMBER_OF_PER){ return false; }                                    // Return false if not valid peripheral
    if(_peripherals[peripheral].currently_active == 0){ return true; }                                 // If the peripheral is already not longer currently_active, protect against underflow

    _peripherals[peripheral].currently_active--;                                                       // unsub from peripheral
    return true;                                                                                      // return with true 
}



//////////////////////////////////////////////
// Register a function to excecute right before sleep
//////////////////////////////////////////////
int32_t Kernel::PowerManagerClass::registerFunctionBeforeSleep(void (*function)(void), char *description)
{
  for(uint32_t g=0;g<POWER_MANAGER_MAX_NUMBER_OF_FUNCTIONS_BEFORE_SLEEP;g++)                                        // Find a possible function slot
  {
    if(!_functionsBeforeSleep[g].isUsed)
    {
      strncpy(_functionsBeforeSleep[g].description,description,POWER_MANAGER_MAX_LENGHT_OF_FUNCTION_DESCRIPTION-1);  // Copy description into slot, -1 to prevent overflow
      _functionsBeforeSleep[g].description[POWER_MANAGER_MAX_LENGHT_OF_FUNCTION_DESCRIPTION-1] = 0;                  // Add a null termination at end of string to prevent an overflow
      _functionsBeforeSleep[g].function = function;                                                                  // Save function pointer
      _functionsBeforeSleep[g].isUsed = true;                                                                       // Set slot as used

      PM_LOG("power Manager: Registered function \"%s\" for before sleep with id: %u", _functionsBeforeSleep[g].description, g);
      return g;                                                                             // Return id back
    }
  }
  PM_LOG("power Manager: Could not register function before sleep \"%s\", list is full",description);
  return -1;
}

//////////////////////////////////////////////
// Unregister a function to excecute right before sleep
//////////////////////////////////////////////
void Kernel::PowerManagerClass::unregisterFunctionBeforeSleep(uint32_t id)
{
  if(_functionsBeforeSleep[id].isUsed)                                                                // Do only if actually used
  {
    _functionsBeforeSleep[id].isUsed = false;                                                         // Mark as unusd
    _functionsBeforeSleep[id].function = nullptr;                                                      // Remove function ptr
    memset(_functionsBeforeSleep[id].description,0,sizeof(_functionsBeforeSleep[id].description));              // Reset description
    PM_LOG("power Manager: Unregistered function before sleep with id: %u, \"%s\"", id, _functionsBeforeSleep[id].description);
  }
}

//////////////////////////////////////////////
// Excecute functinos right before sleep
//////////////////////////////////////////////
void Kernel::PowerManagerClass::loop_functionsBeforeSleep()
{
  for(uint32_t g=0;g<POWER_MANAGER_MAX_NUMBER_OF_FUNCTIONS_BEFORE_SLEEP;g++)                             // Find a possible function slot
  {
    if(_functionsBeforeSleep[g].isUsed)
    {
      _functionsBeforeSleep[g].function();                                                                // Execute function
    }
  }
}

//////////////////////////////////////////////
// Register a function to excecute right after sleep
//////////////////////////////////////////////
int32_t Kernel::PowerManagerClass::registerFunctionAfterSleep(void (*function)(void), char *description)
{
  for(uint32_t g=0;g<POWER_MANAGER_MAX_NUMBER_OF_FUNCTIONS_AFTER_SLEEP;g++)                                        // Find a possible function slot
  {
    if(!_functionsAfterSleep[g].isUsed)
    {
      strncpy(_functionsAfterSleep[g].description,description,POWER_MANAGER_MAX_LENGHT_OF_FUNCTION_DESCRIPTION-1);  // Copy description into slot, -1 to prevent overflow
      _functionsAfterSleep[g].description[POWER_MANAGER_MAX_LENGHT_OF_FUNCTION_DESCRIPTION-1] = 0;                  // Add a null termination at end of string to prevent an overflow
      _functionsAfterSleep[g].function = function;                                                                  // Save function pointer
      _functionsAfterSleep[g].isUsed = true;                                                                       // Set slot as used

      PM_LOG("power Manager: Registered function \"%s\" for after sleep with id: %u", _functionsAfterSleep[g].description, g);
      return g;                                                                             // Return id back
    }
  }
  PM_LOG("power Manager: Could not register function after sleep \"%s\", list is full",description);
  return -1;
}

//////////////////////////////////////////////
// Unregister a function to excecute right after sleep
//////////////////////////////////////////////
void Kernel::PowerManagerClass::unregisterFunctionAfterSleep(uint32_t id)
{
  if(_functionsAfterSleep[id].isUsed)                                                                // Do only if actually used
  {
    _functionsAfterSleep[id].isUsed = false;                                                         // Mark as unusd
    _functionsAfterSleep[id].function = nullptr;                                                      // Remove function ptr
    memset(_functionsAfterSleep[id].description,0,sizeof(_functionsAfterSleep[id].description));              // Reset description
    PM_LOG("power Manager: Unregistered function after sleep with id: %u, \"%s\"", id, _functionsAfterSleep[id].description);
  }
}

//////////////////////////////////////////////
// Excecute functinos right after sleep
//////////////////////////////////////////////
void Kernel::PowerManagerClass::loop_functionsAfterSleep()
{
  for(uint32_t g=0;g<POWER_MANAGER_MAX_NUMBER_OF_FUNCTIONS_AFTER_SLEEP;g++)                             // Find a possible function slot
  {
    if(_functionsAfterSleep[g].isUsed)
    {
      _functionsAfterSleep[g].function();                                                                // Execute function
    }
  }
}