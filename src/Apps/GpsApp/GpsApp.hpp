//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of gpsApp
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 06.02.2022 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef GPS_APP_H_
#define GPS_APP_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "apps/AppBaseClass.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define GPS_APP_DEBUG                                                    // If uncommented, debug is used

#ifdef GPS_APP_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define GPS_APP_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define GPS_APP_FLUSH() LOG_FLUSH()
#else
    #define GPS_APP_LOG(fmt,...)
    #define GPS_APP_FLUSH()
#endif

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class GpsAppClass : private AppBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class GpsAppClass *_instance;             // Instance of class
    GpsAppClass();                                   // Constructor

    uint32_t _ttffCounter;                           // Time-to-first-fix counter in secondss

    static void loop(void);                          // loopCounter the service
    static void begin(void);                         // Entrypoint of app
    static void stop(void);                          // Exitpoint of app

    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:

    static bool activatedGPS;                        // Store if GPS has been turned on
   
    GpsAppClass(GpsAppClass const&) = delete;        // We don't want Constructor outside
    void operator=(GpsAppClass const&)  = delete;    // We don't want new accessible
    static class GpsAppClass *getInstance()          // Get the current _instance
    {
        if (!_instance)
            _instance = new GpsAppClass();
        return _instance;
    }

    ~GpsAppClass();                                  // Deconstructor
};



#endif // GPS_APP_H_ //


