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
#include "NotificationConsumer.hpp"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::GuiServiceClass::NotificationConsumer *Kernel::GuiServiceClass::NotificationConsumer::_instance = 0;


//==============================================================================
// Functions
//------------------------------------------------------------------------------
void Kernel::GuiServiceClass::NotificationConsumer::begin(void)
{
    Kernel::SystemNotificationServiceClass::getInstance()->subscribe(consumeNotification);
    _systemNotificationReceived = false;
}


void Kernel::GuiServiceClass::NotificationConsumer::loop(void)
{
    if(!_systemNotificationReceived)
        { return; }

    _systemNotificationReceived = false;

    DateTime notificationDateTime = _systemNotification.creationTime;
    char displayedText[255] = {0};
    snprintf(displayedText, sizeof(displayedText), "%02u.%02u.%04u %02u:%02u:\n%.*s", 
        notificationDateTime.day(),
        notificationDateTime.month(),
        notificationDateTime.year(),
        notificationDateTime.hour(),
        notificationDateTime.minute(),
        strlen(_systemNotification.text),
        (char*)_systemNotification.text);

    lv_obj_t *eventEntry = lv_list_add_btn(notificationList, _systemNotification.image, displayedText);
    lv_obj_add_event_cb(eventEntry, deleteNotificationFromList, LV_EVENT_CLICKED, NULL);
    HalTWatch::getInstance()->vibrate(HAL_PATTERN_BUZZ_3_60);
}


void Kernel::GuiServiceClass::NotificationConsumer::deleteNotificationFromList(lv_event_t *event)
{
    lv_obj_del(event->target);
}


void Kernel::GuiServiceClass::NotificationConsumer::consumeNotification(SystemNotificationServiceClass::systemNotification_t *data, uint32_t sizeOfData)
{
    #warning every modification to lvgl must be done in the task where lv_timer is called
    memcpy((void*)&_instance->_systemNotification, data, sizeOfData);
    _instance->_systemNotificationReceived = true;
}
