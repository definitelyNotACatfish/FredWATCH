//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of Cycle_Time_Monitor
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 02.10.2022 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef CYCLE_TIME_MONITOR_H_
#define CYCLE_TIME_MONITOR_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"
#include "Kernel/Services/ServiceBaseClass.hpp"
#include "HAL/HalTWatch.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
//#define CYCLE_TIME_MONITOR_DEBUG                                                    // If uncommented, debug is used
#define CYCLE_TIME_MONITOR_DEFAULT_MONITORING_TIME_S 1                              // Default monitoring time in seconds

#ifdef CYCLE_TIME_MONITOR_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define CYCLE_TIME_MONITOR_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define CYCLE_TIME_MONITOR_FLUSH() LOG_FLUSH()
#else
    #define CYCLE_TIME_MONITOR_LOG(fmt,...)
    #define CYCLE_TIME_MONITOR_FLUSH()
#endif

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
struct cylceStatisticsStruct
{
    uint32_t lastMillis;                                                 // Last millis
    uint32_t lastCycleInMs;                                              // Last cycle time in ms
    uint32_t lastCycleInMsMax;                                           // Last cycle time max in ms
    uint32_t lastCycleInMsMin;                                           // Last cycle time min in ms
    float cycleAverageInMs;                                              // Cycles average time in ms
    uint32_t loopCounter;                                                // counter for loopCounter
    uint32_t monitorTimeInSeconds;                                       // Monitor time in seconds;
    DateTime timestamp;                                                  // Actual timestamp
};


//==============================================================================
// Functions
//------------------------------------------------------------------------------
class Kernel::CycleTimeMonitorServiceClass : private Kernel::ServiceBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class Kernel::CycleTimeMonitorServiceClass *_instance;                    // Instance of class
    CycleTimeMonitorServiceClass();                                                  // Constructor
    
    static cylceStatisticsStruct _cycleStatisticsInternal;
    static cylceStatisticsStruct _cycleStatisticsExternal;

    static void loop(void);                                                          // loopCounter the service
    
    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    CycleTimeMonitorServiceClass(CycleTimeMonitorServiceClass const&) = delete;     // We don't want Constructor outside
    void operator=(CycleTimeMonitorServiceClass const&)  = delete;                  // We don't want new accessible
    static class Kernel::CycleTimeMonitorServiceClass *getInstance()                // Get the current _instance
    {
        if (!_instance)
            _instance = new Kernel::CycleTimeMonitorServiceClass();
        return _instance;
    }
    ~CycleTimeMonitorServiceClass();                                                // Deconstructor
    
    void begin();                                                                   // Dummy method, with does acutally nothing, if the class has not been created a _instance will be created with it while calling the method
    
    // Monitor has to run continous for at least one full monitor time to get real results
    cylceStatisticsStruct getLastCycleStatistics(){return _cycleStatisticsExternal;}                                           // Return last cycle stats    
    uint32_t getCycleTimeMax(){return _cycleStatisticsExternal.lastCycleInMsMax;}                                              // Return max cycle time in ms
    uint32_t getCycleTimeMin(){return _cycleStatisticsExternal.lastCycleInMsMin;}                                              // Return min cycle time in ms
    float getCycleTimeAverage(){return _cycleStatisticsExternal.cycleAverageInMs;}                                             // Return average cycle time in ms
    uint32_t getCyclesPerSecond(){return _cycleStatisticsExternal.loopCounter/_cycleStatisticsExternal.monitorTimeInSeconds;}  // Return loopCounter per second
    uint32_t getCycleMonitorTimeInSeconds(){return _cycleStatisticsExternal.monitorTimeInSeconds;}                             // Return monitor time in s
    void SetCycleMonitorTimeInSeconds(uint32_t seconds){_cycleStatisticsInternal.monitorTimeInSeconds=seconds;}                // Return monitor time in s
};




#endif // CYCLE_TIME_MONITOR_H_ //


