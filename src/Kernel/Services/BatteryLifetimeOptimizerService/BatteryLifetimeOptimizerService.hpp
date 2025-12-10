//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of BatteryLifetimeOptimizerServiceClass
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 11.02.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef BATTERY_LIFETIME_OPTIMIZER_SERVICE_H_
#define BATTERY_LIFETIME_OPTIMIZER_SERVICE_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"
#include "Kernel/Services/ServiceBaseClass.hpp"
#include "HAL/HalTWatch.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define BATTERY_LIFETIME_OPTIMIZER_SERVICE_DEBUG                                                    // If uncommented, debug is used

#ifdef BATTERY_LIFETIME_OPTIMIZER_SERVICE_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define BATTERY_LIFETIME_OPTIMIZER_SERVICE_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define BATTERY_LIFETIME_OPTIMIZER_SERVICE_FLUSH() LOG_FLUSH()
#else
    #define BATTERY_LIFETIME_OPTIMIZER_SERVICE_LOG(fmt,...)
    #define BATTERY_LIFETIME_OPTIMIZER_SERVICE_FLUSH()
#endif

#define BATTERY_LIFETIME_OPTIMIZER_SERVICE_JSON                 (char*)"/system/services/btryOpt/btryOpt.jsn"     // Path to stepcntr setings
#define BATTERY_LIFETIME_OPTIMIZER_SERVICE_JSON_SIZE            1000                                              // Max size of json
#define BATTERY_LIFETIME_OPTIMIZER_SERVICE_MAXIMUM_CHARGE       100                                               // Maximum charge
#define BATTERY_LIFETIME_OPTIMIZER_SERVICE_MAXIMUM_DISCHARGE    0                                                 // Maximum discharge
#define BATTERY_LIFETIME_OPTIMIZER_SERVICE_ENABLED              false                                             // Enabled

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class Kernel::BatteryLifetimeOptimizerServiceClass : private Kernel::ServiceBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class Kernel::BatteryLifetimeOptimizerServiceClass *_instance;                // Instance of class
    BatteryLifetimeOptimizerServiceClass();                           				     // Constructor

    bool _enabled;                                                                       // If service does something
    uint32_t _maximumChargePercent;                                                      // Maximum allowed charge value
    uint32_t _maximumDischargePercent;                                                   // Maximum allowed discharge value 

    static void loop(void);                                                              // loopCounter the service

    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    BatteryLifetimeOptimizerServiceClass(BatteryLifetimeOptimizerServiceClass const&) = delete;     // We don't want Constructor outside
    void operator=(BatteryLifetimeOptimizerServiceClass const&)  = delete;                          // We don't want new accessible
    static class Kernel::BatteryLifetimeOptimizerServiceClass *getInstance()                        // Get the current _instance
    {
        if (!_instance)
            _instance = new Kernel::BatteryLifetimeOptimizerServiceClass();
        return _instance;
    }

    ~BatteryLifetimeOptimizerServiceClass();                                     // Deconstructor

    void begin();                                                                // Begin stepcounter init variables
    bool isEnabled(){return _enabled;}                                           // Retruns if service is enabled
    uint32_t getMaximumCharge(){return _maximumChargePercent;}                   // Returns the maximum allowed charge in percent
    uint32_t getMaximumDischarge(){return _maximumDischargePercent;}             // Returns the maximum allowed discharge in percent
};




#endif // BATTERY_LIFETIME_OPTIMIZER_SERVICE_H_ //


