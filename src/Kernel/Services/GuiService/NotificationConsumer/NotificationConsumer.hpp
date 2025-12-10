// $Author: FKSN $
// $Change: $
// $DateTime: 22.08.2023 $
//
// Creator: 
// Compiler: PlatformIO 
//-----------------------------------------------------------------------------

#ifndef NOTIFICATION_CONSUMER_H_
#define NOTIFICATION_CONSUMER_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "../GuiService.hpp"
#include "Kernel/Services/SystemNotificationService/SystemNotificationService.hpp"

//==============================================================================
// Global Defines
//------------------------------------------------------------------------------

#define ENABLE_NOTIFICATION_CONSUMER_DEBUG_OUTPUT

#ifdef ENABLE_NOTIFICATION_CONSUMER_DEBUG_OUTPUT
    #define GUI_NOTIFICATION_CONSUMER_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define GUI_NOTIFICATION_CONSUMER_FLUSH() LOG_FLUSH()
#else
    #define GUI_NOTIFICATION_CONSUMER_LOG(fmt,...)
    #define GUI_NOTIFICATION_CONSUMER_FLUSH()
#endif


//==============================================================================
// Functions
//------------------------------------------------------------------------------
class Kernel::GuiServiceClass::NotificationConsumer
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static Kernel::GuiServiceClass::NotificationConsumer *_instance;
    NotificationConsumer(){};

    static void deleteNotificationFromList(lv_event_t *event);
    static void consumeNotification(SystemNotificationServiceClass::systemNotification_t *data, uint32_t sizeOfData);
    SystemNotificationServiceClass::systemNotification_t _systemNotification;
    bool _systemNotificationReceived;



    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:    
    NotificationConsumer(NotificationConsumer const&) = delete;                    // We don't want Constructor outside
    void operator=(NotificationConsumer const&)  = delete;                         // We don't want new accessible
    static class Kernel::GuiServiceClass::NotificationConsumer *getInstance()      // Get the current _instance
    {
        if (!_instance)
            _instance = new Kernel::GuiServiceClass::NotificationConsumer();
        return _instance;
    }
    void begin(void);
    void loop(void);
};




#endif


