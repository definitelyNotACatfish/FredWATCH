//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of UptimeCounterServiceClass
///
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 06.06.2022 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef UPTIMECOUNTER_SERVICE_H_
#define UPTIMECOUNTER_SERVICE_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"
#include "Kernel/Services/ServiceBaseClass.hpp"
#include "HAL/HalTWatch.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define UPTIMECOUNTER_SERVICE_DEBUG                                                    // If uncommented, debug is used
// #define UPTIMECOUNTER_SERVICE_LOG_EXTENDED_DEBUG

#ifdef UPTIMECOUNTER_SERVICE_LOG_EXTENDED_DEBUG
    #define UPTIMECOUNTER_SERVICE_LOG_EXTENDED(fmt,...) (LOG(fmt,##__VA_ARGS__))
#else
    #define UPTIMECOUNTER_SERVICE_LOG_EXTENDED(fmt,...)
#endif


#ifdef UPTIMECOUNTER_SERVICE_DEBUG
    #define UPTIMECOUNTER_SERVICE_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define UPTIMECOUNTER_SERVICE_FLUSH() LOG_FLUSH()
#else
    #define UPTIMECOUNTER_SERVICE_LOG(fmt,...)
    #define UPTIMECOUNTER_SERVICE_FLUSH()
#endif



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class Kernel::UptimeCounterServiceClass : private Kernel::ServiceBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class Kernel::UptimeCounterServiceClass *_instance;
    UptimeCounterServiceClass();

    static void loop(void);
    uint64_t _uptimeInMilliSeconds;
    uint32_t _lastMillis;


    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    ~UptimeCounterServiceClass();
    UptimeCounterServiceClass(UptimeCounterServiceClass const&) = delete;     // We don't want Constructor outside
    void operator=(UptimeCounterServiceClass const&) = delete;                // We don't want new accessible
    static class Kernel::UptimeCounterServiceClass *getInstance()
    {
        if (!_instance)
            _instance = new Kernel::UptimeCounterServiceClass();
        return _instance;
    }

    void begin();
    uint64_t getUptimeInSeconds(){return _uptimeInMilliSeconds / (uint64_t)1000;}
    uint64_t getUptimeInMilliSeconds(){return _uptimeInMilliSeconds;}
    String getUptimeAsString();
};

#endif // UPTIMECOUNTER_SERVICE_H_ //


