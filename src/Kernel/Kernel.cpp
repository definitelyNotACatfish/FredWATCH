//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of Kernel
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Header: c:\Users\FKSN\Desktop\ESP32_Smart_Watch\ESPSmartWatch\src\Kernel\Kernel.cpp $
// $Author: FKSN $
// $Change: $
// $DateTime: Friday December 31th 2021 $
//
// Creator: Frederik
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include <Arduino.h>
#include "Kernel.hpp"
#include "HAL/HalTWatch.hpp"
#include "Kernel/PowerManager/PowerManager.hpp"
#include "Kernel/ScreenRendering/ScreenRendering.h"

#include "Kernel/appHandler/appHandler.hpp"

#include "Kernel/Services/Servicehandler.hpp"
#include "Kernel/Services/BluetoothService/BluetoothService.hpp"
#include "Kernel/Services/WifiService/WifiService.hpp"
#include "Kernel/Services/FtpServerService/FtpServerService.hpp"
#include "Kernel/Services/ConfigDebugInterfaceService/ConfigDebugInterfaceService.hpp"
#include "Kernel/Services/CycleTimeMonitorService/CycleTimeMonitorService.hpp"
#include "Kernel/Services/TimeSyncService/TimeSyncService.hpp"
#include "Kernel/Services/StepCounterService/StepCounterService.hpp"
#include "Kernel/Services/FirmwareOtaService/FirmwareOtaService.hpp"
#include "Kernel/Services/GuiService/GuiService.hpp"
#include "Kernel/Services/BatteryLifetimeOptimizerService/BatteryLifetimeOptimizerService.hpp"
#include "Kernel/Services/GpsSatelliteUpdaterService/GpsSatelliteUpdaterService.hpp"
#include "Kernel/Services/UptimeCounterService/UptimeCounterService.hpp"
#include "Kernel/Services/VersionInfoService/VersionInfoService.hpp"
#include "Kernel/Services/SystemNotificationService/SystemNotificationService.hpp"
#include "Kernel/Services/VncServerAsyncService/VncServerAsyncService.hpp"
#include "Kernel/Services/WebserverService/WebserverService.hpp"


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel *Kernel::_instance = 0;                                                         // Initialize the _instance with 0, important, that the getInstance() can create one


//==============================================================================
// Functions
//------------------------------------------------------------------------------
void Kernel::begin()
{
    Kernel::ScreenRendering::getInstance()->drawLogo();                                     // Draws Logo of watch, only during boot
    Kernel::PowerManagerClass::getInstance()->begin();                                      // Start power manager
    HalTWatch::getInstance()->espSetWakeupSource(HAL_SLEEP_WAKEUP_SOURCE_GPIOS);            // Wake up via power ic or accelerometer
    HalTWatch::getInstance()->espSetWakeupSource(HAL_SLEEP_WAKEUP_SOURCE_TIMER);            // Wakeup from timer    

    // Start all services
    SystemNotificationServiceClass::getInstance()->begin();
    ConfigDebugInterfaceService::getInstance()->begin();                       // Creates _instance
    BluetoothServiceClass::getInstance()->begin();                                  // Creates _instance
    WifiServiceClass::getInstance()->begin();                                       // Creates _instance
    FtpServerServiceClass::getInstance()->begin();                                  // Creates _instance
    CycleTimeMonitorServiceClass::getInstance()->begin();                           // Creates _instance
    TimeSyncServiceClass::getInstance()->begin();                                   // Creates _instance
    StepCounterServiceClass::getInstance()->begin();                                // Creates _instance
    FirmwareOtaServiceClass::getInstance()->begin();                                // Creates _instance
    GuiServiceClass::getInstance()->begin();                                        // Creates _instance
    BatteryLifetimeOptimizerServiceClass::getInstance()->begin();                   // Creates _instance
    GpsSatelliteUpdaterServiceClass::getInstance()->begin();                        // Creates _instance
    UptimeCounterServiceClass::getInstance()->begin();
    VersionInfoServiceClass::getInstance()->begin();
    VncServerAsyncServiceClass::getInstance()->begin();    
    WebserverServiceClass::getInstance()->begin();

    uint32_t serviceCount = Kernel::ServicehandlerClass::getInstance()->getServiceListCount();
    const Kernel::ServicehandlerClass::serviceListStruct *services = Kernel::ServicehandlerClass::getInstance()->getServiceList();

    KERNEL_LOG("Kernel: List of registered services:\n");
    // Print all registered services
    for(uint32_t g=0;g<serviceCount;g++)
    {
      if(services[g].isUsed)
      {
        KERNEL_LOG("  Service: id: %u, \"%s\"", g, services[g].description);
      }
    }
    KERNEL_LOG("--------- Service list end ------------\n");

    AppHandlerClass::getInstance()->begin();

    saveLastRestartReason();
}


