// $Author: FKSN $
// $DateTime: 24.05.2024 $
//
// Creator: Frederik
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef SCREEN_RENDERING_H_
#define SCREEN_RENDERING_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"


//==============================================================================
// Defines
//------------------------------------------------------------------------------
#define SCREEN_RENDERING_DEBUG_LOG_ENABLED                                                  // If uncommented, debug is used

#ifdef SCREEN_RENDERING_DEBUG_LOG_ENABLED                                                   // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define SCREEN_RENDERING_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define SCREEN_RENDERING_FLUSH() LOG_FLUSH()
#else
    #define SCREEN_RENDERING_LOG(fmt,...)
    #define SCREEN_RENDERING_FLUSH()
#endif


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
class Kernel::ScreenRendering
{
    private:
    static ScreenRendering *_instance;
    ScreenRendering(){};

    static void renderScreenTask( void * parameter );                 // Own Task to render screen
    static void suspendRenderTask(void);                              // Suspend render task
    static void restartRenderTask(void);                              // Resume render task
    static volatile bool _suspendTask;                                // Trigger to finish render task
    static TaskHandle_t _taskHandleGui;                               // Handle for gui task
    static SemaphoreHandle_t _renderMutex;                            // Mutex that stops lv_timer_handler temporarly
    static uint64_t _runNextLvglTimerHandler;


    public:
    ScreenRendering (ScreenRendering const&) = delete;                // We don't want Constructor outside
    void operator=(ScreenRendering const&)  = delete;   		      // We don't want new accessible
    static class ScreenRendering *getInstance()                       // Get the current _instance
    {
        if (!_instance)
            _instance = new ScreenRendering();
        return _instance;
    }

    void renderLoop(void);                                            // Renders display synchronously
    void drawLogo(void);                                              // Draw the logo; Overrides powerManager settings and should only be called at boot    
    bool takeScreenshot(const char *filename);                        // Take a screenshot and save it in GUI_SCREENSHOTS_PATH as png
};




#endif // SCREEN_RENDERING_H_ //


