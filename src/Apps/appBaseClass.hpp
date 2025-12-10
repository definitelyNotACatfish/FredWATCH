//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of AppBaseClass
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 29.01.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef APP_BASE_CLASS_H_
#define APP_BASE_CLASS_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "hal/HalTWatch.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define APP_BASE_CLASS_DEBUG                                                    // If uncommented, debug is used


#ifdef APP_BASE_CLASS_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define APP_BASE_CLASS_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define APP_BASE_CLASS_FLUSH() LOG_FLUSH()
#else
    #define APP_BASE_CLASS_LOG(fmt,...)
    #define APP_BASE_CLASS_FLUSH()
#endif

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class AppBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    int32_t id;                                                                                                  // ID of app

    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    bool registerApp(void (*begin)(void), void (*loop)(), void (*stop)(), char *name,const lv_img_dsc_t *icon);  // Registers an app, true = ok, false = error; if no fp is provided a template function is added
    void unregisterApp(void);                                                                                    // Deregisters an app
};




#endif // APP_BASE_CLASS_H_ //


