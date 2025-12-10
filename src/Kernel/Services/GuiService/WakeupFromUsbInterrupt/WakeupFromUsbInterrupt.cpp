// $Author: FKSN $
// $Change: $
// $DateTime: 22.08.2023 $
//
// Creator: 
// Compiler: PlatformIO 
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "WakeupFromUsbInterrupt.hpp"
#include "hal/HalTWatch.hpp"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::GuiServiceClass::WakeupFromUsbInterruptClass *Kernel::GuiServiceClass::WakeupFromUsbInterruptClass::_instance = 0;
HalTWatch *halTWach = HalTWatch::getInstance();

//==============================================================================
// Functions
//------------------------------------------------------------------------------

void Kernel::GuiServiceClass::WakeupFromUsbInterruptClass::loop(void)
{
    if(halTWach->power.isVbusPlugInIRQ() || halTWach->power.isVbusRemoveIRQ())
    {
        halTWach->vibrate(HAL_PATTERN_BUZZ_1_100);
    }
}