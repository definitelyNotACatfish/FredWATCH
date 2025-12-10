//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of flashLight
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 03.02.2022 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef FLASHLIGHT_APP_H_
#define FLASHLIGHT_APP_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "apps/AppBaseClass.hpp"
#include "stdint.h"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define FLASHLIGHT_APP_DEBUG                                                    // If uncommented, debug is used

#ifdef FLASHLIGHT_APP_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define FLASHLIGHT_APP_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define FLASHLIGHT_APP_FLUSH() LOG_FLUSH()
#else
    #define FLASHLIGHT_APP_LOG(fmt,...)
    #define FLASHLIGHT_APP_FLUSH()
#endif

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class FlashLightAppClass : private AppBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class FlashLightAppClass *_instance;               // Instance of class
    FlashLightAppClass();                                     // Constructor

    uint32_t oldBrightness;                                   // Save old brightness before

    static void loop(void);                                   // loopCounter the service
    static void begin(void);                                  // Entrypoint of app
    static void stop(void);                                   // Exitpoint of app

    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    FlashLightAppClass(FlashLightAppClass const&) = delete;   // We don't want Constructor outside
    void operator=(FlashLightAppClass const&)  = delete;      // We don't want new accessible
    static class FlashLightAppClass *getInstance()            // Get the current _instance
    {
        if (!_instance)
            _instance = new FlashLightAppClass();
        return _instance;
    }

    ~FlashLightAppClass();                                    // Deconstructor
};



#endif // FLASHLIGHT_APP_H_ //