void Kernel::loop()
{   
    //Loop HAL allways first
    HalTWatch::getInstance()->loop();                                                             // Loop HAL

    // Loop every service
    Kernel::ServicehandlerClass::getInstance()->loop();

    // Loop every app
    Kernel::AppHandlerClass::getInstance()->loop();

    // Render screen
    Kernel::ScreenRendering::getInstance()->renderLoop();

    // Allways at end
    Kernel::PowerManagerClass::getInstance()->loop();                                                // Loop the power manager
}


void Kernel::shutdown(void)
{
    KERNEL_LOG("Kernel: Shutdown watch");
    KERNEL_FLUSH();
    HalTWatch::getInstance()->power.shutdown();
}


void Kernel::restart(void)
{
    KERNEL_LOG("Kernel: Restart watch");
    KERNEL_FLUSH();
    HalTWatch::getInstance()->esp->restart();
}


void Kernel::saveLastRestartReason(void)
{
    DateTime dt = HalTWatch::getInstance()->currentRtcTimestamp;
    File32 kernelRestartLog = HalTWatch::getInstance()->sdCard.open(KERNEL_RESTART_LOG_FILE_PATH, O_RDWR | O_CREAT | O_APPEND);

    uint8_t fileFlags = T_ACCESS | T_WRITE;
    if(HalTWatch::getInstance()->sdCard.exists(KERNEL_RESTART_LOG_FILE_PATH))
        { fileFlags |= T_CREATE; }
    kernelRestartLog.timestamp(fileFlags, dt.year(), dt.month(), dt.day(), dt.hour(), dt.minute(), dt.second());
    
    String logEntry(dt.timestamp());

    switch(esp_reset_reason())
    {
       default:
       case ESP_RST_UNKNOWN:   
        logEntry.concat(": Reset reason can not be determined\n");
       break;
       
       case ESP_RST_POWERON:
        logEntry.concat(": Reset due to power-on event\n");
       break;
       
       case ESP_RST_EXT:
        logEntry.concat(": Reset by external pin (not applicable for ESP32)\n");
       break;
       
       case ESP_RST_SW:
        logEntry.concat(": Software reset via esp_restart\n");
       break;
       
       case ESP_RST_PANIC:
        logEntry.concat(": Software reset due to exception/panic\n");
       break;
       
       case ESP_RST_INT_WDT:
        logEntry.concat(": Reset (software or hardware) due to interrupt watchdog\n");
       break;
       
       case ESP_RST_TASK_WDT:
        logEntry.concat(": Reset due to task watchdog\n");
       break;
       
       case ESP_RST_WDT:
        logEntry.concat(": Reset due to other watchdogs\n");
       break;
       
       case ESP_RST_DEEPSLEEP:
        logEntry.concat(": Reset after exiting deep sleep mode\n");
       break;
       
       case ESP_RST_BROWNOUT:
        logEntry.concat(": Brownout reset (software or hardware)\n");
       break;
       
       case ESP_RST_SDIO:
        logEntry.concat(": Reset over SDIO\n");
       break;
    }
    
    kernelRestartLog.print(logEntry);
    kernelRestartLog.close();

    KERNEL_LOG("Kernel: Last restart reason was \"%s\"", logEntry.c_str());
}



