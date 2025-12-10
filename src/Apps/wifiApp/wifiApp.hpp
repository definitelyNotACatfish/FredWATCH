//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of WifiAppClass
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

#ifndef WIFI_APP_H_
#define WIFI_APP_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "apps/AppBaseClass.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define WIFI_APP_DEBUG                                                    // If uncommented, debug is used

#ifdef WIFI_APP_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define WIFI_APP_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define WIFI_APP_FLUSH() LOG_FLUSH()
#else
    #define WIFI_APP_LOG(fmt,...)
    #define WIFI_APP_FLUSH()
#endif

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class WifiAppClass : private AppBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class WifiAppClass *_instance;            // Instance of class
    WifiAppClass();                                  // Constructor

    static void loop(void);                          // loopCounter the service
    static void begin(void);                         // Entrypoint of app
    
    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    WifiAppClass(WifiAppClass const&) = delete;      // We don't want Constructor outside
    void operator=(WifiAppClass const&) = delete;    // We don't want new accessible

    static class WifiAppClass *getInstance()         // Get the current _instance
    {
        if (!_instance)
            _instance = new WifiAppClass();
        return _instance;
    }

    ~WifiAppClass();                                 // Deconstructor

    static void stop(void);                          // Exitpoint of app

};




#endif // WIFI_APP_H_ //


