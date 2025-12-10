//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of BatteryAppClass
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 03.02.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef BATTERY_APP_H_
#define BATTERY_APP_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "apps/AppBaseClass.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define BATTERY_APP_DEBUG                                                    // If uncommented, debug is used

#ifdef BATTERY_APP_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define BATTERY_APP_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define BATTERY_APP_FLUSH() LOG_FLUSH()
#else
    #define BATTERY_APP_LOG(fmt,...)
    #define BATTERY_APP_FLUSH()
#endif

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class BatteryAppClass : private AppBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class BatteryAppClass *_instance;             // Instance of class
    BatteryAppClass();                                   // Constructor

    uint32_t _lastSecond;
    static void loop(void);                              // loopCounter the service
    static void begin(void);                             // Entrypoint of app
    
    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    BatteryAppClass(BatteryAppClass const&) = delete;    // We don't want Constructor outside
    void operator=(BatteryAppClass const&) = delete;     // We don't want new accessible

    static class BatteryAppClass *getInstance()          // Get the current _instance
    {
        if (!_instance)
            _instance = new BatteryAppClass();
        return _instance;
    }

    ~BatteryAppClass();                                 // Deconstructor

    static void stop(void);                             // Exitpoint of app
};




#endif // BATTERY_APP_H_ //


