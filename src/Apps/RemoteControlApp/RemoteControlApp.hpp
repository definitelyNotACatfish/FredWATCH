//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of RemoteControlClass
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

#ifndef REMOTE_CONTROL_H_
#define REMOTE_CONTROL_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "apps/AppBaseClass.hpp"
#include <string.h>
#include "HelperLibraries/SsdpClientAsync/SsdpClientAsync.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define REMOTE_CONTROL_DEBUG                                                    // If uncommented, debug is used

#ifdef REMOTE_CONTROL_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define REMOTE_CONTROL_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define REMOTE_CONTROL_FLUSH() LOG_FLUSH()
#else
    #define REMOTE_CONTROL_LOG(fmt,...)
    #define REMOTE_CONTROL_FLUSH()
#endif

#define REMOTE_CONTROL_CONFIG       (char*)"/apps/remteCtl/remteCtl.jsn"           // Base path to config json
#define REMOTE_CONTROL_JSON_BUFFER_SIZE 500                                        // size of json buffer to read into

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class RemoteControlClass : private AppBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class RemoteControlClass *_instance;                 // Instance of class
    RemoteControlClass();                                       // Constructor

    static void begin(void);                                    // Entrypoint of app

    enum loopStateMachineEnums {idle=0, scanSsdp, scanWait, scanResult};
    loopStateMachineEnums _loopStateMachine;
    static void loop(void);                                     // loopCounter the service

    bool loadSettingsFromJson(void);
    bool saveSettingsToJson(void);

    String _remoteTvAddress;                                    // Address to the remote controled TV

    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    RemoteControlClass(RemoteControlClass const&) = delete;     // We don't want Constructor outside
    void operator=(RemoteControlClass const&) = delete;         // We don't want new accessible

    static class RemoteControlClass *getInstance()              // Get the current _instance
    {
        if (!_instance)
            _instance = new RemoteControlClass();
        return _instance;
    }

    ~RemoteControlClass();                                      // Deconstructor

    static void stop(void);                                     // Exitpoint of app

    String getRemoteTvAddress(void){return _remoteTvAddress;}
    bool updateRemoteTvAddress(String remoteTvAddress);
    void triggerSsdpScan(void){_loopStateMachine=scanSsdp;}
};




#endif // REMOTE_CONTROL_H_ //


