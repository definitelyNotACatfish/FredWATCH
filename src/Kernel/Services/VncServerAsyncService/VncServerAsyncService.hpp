#ifndef VNC_SERVER_SERVICE_H_
#define VNC_SERVER_SERVICE_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"
#include "Kernel/Services/ServiceBaseClass.hpp"
#include "HAL/HalTWatch.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define VNC_SERVER_SERVICE_DEBUG                                                    // If uncommented, debug is used
#define VNC_SERVER_PORT 5900
#define VNC_SERVER_SCREEN_WIDTH_IN_PX 240
#define VNC_SERVER_SCREEN_HEIGHT_IN_PX 240

#ifdef VNC_SERVER_SERVICE_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define VNC_SERVER_SERVICE_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define VNC_SERVER_SERVICE_FLUSH() LOG_FLUSH()
#else
    #define VNC_SERVER_SERVICE_LOG(fmt,...)
    #define VNC_SERVER_SERVICE_FLUSH()
#endif

//==============================================================================
// Variables
//------------------------------------------------------------------------------

//==============================================================================
// Class
//------------------------------------------------------------------------------
class Kernel::VncServerAsyncServiceClass : private Kernel::ServiceBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    VncServerAsyncServiceClass();
    static class Kernel::VncServerAsyncServiceClass *_instance;

    static void wrapVncServerMouseInput(lv_indev_drv_t * indev_driver, lv_indev_data_t * data);
    static void loop(void);
    uint32_t _mdnsEntryNumber;
    lv_indev_t *_registeredMouseDriver;
    bool _toggleMousePointerEnabled;

    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    ~VncServerAsyncServiceClass();
    VncServerAsyncServiceClass(VncServerAsyncServiceClass const&) = delete;         // We don't want Constructor outside
    void operator=(VncServerAsyncServiceClass const&) = delete;                // We don't want new accessible
    static class Kernel::VncServerAsyncServiceClass *getInstance()             // Get the current _instance
    {
        if (!_instance)
            _instance = new Kernel::VncServerAsyncServiceClass();
        return _instance;
    }

    void begin();
};


#endif // VNC_SERVER_SERVICE_H_ //