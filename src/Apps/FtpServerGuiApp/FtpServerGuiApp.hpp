//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of FtpServerGuiClass
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 17.02.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef FTP_SERVER_GUI_H_
#define FTP_SERVER_GUI_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "apps/AppBaseClass.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define FTP_SERVER_GUI_DEBUG                                                    // If uncommented, debug is used

#ifdef FTP_SERVER_GUI_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define FTP_SERVER_GUI_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define FTP_SERVER_GUI_FLUSH() LOG_FLUSH()
#else
    #define FTP_SERVER_GUI_LOG(fmt,...)
    #define FTP_SERVER_GUI_FLUSH()
#endif

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class FtpServerGuiClass : private AppBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class FtpServerGuiClass *_instance;              // Instance of class
    FtpServerGuiClass();                                    // Constructor

    static void loop(void);                                 // loopCounter the service
    static void begin(void);                                // Entrypoint of app
    
    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    FtpServerGuiClass(FtpServerGuiClass const&) = delete;   // We don't want Constructor outside
    void operator=(FtpServerGuiClass const&) = delete;      // We don't want new accessible

    static class FtpServerGuiClass *getInstance()           // Get the current _instance
    {
        if (!_instance)
            _instance = new FtpServerGuiClass();
        return _instance;
    }

    ~FtpServerGuiClass();                                   // Deconstructor

    static void stop(void);                                 // Exitpoint of app

};




#endif // FTP_SERVER_GUI_H_ //


