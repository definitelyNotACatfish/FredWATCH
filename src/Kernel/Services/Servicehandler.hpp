//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of Servicehandler
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: Wednesday February 2nd 2022 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef SERVICEHANDLER_H_
#define SERVICEHANDLER_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"
#include "hal/HalTWatch.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define SERVICEHANDLER_DEBUG                                                  // If uncommented, debug is used
#define SERVICEHANDLER_MAX_SERVICES 30                                        // Maximum number of services
#define SERVICEHANDLER_MAX_LENGHT_DESCRIPTION 32                              // Maximum lenght of service description


#ifdef SERVICEHANDLER_DEBUG                                                   // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define SERVICEHANDLER_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define SERVICEHANDLER_FLUSH() LOG_FLUSH()
#else
    #define SERVICEHANDLER_LOG(fmt,...)
    #define SERVICEHANDLER_FLUSH()
#endif

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class Kernel::ServicehandlerClass 
{
    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    struct serviceListStruct                                                                // Struct list of services
    {
        bool isUsed;                                                                        // is slot used
        void (*loop)(void);                                                                 // loop
        char description[SERVICEHANDLER_MAX_LENGHT_DESCRIPTION];                            // description
    };
    
    ServicehandlerClass(ServicehandlerClass const&) = delete;                               // We don't want Constructor outside
    void operator=(ServicehandlerClass const&)  = delete;                                   // We don't want new accessible
    static class ServicehandlerClass *getInstance()                                         // Get the current _instance
    {
        if (!_instance)
            _instance = new ServicehandlerClass();
        return _instance;
    }

    void loop();                                                                            // loopCounter through every listed service
    bool getServiceDescriptionById(uint32_t id, char *dst);                                 // Returns the description of a service by id, true = ok, error = empty or not found
    uint32_t getMaxLengthDescription(void){return SERVICEHANDLER_MAX_LENGHT_DESCRIPTION;}   // Returns the max lenght of a description inclusive \0
    int32_t registerService(void (*loop)(void), char *description);                         // Registers a function as a service, returns ID of service in list; -1 = error, >=0 service id
    void unregisterService(uint32_t id);                                                    // Unregisters a service using the ID
    uint32_t getServiceListCount(){return _registeredServiceCount;}                         // Return number of registered services
    const serviceListStruct *getServiceList()const {return &_servicelist[0];}               // Return current service list


    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static ServicehandlerClass *_instance;                             // Create a single _instance for the json loader class
    ServicehandlerClass();

    serviceListStruct _servicelist[SERVICEHANDLER_MAX_SERVICES];       // Contains a list of structs, which contain services
    uint32_t _registeredServiceCount;                                  // Count of registered services
};




#endif // SERVICEHANDLER_H_ //


