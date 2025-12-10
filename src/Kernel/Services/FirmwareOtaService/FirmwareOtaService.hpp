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

#ifndef FIRMWARE_OTA_SERVICE_H_
#define FIRMWARE_OTA_SERVICE_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"
#include "Kernel/Services/ServiceBaseClass.hpp"
#include "ArduinoOta.h"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define FIRMWARE_OTA_SERVICE_DEBUG                                                    // If uncommented, debug is used

#define FIRMWARE_OTA_JSON         (char*)"/system/services/fwOta/fwOta.jsn"           // Path to firmwareOTA settings
#define FIRMWARE_OTA_JSON_SIZE    1000                                                // JSON size
#define FIRMWARE_OTA_SERVICE_PORT       3232                                          // Default port           
#define FIRMWARE_OTA_SERVICE_PASSWORD   ""                                            // Default password
#define FIRMWARE_OTA_SERVICE_REBOOT     true                                          // Default on success reboot


#ifdef FIRMWARE_OTA_SERVICE_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define FIRMWARE_OTA_SERVICE_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define FIRMWARE_OTA_SERVICE_FLUSH() LOG_FLUSH()
#else
    #define FIRMWARE_OTA_SERVICE_LOG(fmt,...)
    #define FIRMWARE_OTA_SERVICE_FLUSH()
#endif

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class Kernel::FirmwareOtaServiceClass : private Kernel::ServiceBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class Kernel::FirmwareOtaServiceClass *_instance;                    // Instance of class
    FirmwareOtaServiceClass();
    static ArduinoOTAClass _arduinoOta;                                         // ArduinoOta class _instance
    static void loop(void);                                                     // loopCounter the service
        
    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    FirmwareOtaServiceClass(FirmwareOtaServiceClass const&) = delete;          // We don't want Constructor outside
    void operator=(FirmwareOtaServiceClass const&)  = delete;                  // We don't want new accessible
    static class Kernel::FirmwareOtaServiceClass *getInstance()                // Get the current _instance
    {
        if (!_instance)
            _instance = new Kernel::FirmwareOtaServiceClass();
        return _instance;
    }

    ~FirmwareOtaServiceClass();                                                 // Deconstructor
    void begin();                                                               // Dummy method, with does acutally nothing, if the class has not been created a _instance will be created with it while calling the method
};




#endif // FIRMWARE_OTA_SERVICE_H_ //


