//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of MAIN
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Header: c:\Users\FKSN\Desktop\ESP32_Smart_Watch\ESPSmartWatch\src\main.hpp $
// $Author: FKSN $
// $Change: $
// $DateTime: Friday August 27th 2021 $
//
// Creator: 
// Compiler: Arduino PlattformIO 
//-----------------------------------------------------------------------------

#ifndef main_h_
#define main_h_


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "HAL/HalTWatch.hpp"


//==============================================================================
// Defines
//------------------------------------------------------------------------------
#define MAIN_DEBUG

#ifdef MAIN_DEBUG
    #define MAIN_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define MAIN_FLUSH() LOG_FLUSH()
#else
    #define MAIN_LOG(fmt,...)
    #define MAIN_LOG()
#endif


#endif //main_h_