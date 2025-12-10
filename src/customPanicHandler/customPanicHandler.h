#ifndef custom_panic_handler_h_
#define custom_panic_handler_h_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "HAL/HalTWatch.hpp"


//==============================================================================
// Defines
//------------------------------------------------------------------------------
#define CUSTOM_PANIC_HANDLER_DEBUG

#ifdef CUSTOM_PANIC_HANDLER_DEBUG
    #define CUSTOM_PANIC_HANDLER_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define CUSTOM_PANIC_HANDLER_FLUSH() LOG_FLUSH()
#else
    #define CUSTOM_PANIC_HANDLER_LOG(fmt,...)
    #define CUSTOM_PANIC_HANDLER_LOG()
#endif

#define CUSTOM_PANIC_HANDLER_BASE_PATH (char*)"/logs/crashs/"


//==============================================================================
// Defines
//------------------------------------------------------------------------------
void saveLastPanicToLog(void);


#endif