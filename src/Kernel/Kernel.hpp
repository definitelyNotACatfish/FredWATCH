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

#ifndef KERNEL_H_
#define KERNEL_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Arduino.h"


//==============================================================================
// Defines
//------------------------------------------------------------------------------
#define KERNEL_DEBUG_LOG_ENABLED                                                  // If uncommented, debug is used

#ifdef KERNEL_DEBUG_LOG_ENABLED                                                   // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define KERNEL_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define KERNEL_FLUSH() LOG_FLUSH()
#else
    #define KERNEL_LOG(fmt,...)
    #define KERNEL_FLUSH()
#endif

#define KERNEL_RESTART_LOG_FILE_PATH       (char*)"/logs/kernel/restart.log"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
class Kernel
{
    private:
    class ServicehandlerClass;                                        // Servicehandler should only be called inside the kernel
    class ServiceBaseClass;                                           // Service base class, where all services can inherit from
    
    static Kernel *_instance;                                         // Create a single _instance for the Kernel class
    Kernel(){};							                              // Constructor

    static void renderScreenTask( void * parameter );                 // Own Task to render screen
    static void suspendRenderTask(void);                              // Suspend render task
    static void restartRenderTask(void);                              // Resume render task
    static volatile bool _suspendTask;                                // Trigger to finish render task
    static TaskHandle_t _taskHandleGui;                               // Handle for gui task
    static SemaphoreHandle_t _renderMutex;                            // Mutex that stops lv_timer_handler temporarly
    static uint64_t _runNextLvglTimerHandler;

    void saveLastRestartReason(void);
    
    
    public:
    class PowerManagerClass;                                          // power manager class is accessible for everyone
    class AppHandlerClass;                                            // App handler class
    class ScreenRendering;
    
    class SystemNotificationServiceClass;                             // System events bus service
    class StepCounterServiceClass;                                    // Stepcounter service
    class WifiServiceClass;                                           // Basic Wifi service, only registerd when getInstance() of it gets called
    class BluetoothServiceClass;                                      // Basic bluetooth service
    class FtpServerServiceClass;                                      // FTP Server service
    class ConfigDebugInterfaceService;                                // TCP/UART debug config interface class
    class CycleTimeMonitorServiceClass;                               // Cycle time monitor service
    class TimeSyncServiceClass;                                       // Time sync service
    class FirmwareOtaServiceClass;                                    // Firmware OTA service
    class GuiServiceClass;                                            // Basic GUI
    class BatteryLifetimeOptimizerServiceClass;                       // Battery lifetime optimizer
    class GpsSatelliteUpdaterServiceClass;                            // GPS satellite updater
    class UptimeCounterServiceClass;                                  // Uptime service
    class VersionInfoServiceClass;                                    // Provides version infos
    class WebserverServiceClass;                                      // Async Webserver
    class VncServerAsyncServiceClass;                                 // Async VNC server

    Kernel (Kernel const&) = delete;      			                  // We don't want Constructor outside
    void operator=(Kernel const&)  = delete;   			              // We don't want new accessible
    static class Kernel *getInstance()                                // Get the current _instance
    {
        if (!_instance)
            _instance = new Kernel();
        return _instance;
    }

    void begin(void);                                                 // Initializes the Kernel, servies and apps
    void loop(void);                                                  // Loop  
    void shutdown(void);                                              // Shutdown watch
    void restart(void);                                               // Restart watch
};




#endif // KERNEL_H_ //


