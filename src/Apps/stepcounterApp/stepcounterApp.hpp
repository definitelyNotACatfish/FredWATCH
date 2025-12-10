//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of StepcounterAppClass
///
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 24.02.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef STEPCOUNTER_APP_H_
#define STEPCOUNTER_APP_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "apps/AppBaseClass.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define STEPCOUNTER_APP_DEBUG                                                    // If uncommented, debug is used

#ifdef STEPCOUNTER_APP_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define STEPCOUNTER_APP_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define STEPCOUNTER_APP_FLUSH() LOG_FLUSH()
#else
    #define STEPCOUNTER_APP_LOG(fmt,...)
    #define STEPCOUNTER_APP_FLUSH()
#endif

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class StepcounterAppClass : private AppBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class StepcounterAppClass *_instance;                   // Instance of class
    StepcounterAppClass();                                         // Constructor

    static void loop(void);                                        // loopCounter the service
    static void begin(void);                                       // Entrypoint of app

    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    StepcounterAppClass(StepcounterAppClass const&) = delete;      // We don't want Constructor outside
    void operator=(StepcounterAppClass const&) = delete;           // We don't want new accessible

    static class StepcounterAppClass *getInstance()                // Get the current _instance
    {
        if (!_instance)
            _instance = new StepcounterAppClass();
        return _instance;
    }

    ~StepcounterAppClass();                                       // Deconstructor

    static void stop(void);                                       // Exitpoint of app
};




#endif // STEPCOUNTER_APP_H_ //


