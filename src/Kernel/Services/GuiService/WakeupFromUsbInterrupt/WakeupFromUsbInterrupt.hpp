// $Author: FKSN $
// $Change: $
// $DateTime: 22.08.2023 $
//
// Creator: 
// Compiler: PlatformIO 
//-----------------------------------------------------------------------------

#ifndef WAKEUP_FROM_USB_INTERUPT_H_
#define WAKEUP_FROM_USB_INTERUPT_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "../GuiService.hpp"


//==============================================================================
// Global Defines
//------------------------------------------------------------------------------

#define ENABLE_GUI_WAKEUP_FROM_USB_INTERRUPT_DEBUG_OUTPUT

#ifdef ENABLE_GUI_WAKEUP_FROM_USB_INTERRUPT_DEBUG_OUTPUT
    #define GUI_WFUI_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define GUI_WFUI_FLUSH() LOG_FLUSH()
#else
    #define GUI_WFUI_LOG(fmt,...)
    #define GUI_WFUI_FLUSH()
#endif


//==============================================================================
// Functions
//------------------------------------------------------------------------------
class Kernel::GuiServiceClass::WakeupFromUsbInterruptClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static Kernel::GuiServiceClass::WakeupFromUsbInterruptClass *_instance;
    WakeupFromUsbInterruptClass(){};


    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:    
    void loop(void);

    WakeupFromUsbInterruptClass(WakeupFromUsbInterruptClass const&) = delete;                                    // We don't want Constructor outside
    void operator=(WakeupFromUsbInterruptClass const&)  = delete;                                                // We don't want new accessible
    static class Kernel::GuiServiceClass::WakeupFromUsbInterruptClass *getInstance()                             // Get the current _instance
    {
        if (!_instance)
            _instance = new Kernel::GuiServiceClass::WakeupFromUsbInterruptClass();
        return _instance;
    }
};




#endif


