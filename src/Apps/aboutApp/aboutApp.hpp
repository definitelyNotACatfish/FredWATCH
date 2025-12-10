//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of AboutAppClass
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

#ifndef ABOUT_APP_H_
#define ABOUT_APP_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "apps/AppBaseClass.hpp"


//==============================================================================
// Define
//------------------------------------------------------------------------------
#define ABOUT_APP_DEBUG_ENABLE

#ifdef ABOUT_APP_DEBUG_ENABLE
    #define ABOUT_APP_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define ABOUT_APP_FLUSH() LOG_FLUSH()
#else
    #define ABOUT_APP_LOG(fmt,...)
    #define ABOUT_APP_FLUSH()
#endif


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
class AboutAppClass : private AppBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class AboutAppClass *_instance;
    AboutAppClass();

    static void loop(void);
    static void begin(void);
    
    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    AboutAppClass(AboutAppClass const&) = delete;
    void operator=(AboutAppClass const&) = delete;

    static class AboutAppClass *getInstance()
    {
        if (!_instance)
            _instance = new AboutAppClass();
        return _instance;
    }

    ~AboutAppClass();

    static void stop(void);
};




#endif // ABOUT_APP_H_ //


