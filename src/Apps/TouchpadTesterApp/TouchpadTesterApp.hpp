//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of TouchPadTesterAppClass
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 03.03.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef TOUCH_PAD_TESTER_APP_H_
#define TOUCH_PAD_TESTER_APP_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "apps/AppBaseClass.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define TOUCH_PAD_TESTER_APP_DEBUG                                                    // If uncommented, debug is used

#ifdef TOUCH_PAD_TESTER_APP_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define TOUCH_PAD_TESTER_APP_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define TOUCH_PAD_TESTER_APP_FLUSH() LOG_FLUSH()
#else
    #define TOUCH_PAD_TESTER_APP_LOG(fmt,...)
    #define TOUCH_PAD_TESTER_APP_FLUSH()
#endif

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class TouchPadTesterAppClass : private AppBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class TouchPadTesterAppClass *_instance;                      // Instance of class
    TouchPadTesterAppClass();                                            // Constructor

    static void loop(void);                                              // loopCounter the service
    static void begin(void);                                             // Entrypoint of app
    
    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    TouchPadTesterAppClass(TouchPadTesterAppClass const&) = delete;      // We don't want Constructor outside
    void operator=(TouchPadTesterAppClass const&) = delete;              // We don't want new accessible

    static class TouchPadTesterAppClass *getInstance()                   // Get the current _instance
    {
        if (!_instance)
            _instance = new TouchPadTesterAppClass();
        return _instance;
    }

    ~TouchPadTesterAppClass();                                           // Deconstructor

    static void stop(void);                                              // Exitpoint of app

};




#endif // TOUCH_PAD_TESTER_APP_H_ //


