//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of SystemNotificationServiceClass
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 26.09.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef SYSTEM_NOTIFICATION_SERVICE_H_
#define SYSTEM_NOTIFICATION_SERVICE_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"
#include "Kernel/Services/ServiceBaseClass.hpp"
#include "HAL/HalTWatch.hpp"
#include "HelperLibraries/EventBusAsync/EventBusAsync.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define SYSTEM_NOTIFICATION_SERVICE_ENABLE_DEBUG

#ifdef SYSTEM_NOTIFICATION_SERVICE_ENABLE_DEBUG
    #define SYSTEM_NOTIFICATION_SERVICE_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define SYSTEM_NOTIFICATION_SERVICE_FLUSH() LOG_FLUSH()
#else
    #define SYSTEM_NOTIFICATION_SERVICE_LOG(fmt,...)
    #define SYSTEM_NOTIFICATION_SERVICE_FLUSH()
#endif


class Kernel::SystemNotificationServiceClass : private Kernel::ServiceBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class Kernel::SystemNotificationServiceClass *_instance;
    SystemNotificationServiceClass();

    EventBusAsync *SystemEventBus;

    static void loop(void);

    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    SystemNotificationServiceClass(SystemNotificationServiceClass const&) = delete;
    void operator=(SystemNotificationServiceClass const&) = delete;
    static class Kernel::SystemNotificationServiceClass *getInstance()
    {
        if (!_instance)
            _instance = new Kernel::SystemNotificationServiceClass();
        return _instance;
    }

    typedef struct
    {
        DateTime creationTime;
        lv_img_dsc_t *image;
        char text[255];
    }systemNotification_t;

    ~SystemNotificationServiceClass();

    void begin();
    bool publish(systemNotification_t systemNotification, uint32_t sizeOfNotification);
    bool subscribe(void (*callback)(systemNotification_t *systemNotification, uint32_t sizeOfNotification)){return SystemEventBus->registerConsumerCallback((void (*)(void *, uint32_t))callback);}
    bool unsubscribe(void (*callback)(systemNotification_t *systemNotification, uint32_t sizeOfNotification)){return SystemEventBus->deleteConsumerCallback((void (*)(void *, uint32_t))callback);}
};




#endif // SYSTEM_NOTIFICATION_SERVICE_H_ //


