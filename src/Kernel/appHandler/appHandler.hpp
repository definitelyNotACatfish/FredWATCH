//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of appHandler
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 29.01.2023$
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef APP_HANDLER_H_
#define APP_HANDLER_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"
#include "hal/HalTWatch.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define APP_HANDLER_DEBUG                                                  // If uncommented, debug is used
#define APP_HANDLER_MAX_APPS 30                                            // Maximum number of apps
#define APP_HANDLER_MAX_LENGTH_DESCRIPTION 32                              // Maximum lenght of app description


#ifdef APP_HANDLER_DEBUG                                                   // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define APP_HANDLER_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define APP_HANDLER_FLUSH() LOG_FLUSH()
#else
    #define APP_HANDLER_LOG(fmt,...)
    #define APP_HANDLER_FLUSH()
#endif

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class Kernel::AppHandlerClass 
{
    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    struct appListStruct                                              // Struct list of apps
    {
        bool isUsed;                                                  // is slot in list is used
        bool isActive;                                                // Used as trigger to loop only that program
        void (*loop)(void);                                           // Runs while app is looped
        void (*begin)(void);                                          // Runs on start of app
        void (*stop)(void);                                           // Runs when app is stopped
        char description[APP_HANDLER_MAX_LENGTH_DESCRIPTION];         // description
        const lv_img_dsc_t *icon;                                     // icon
    };

    uint32_t getCurrentRunningAppId(void){return _currentRunningAppId;}   // Return current running app
    
    ~AppHandlerClass();                                                   // Deconstructor is public
    AppHandlerClass(AppHandlerClass const&) = delete;                     // We don't want Constructor outside
    void operator=(AppHandlerClass const&) = delete;     	              // We don't want new accessible
    static class Kernel::AppHandlerClass *getInstance()                   // Get the current _instance
    {
        if (!_instance)
            _instance = new Kernel::AppHandlerClass();
        return _instance;
    }

    const appListStruct *getAppList(void) const {return &_appList[0];}  // Return the current _appList as read only
    uint32_t getAppListCount(void) {return _appListCount;}

    int32_t registerApp(void (*begin)(void), void (*loop)(void), void (*stop)(void), char *description,const lv_img_dsc_t *icon);     // Registers a function as a app, returns ID of app in list; -1 = error, >=0 app id
    void unregisterApp(uint32_t id);                                    // Unregisters a app using the ID
    static void startApp(uint32_t id);                                  // Call the registered begin for the selected app by id. returns true if it worked
    void stopApp(void);                                                 // Stop the current running app
    bool isAppRunning(void);                                            // Returns true, if at least one app is running
    void loop();                                                        // loopCounter through every listed app
    void begin();                                                       // Begins every listed app
    void printList(void);                                               // Prints a debug list via DEBUG()


    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static Kernel::AppHandlerClass *_instance;                         // _instance pointer
    AppHandlerClass();                       			               // Constructor

    appListStruct _appList[APP_HANDLER_MAX_APPS];                      // Stores all apps
    uint32_t _currentRunningAppId;                                     // Current running app
    uint32_t _appListCount;                                            // Number or registered apps    
    lv_obj_t *_intermediateScreen;                                     // Before stopping screen, change to black screen
};




#endif // APP_HANDLER_H_ //


