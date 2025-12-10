//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of PowerManagerClass
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Header: c:\Users\FKSN\Desktop\ESP32_Smart_Watch\ESPSmartWatch\src\powerManager\PowerManagerClass.h $
// $Author: FKSN $
// $Change: $
// $DateTime: Friday August 27th 2021 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef POWER_MANAGER_H_
#define POWER_MANAGER_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"

//==============================================================================
// Defines
//------------------------------------------------------------------------------
#define POWER_MANAGER_DEBUG                                                                          // If uncommented, debug is used

#ifdef POWER_MANAGER_DEBUG                                                                           // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define PM_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define PM_FLUSH() LOG_FLUSH()
#else
    #define PM_LOG(fmt,...)
    #define PM_FLUSH()
#endif



// Maximum number of functions to excecute before sleep
#define POWER_MANAGER_MAX_NUMBER_OF_FUNCTIONS_BEFORE_SLEEP 10

// Maximum number of functions to excecute after sleep
#define POWER_MANAGER_MAX_NUMBER_OF_FUNCTIONS_AFTER_SLEEP 10

// Max length of description for functions
#define POWER_MANAGER_MAX_LENGHT_OF_FUNCTION_DESCRIPTION 20    



// Maximum number of subscriptions to one peripheral
#define POWER_MANAGER_MAX_NUMBER_OF_SUBS 255

// Number of switch able peripherals
#define POWER_MANAGER_NUMBER_OF_PER     8           // Sum of all available switch able power things

// Defines for the peripherals and ESP internal stuff which can be turned on or off
// TO WORK PROPERLY, THE VALUES MUST BE CONTINOUSLY FROM 0-n
#define POWER_MANAGER_PER_BACKLIGHT     0           // standby not supported, isActive = true if subscribers > 0
#define POWER_MANAGER_PER_DISP_TOUCH    1           // standby not supported, isActive = true if subscribers > 0
#define POWER_MANAGER_PER_GPS           2           // standby supported, isActive shows current status
#define POWER_MANAGER_ESP_WIFI          4           // standby supported, isActive shows current status
#define POWER_MANAGER_ESP_BLUETOOTH     5           // standby not supported, isActive = true if subscribers > 0
#define POWER_MANAGER_ESP_ACTIVE        6           // standby not supported, isActive = true if subscribers > 0
#define POWER_MANAGER_PER_RTC           7           // standby not supported, allways active


// Wakeup causes from light sleep
#define POWER_WAKEUP_CAUSE_UNDEFINED        0
#define POWER_WAKEUP_CAUSE_ALL              1
#define POWER_WAKEUP_CAUSE_EXT0             2
#define POWER_WAKEUP_CAUSE_EXT1             3
#define POWER_WAKEUP_CAUSE_TIMER            4
#define POWER_WAKEUP_CAUSE_TOUCHPAD         5
#define POWER_WAKEUP_CAUSE_ULP              6
#define POWER_WAKEUP_CAUSE_GPIO             7
#define POWER_WAKEUP_CAUSE_UART             8

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
class Kernel::PowerManagerClass
{
    private:
    static PowerManagerClass *_instance;                                      // Create a single _instance for the PowerManagerClass class
    PowerManagerClass(){};						                              // Constructor
    
    // Some stuff like GPS, WIFI or bluetooth is only controlled via GUI, so the only subscribers are these
    // but to use GPS and switch it between standby and currently_active, the "currently_active" role has been implemented
    // Struct is volatile that every change is written directly and not stored in buffer registers to keep the struct synced
    struct peripheralStruct                                                   // List of all peripherals and their current mangement status
    {
        volatile uint32_t subscribers;                                        // is a counter, each app increments it when used and decrements it, when unused
        volatile uint32_t currently_active;                                   // is a counter, each app actily using it; >0 = currently_active, 0 = standby; "currently_active" is not supported or necessary for all peripherals, see comments in defines
        volatile bool isActive;                                               // true if peripheral is active or in standby, default is standby
        volatile bool isReady;                                                // true if peripheral is ready to use, false is not or still initializing
    }_peripherals[POWER_MANAGER_NUMBER_OF_PER];

    void reinitAfterSleep(void);                                              // Reinit hardware after sleep


    // Struct to store functions to execute before and after sleep
    struct sleepFunctionsStruct                                                 // Struct list of functions to execute
    {
        bool isUsed;                                                            // is slot used
        char description[POWER_MANAGER_MAX_LENGHT_OF_FUNCTION_DESCRIPTION];     // Description
        void (*function)(void);                                                 // function
    }_functionsBeforeSleep[POWER_MANAGER_MAX_NUMBER_OF_FUNCTIONS_BEFORE_SLEEP],
     _functionsAfterSleep[POWER_MANAGER_MAX_NUMBER_OF_FUNCTIONS_AFTER_SLEEP];


    public:
    PowerManagerClass(PowerManagerClass const&) = delete;            // We don't want Constructor outside
    void operator=(PowerManagerClass const&)  = delete;              // We don't want new accessible
    static class PowerManagerClass *getInstance()                    // Get the current _instance
    {
        if (!_instance)
            _instance = new PowerManagerClass();
        return _instance;
    }

    void begin(void);                                                // Initializes the power manager
    void loop(void);                                                 // Loop the power manager

    bool subscribe(uint32_t peripheral);                             // power on a specific peripheral in the next loop(); returns true if ok, false if maximum counter reached or wrong peripheral
    bool unsubscribe(uint32_t peripheral);                           // power off a specific peripheral in the next loop(); returns true if ok, false if maximum counter reached, wrong peripheral
    uint32_t getSubscribers(uint32_t peripheral){return _peripherals[peripheral].subscribers;}    // Returns amount of subscribers of a peripheral
    
    bool activate(uint32_t peripheral);                              // Activates a specific peripheral in the next loop(); returns true if ok, false if maximum counter reached or wrong peripheral
    bool deactivate(uint32_t peripheral);                            // Deactivates a specific peripheral in the next loop(); returns true if ok, false if maximum counter reached, wrong peripheral
    bool isActive(uint32_t peripheral){return _peripherals[peripheral].isActive;}  // Returns true if peripheral is active, false if not
    bool isReady(uint32_t peripheral){return _peripherals[peripheral].isReady;}    // Returns true if peripheral is ready, false if not
    
    // Used to add functions which are executed before sleep
    int32_t registerFunctionBeforeSleep(void (*function)(void), char *description);
    void unregisterFunctionBeforeSleep(uint32_t id);
    void loop_functionsBeforeSleep();

    // Used to add functions which are executed after sleep
    int32_t registerFunctionAfterSleep(void (*function)(void), char *description);
    void unregisterFunctionAfterSleep(uint32_t id);
    void loop_functionsAfterSleep();
};


//==============================================================================
// Functions
//------------------------------------------------------------------------------





#endif // POWER_MANAGER_H_ //


