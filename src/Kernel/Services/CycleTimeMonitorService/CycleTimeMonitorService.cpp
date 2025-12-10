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


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "CycleTimeMonitorService.hpp"
#include "hal/HalTWatch.hpp"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::CycleTimeMonitorServiceClass *Kernel::CycleTimeMonitorServiceClass::_instance = 0;         // Instance to 0
cylceStatisticsStruct Kernel::CycleTimeMonitorServiceClass::_cycleStatisticsInternal;
cylceStatisticsStruct Kernel::CycleTimeMonitorServiceClass::_cycleStatisticsExternal;

HalTWatch *CSC_HalTWatch = HalTWatch::getInstance();

//==============================================================================
// Constructor
//------------------------------------------------------------------------------
Kernel::CycleTimeMonitorServiceClass::CycleTimeMonitorServiceClass()
{
  registerService(Kernel::CycleTimeMonitorServiceClass::loop,(char*)"Cycle time monitor counter");
}

Kernel::CycleTimeMonitorServiceClass::~CycleTimeMonitorServiceClass()
{
  unregisterService();
  CYCLE_TIME_MONITOR_LOG("Cycle time monitor: Unregistered");
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void Kernel::CycleTimeMonitorServiceClass::begin(void)
{
  _cycleStatisticsInternal.lastCycleInMs=0;                                                  // Last cycle time = 0
  _cycleStatisticsInternal.lastCycleInMsMin=0xffffffff;                                     // Last cycle time min absurd high, so that minimum works properly
  _cycleStatisticsInternal.lastCycleInMsMax=0;                                              // Last cycle time max = 0
  _cycleStatisticsInternal.loopCounter=0;                                                          // loopCounter = 0
  _cycleStatisticsInternal.cycleAverageInMs=0.0;                                             // cycle time average in ms
  _cycleStatisticsInternal.monitorTimeInSeconds=CYCLE_TIME_MONITOR_DEFAULT_MONITORING_TIME_S;   // Monitor time in seconds
  _cycleStatisticsInternal.lastMillis = millis();
  CYCLE_TIME_MONITOR_LOG("Cycle time monitor: Begin completed");
}

void Kernel::CycleTimeMonitorServiceClass::loop(void)
{
  static uint32_t old_seconds = 0;                                                                                           // Old seconds need to be static
  static uint32_t seconds_counter = 0;                                                                                       // Static counter to count more than seconds
  static uint32_t lastCycleInMs_old = 0;                                                                                     // old cycle time in ms for average calc
  uint32_t seconds = CSC_HalTWatch->currentRtcTimestamp.second();                                                                // Read seconds from RTC

  // overrun for millis() is tolerated, this is just an indicator
  lastCycleInMs_old = _cycleStatisticsInternal.lastCycleInMs;                                                                   // save old cycle for later
  _cycleStatisticsInternal.lastCycleInMs = millis() - _cycleStatisticsInternal.lastMillis;                                        // Calculate difference since last loop
  _cycleStatisticsInternal.lastMillis = millis();                                                                              // get new millis
  _cycleStatisticsInternal.lastCycleInMsMin = _cycleStatisticsInternal.lastCycleInMs < _cycleStatisticsInternal.lastCycleInMsMin ? _cycleStatisticsInternal.lastCycleInMs : _cycleStatisticsInternal.lastCycleInMsMin;           // Is new value less than the minimum recorded
  _cycleStatisticsInternal.lastCycleInMsMax = _cycleStatisticsInternal.lastCycleInMs > _cycleStatisticsInternal.lastCycleInMsMax ? _cycleStatisticsInternal.lastCycleInMs : _cycleStatisticsInternal.lastCycleInMsMax;           // Is new value more than the maximum recorded
  
  _cycleStatisticsInternal.cycleAverageInMs = 1000.0/(_cycleStatisticsInternal.loopCounter/_cycleStatisticsInternal.monitorTimeInSeconds);     // looptime average in ms

  if(seconds != old_seconds)                                                                                                 // If seconds has passed
  {
    old_seconds = seconds;                                                                                                   // save new value for later
    seconds_counter++;                                                                                                       // Increment seconds counter

    if(seconds_counter >= _cycleStatisticsInternal.monitorTimeInSeconds)                                                            // Greater than to triggeer immediate if going from 10 to 1s or so
    {
      _cycleStatisticsInternal.timestamp = CSC_HalTWatch->currentRtcTimestamp;                                                       // Copy actual timestamp in internal struct
      _cycleStatisticsExternal = _cycleStatisticsInternal;                                                                          // Copy internal struct into output   
      
      seconds_counter = 0;
      _cycleStatisticsInternal.lastCycleInMsMin = 0xffffffff;                                                                   // Reset min
      _cycleStatisticsInternal.lastCycleInMsMax = 0;                                                                            // Reset min
      _cycleStatisticsInternal.loopCounter=0;                                                                                          // Reset loopCounter after print

      CYCLE_TIME_MONITOR_LOG("Cycle time monitor: Monitor time: %u s, Last: %u ms, Latest: %u ms, Average: %2.1f ms, Min: %u ms, Max: %u ms, loopCounter per second: %u",
      _cycleStatisticsExternal.monitorTimeInSeconds,
      lastCycleInMs_old,
      _cycleStatisticsExternal.lastCycleInMs,
      _cycleStatisticsExternal.cycleAverageInMs,
      _cycleStatisticsExternal.lastCycleInMsMin,
      _cycleStatisticsExternal.lastCycleInMsMax,
      _cycleStatisticsExternal.loopCounter/_cycleStatisticsExternal.monitorTimeInSeconds);
    }
  }

  _cycleStatisticsInternal.loopCounter++;                                                                                              // Increment each loop
}
