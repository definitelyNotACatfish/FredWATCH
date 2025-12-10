//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of ServiceBaseClass
///
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: Sunday February 6nd 2022 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef SERVICE_BASE_CLASS_H_
#define SERVICE_BASE_CLASS_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define SERVICE_BASE_CLASS_DEBUG                                                  // If uncommented, debug is used


#ifdef SERVICE_BASE_CLASS_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define SERVICE_BASE_CLASS_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define SERVICE_BASE_CLASS_FLUSH() LOG_FLUSH()
#else
    #define SERVICE_BASE_CLASS_LOG(fmt,...)
    #define SERVICE_BASE_CLASS_FLUSH()
#endif

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class Kernel::ServiceBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    int32_t id;                                                        // ID from service handler

    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    bool registerService(void (*loop)(), char *Name);                   // Registers a service, true = ok, false = error; if no fp is provided a template function is added
    void unregisterService(void);                                       // Deregisters a service
};




#endif // SERVICE_BASE_CLASS_H_ //


