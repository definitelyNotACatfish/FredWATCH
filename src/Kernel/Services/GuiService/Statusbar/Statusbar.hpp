// $Author: FKSN $
// $Change: $
// $DateTime: Friday October 15th 2021 $
//
// Creator: 
// Compiler: PlatformIO 
//-----------------------------------------------------------------------------

#ifndef STATUSBAR_H_
#define STATUSBAR_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "../GuiService.hpp"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------

//#define GUI_STATUSBAR_DEBUG                                                                          // If uncommented, debug is used

#ifdef GUI_STATUSBAR_DEBUG                                                                           // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define GUI_STB_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define GUI_STB_FLUSH() LOG_FLUSH()
#else
    #define GUI_STB_LOG(fmt,...)
    #define GUI_STB_FLUSH()
#endif






//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class Kernel::GuiServiceClass::StatusbarClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static Kernel::GuiServiceClass::StatusbarClass *_instance;                                      // Create a single _instance for the Statusbar class
    StatusbarClass(){};                                                                             // Constructor

    // Battery icon
    void updateBatteryIcon(void);                                                                   // update battery icon

    // Icon WIFI
    void updateWifiIcon(void);                                                                    // Update WIFI icons

    // Icon Bluetooth
    void updateBluetoothIcon(void);                                                               // Update bluetooth icon

    // Icon Location
    void updateLocationIcon(void);                                                                // Update location icon

    // Manage system icons
    void manageMinimizedSystemIcons(void);                                                       // Update all icons in minimized statusbar
    

    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:    
    bool begin(void);                                                                               // Initializes the GUI
    void loop(void);                                                                                // Loop the GUI

    StatusbarClass(StatusbarClass const&) = delete;                                                 // We don't want Constructor outside
    void operator=(StatusbarClass const&)  = delete;                                                // We don't want new accessible
    static class Kernel::GuiServiceClass::StatusbarClass *getInstance()                             // Get the current _instance
    {
        if (!_instance)
            _instance = new Kernel::GuiServiceClass::StatusbarClass();
        return _instance;
    }
};




#endif


