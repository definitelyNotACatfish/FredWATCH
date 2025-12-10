//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of TimeSyncServiceClass
///
/// Managing the system time via GPS or WIFI and Timezone
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: Monday October 31st 2022 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef TIMESYNC_SERVICE_H_
#define TIMESYNC_SERVICE_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"
#include "Kernel/Services/ServiceBaseClass.hpp"
#include "HAL/HalTWatch.hpp"
#include <NTPClient.h>
#include <WiFiUdp.h>

//==============================================================================
// Define
//------------------------------------------------------------------------------
//#define TIMESYNC_SERVICE_DEBUG                                                    // If uncommented, debug is used

#ifdef TIMESYNC_SERVICE_DEBUG                                                     // If defined, rout TIMEYNC to LOG output, if not just let it go in void
    #define TIMESYNC_SERVICE_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define TIMESYNC_SERVICE_FLUSH() LOGFLUSH()
#else
    #define TIMESYNC_SERVICE_LOG(fmt,...)
    #define TIMESYNC_SERVICE_FLUSH()
#endif

#define TIMESYNC_JSON                       (char*)"/system/services/timeSync/timeSync.jsn" // Path to time setings
#define TIMESYNC_JSON_SIZE                  1000                                        // Max json size
#define TIMESYNC_USE_NTP_DEFAULT            false                                       // By default do not use WIFI NTP
#define TIMESYNC_USE_GPS_DEFAULT            true                                        // By default only use GPS if available
#define TIMESYNC_SYNC_INTERVAL_SECONDS      86400*7                                     // Sync every week per default
#define TIMESYNC_TIMEZONE                   0.0                                         // Default Timezone is UTC
#define TIMESYNC_USE_DAYLIGHT_SAVING_TIME   false                                       // By default use no summertime calculation
#define TIMESYNC_RETRY_TIME_SECONDS         60                                          // Default is retry after 1 min
#define TIMESYNC_DEFAULT_NTP_ADDRESS        "pool.ntp.org"                              // Default NTP server
#define TIMESYNC_DEFAULT_TIMEOUT_SECONDS    30                                          // Default timeout in seconds if at least one interface is on

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class Kernel::TimeSyncServiceClass : private Kernel::ServiceBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class Kernel::TimeSyncServiceClass *_instance;             // Instance of class
    TimeSyncServiceClass();

    enum _states {idle=0,syncStart,syncTry,syncSuccess,syncFinish};   // Statemachine enums for loop()
    static void loop(void);                                          // loopCounter the service
    struct settingsStruct                                            // Service settings
    {
        bool useNTP;                                                 // Use NTP to sync
        bool useGPS;                                                 // Use GPS to sync
        uint32_t syncIntervalSeconds;                                // Interval time to sync
        float timezone;                                              // Timezone
        bool useDaylightSavingTime;                                  // Should summertime be used
        uint32_t retryTimeSeconds;                                   // When an sync has to happen, but no interface is available, retry after x seconds
        char ntpAddress[255];                                        // NTP address to use
        uint32_t timeoutSeconds;                                     // Timeout if at leas one interface is on and no positive response is coming
    }_timeSyncSettings;

    bool calcIfDateIsInSummertime(DateTime dt);                      // Use date to calc if its in summertime or not
    bool _isSummertime;                                              // Triggers if summertime is current

    static bool _manualTriggerTimeSync;                              // Used to trigger the time sync manually

    static WiFiUDP _ntpUDP;                                          // NTP client
    static NTPClient *_timeClient;                                   // Time client


    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    TimeSyncServiceClass(TimeSyncServiceClass const&) = delete;      // We don't want Constructor outside
    void operator=(TimeSyncServiceClass const&)  = delete;           // We don't want new accessible
    static class Kernel::TimeSyncServiceClass *getInstance()         // Get the current _instance
    {
        if (!_instance)
            _instance = new Kernel::TimeSyncServiceClass();
        return _instance;
    }

    ~TimeSyncServiceClass();                                         // Deconstructor

    bool begin(void);                                                // Begin TimeSync and load JSON settings
    void triggerTimeSync(void);                                      // Manually trigger the time sync
    void adjustRtcFromUtcToLocal(DateTime utc);                      // Adjust RTC using UTC to local time
    DateTime getUtcDateTime(void);                                   // Return UTC time from local    
    DateTime getLocalFromUtc(DateTime utc);                          // Return local time from UTC
    float getCurrentTimezone(){return _timeSyncSettings.timezone;}   // Return current timezone
};




#endif // TIMESYNCSERVICEH //


