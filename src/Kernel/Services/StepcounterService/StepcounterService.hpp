//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of StepCounterServiceClass
///
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: Thursday November 3rd 2022 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef STEPCOUNTER_SERVICE_H_
#define STEPCOUNTER_SERVICE_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"
#include "Kernel/Services/ServiceBaseClass.hpp"
#include "HAL/HalTWatch.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define STEPCOUNTER_SERVICE_DEBUG                                                    // If uncommented, debug is used

#ifdef STEPCOUNTER_SERVICE_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define STEPCOUNTER_SERVICE_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define STEPCOUNTER_SERVICE_FLUSH() LOG_FLUSH()
#else
    #define STEPCOUNTER_SERVICE_LOG(fmt,...)
    #define STEPCOUNTER_SERVICE_FLUSH()
#endif

#define STEPCOUNTER_SERVICE_JSON                (char*)"/system/services/stepcntr/stepcntr.jsn"         // Path to stepcntr setings
#define STEPCOUNTER_SERVICE_JSON_SIZE           12000                                                    // Json size
#define	STEPCOUNTER_SERVICE_LEAPYEAR(year)		(!((year) % 4) && (((year) % 100) || !((year) % 400)))  // check if leap year


//==============================================================================
// Functions
//------------------------------------------------------------------------------
class Kernel::StepCounterServiceClass : private Kernel::ServiceBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class Kernel::StepCounterServiceClass *_instance;
    StepCounterServiceClass();

    static uint32_t _lastDayServiceHasRun;

    bool checkAndSaveIfAccelCounterIsAsyncWithMemoryCounter(void);
    uint32_t _lastStepCountIfAccelCounterIsAsync;
    bool _accelCounterAsyncWithMemoryCounter;

    uint32_t _currentDayStepCount;

    float _personWeightKg;
    float _personHeightCm;
    float _personStepLengthCm;                                         
        
    union uintToChar
    {
        uint8_t arr[4];
        uint32_t uinteger;
    };

    static void loop(void);
    bool updateCurrentDayStepCounter(void);
    bool resetCurrentDayStepCounter(void);

    bool writeCounterIntoMemory(uint32_t counter);
    uint32_t readCounterFromMemory();

    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    ~StepCounterServiceClass();
    StepCounterServiceClass(StepCounterServiceClass const&) = delete;       // We don't want Constructor outside
    void operator=(StepCounterServiceClass const&)  = delete;               // We don't want new accessible
    static class Kernel::StepCounterServiceClass *getInstance()
    {
        if (!_instance)
            _instance = new Kernel::StepCounterServiceClass();
        return _instance;
    }

    void begin();
    uint32_t getCurrentDayStepCounter(void){return _currentDayStepCount;}
    bool setCurrentDayStepCounter(uint32_t value);
    float getCurrentDayCaloriesInKcal(void);
    float getCurrentDayWalkedDistanceCm(void){return _currentDayStepCount*_personStepLengthCm;}
    float getCurrentDayWalkedDistanceM(void){return getCurrentDayWalkedDistanceCm()/100.0;}
    float getCurrentDayWalkedDistanceKm(void){return getCurrentDayWalkedDistanceM()/1000.0;}
    bool getLastStepcountsByDayAscending(uint32_t days, uint32_t *resultArray);
};

#endif // STEPCOUNTER_SERVICE_H_ //


