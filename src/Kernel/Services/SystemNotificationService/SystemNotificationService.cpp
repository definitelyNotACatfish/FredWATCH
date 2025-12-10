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



//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "SystemNotificationService.hpp"


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::SystemNotificationServiceClass *Kernel::SystemNotificationServiceClass::_instance = 0;

//==============================================================================
// Constructor
//------------------------------------------------------------------------------
Kernel::SystemNotificationServiceClass::SystemNotificationServiceClass()
{
  registerService(Kernel::SystemNotificationServiceClass::loop,(char*)"System notification service");
}

Kernel::SystemNotificationServiceClass::~SystemNotificationServiceClass()
{
  unregisterService();
  SYSTEM_NOTIFICATION_SERVICE_LOG("System notification service: Unregistered");
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void Kernel::SystemNotificationServiceClass::begin(void)
{
  SystemEventBus = new EventBusAsync("SystemNotificationBus");
}


void Kernel::SystemNotificationServiceClass::loop(void)
{

}

bool Kernel::SystemNotificationServiceClass::publish(systemNotification_t systemNotification, uint32_t sizeOfData)
{
  systemNotification.creationTime = HalTWatch::getInstance()->currentRtcTimestamp;
  return SystemEventBus->publish(&systemNotification, sizeOfData);
}
