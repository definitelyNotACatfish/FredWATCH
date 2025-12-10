//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of GuiServiceClass
///
///
//-----------------------------------------------------------------------------
// $Header: c:\Users\FKSN\Desktop\ESP32_Smart_Watch\ESPSmartWatch\src\Kernel\GUI\GUI.cpp $
// $Author: FKSN $
// $Change: $
// $DateTime: Friday October 15th 2021 $
//
// Creator: 
// Compiler: PlatformIO 
//-----------------------------------------------------------------------------

#ifndef GUI_SERVICE_H_
#define GUI_SERVICE_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "./ui.h"
#include "Kernel/Kernel.hpp"
#include "Kernel/Services/ServiceBaseClass.hpp"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------


// Statusbar defines
#define GUI_SERVICE_DEBUG                                                                                    // If uncommented, debug is used

#ifdef GUI_SERVICE_DEBUG                                                                                     // If defined, rout GUI_SERVICE_LOG to LOG output, if not just let it go in void
    #define GUI_SERVICE_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define GUI_SERVICE_FLUSH() LOG_FLUSH()
#else
    #define GUI_SERVICE_LOG(fmt,...)
    #define GUI_SERVICE_FLUSH()
#endif

// Default settings if JSON not available
#define GUI_SERVICE_LOCKSCREEN_TIMEOUT          5000                                                        // Timeout in ms, when only lockscreen is triggered
#define GUI_SERVICE_MAIN_TIMEOUT                20000                                                       // Timeout in ms, when in unlocked screen is triggered
#define GUI_SERVICE_ENABLE_DYNAMIC_FONT_COLOR   false                                                       // Default value if dynamic font color based on background image should be enabled

// Default language placeholders
#define GUI_SERVICE_LOCK_SCREEN_TIME_HOURS            "%02u"                                                    // Time Hours
#define GUI_SERVICE_LOCK_SCREEN_TIME_MINUTES          "%02u"                                                    // Time Minutes
#define GUI_SERVICE_LOCK_SCREEN_TIME_SECONDS          "%02u"                                                    // Seconds only of timestamp
#define GUI_SERVICE_LOCK_SCREEN_DATE_DAY              "%s"                                                      // Date day
#define GUI_SERVICE_LOCK_SCREEN_DATE                  "%02u.%02u.%02u"                                          // Date
#define GUI_SERVICE_LOCK_SCREEN_STEP_COUNTER_DEFAULT  "%05u\n%05.0f kcal\n%02.2f km"                            // Stepcounter label format
#define GUI_SERVICE_LOCK_SCREEN_WEEKDAYS_DEFAULT      {"So","Mo","Di","Mi","Do","Fr","Sa"}                      // Default days for date label
#define GUI_SERVICE_SETTINGS_JSON                     (char*)"/system/services/gui/gui.jsn"                     // Path to JSON config file
#define GUI_SERVICE_SETTINGS_JSON_SIZE                1000                                                      // JSON size
#define GUI_SERVICE_WALLPAPER_PATH                    (char*)"/system/services/gui/wallpapr"                    // Path to wallpaper
#define GUI_SERVICE_WALLPAPER_PATH_MAIN_BACKGROUND    (char*)"/system/services/gui/wallpapr/used/backgr.png"    // Path to used wallpaper path


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class Kernel::GuiServiceClass : private Kernel::ServiceBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static Kernel::GuiServiceClass *_instance;                                                       // Create a single _instance for the watch class
    GuiServiceClass();

    class StatusbarClass;                                                                           // Statusbar is a sub class
    class WakeupFromUsbInterruptClass;                                                              // Extension to the GUI to handle USB insert or removal interupt
    class NotificationConsumer;                                                                     // Extension to handle notifications

    bool loadSettings(void);                                                                        // Load settings into RAM variables
    struct settingsStruct                                                                           // Stores the settings from flash in RAM
    {
        uint32_t lockscreenTimeout;                                                                 // Lockscreen timeout in ms
        uint32_t mainTimeout;                                                                       // Unlocked screed timeout in ms
        bool enableDynamicFontColor;                                                                // If dynamic font color is enabled or not
    }_settings;

    static void showNextRandomBackgroundPicture();
    static void resetLoopStatemachine(void);                                                        // Reset statemachine in loop before sleep
    static void loop(void);                                                                         // Loop the GUI
    static void updateDisplayedValues(void);                                                        // part of loop() shared with wakeup interval

    static bool _showLockscreen;                                                                    // Should lockscreen be shown for GUI
    uint32_t _actualTimeoutGuiMs;                                                                   // Actual timeout in ms
    enum states {HardwareInit=0,HardwareInitWhileAppRunning,DisplayOffMode,DisplayOnMode,LoadGUI,AppRunning,DisplayOnModeLoop,PreSleep,DeInitDisplayOnMode,DeInitDisplayOffMode};
    static uint8_t _appstate;                                                                       // Statemachine of GUI
    static bool _usbPluggedInOrRemoved;                                                             // USB got plugged in

    static uint64_t _daylyDisplayOnTimeInMs;
    static uint64_t _lastUptimeTimeInMs;
    
    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    bool begin(void);                                                                               // Begin GUI

    class WallpaperLoaderClass;                                                                     // Extension to the GUI to load background wallpaper

    settingsStruct getSettings(){return _settings;}                                                 // Returns actural settings

    void setGuiTimeout(uint32_t timeoutMs)                                                          // Set timeout of gui in ms
    {
        _actualTimeoutGuiMs = timeoutMs>2000?timeoutMs:2000;
    }

    bool getLockscreenStatus(void){return _showLockscreen;}                                         // Returns true if lockscreen should be shown
    void resetLockscreen(void){_showLockscreen = false;}                                            // Reset trigger to show lockscreen

    uint64_t getDaylyDisplayOnTimeInMs(void){return _daylyDisplayOnTimeInMs;}

    GuiServiceClass(GuiServiceClass const&) = delete;                                               // We don't want Constructor outside
    void operator=(GuiServiceClass const&)  = delete;                                               // We don't want new accessible
    static class Kernel::GuiServiceClass *getInstance()                                             // Get the current _instance
    {
        if (!_instance)
            _instance = new Kernel::GuiServiceClass();
        return _instance;
    }

    ~GuiServiceClass();                                                                             // Deconstructor
};




#endif // 


