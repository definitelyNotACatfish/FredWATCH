//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of CalculatorAppClass
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 07.06.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef CALCULATOR_APP_H_
#define CALCULATOR_APP_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "apps/AppBaseClass.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define CALCULATOR_APP_DEBUG                                                    // If uncommented, debug is used

#ifdef CALCULATOR_APP_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define CALCULATOR_APP_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define CALCULATOR_APP_FLUSH() LOG_FLUSH()
#else
    #define CALCULATOR_APP_LOG(fmt,...)
    #define CALCULATOR_APP_FLUSH()
#endif

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class CalculatorAppClass : private AppBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class CalculatorAppClass *_instance;
    CalculatorAppClass();

    static void loopApp(void);
    static void beginApp(void);
    
    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    CalculatorAppClass(CalculatorAppClass const&) = delete;     // We don't want Constructor outside
    void operator=(CalculatorAppClass const&) = delete;         // We don't want new accessible
    ~CalculatorAppClass();

    static class CalculatorAppClass *getInstance()
    {
        if (!_instance)
            _instance = new CalculatorAppClass();
        return _instance;
    }

    static void stopApp(void);

};




#endif // CALCULATOR_APP_H_ //


