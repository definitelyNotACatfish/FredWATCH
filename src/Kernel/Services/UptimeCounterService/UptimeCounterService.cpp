//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of UptimeCounterServiceClass
///
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 06.06.2022 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "UptimeCounterService.hpp"


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::UptimeCounterServiceClass *Kernel::UptimeCounterServiceClass::_instance = 0;


//==============================================================================
// Constructor
//------------------------------------------------------------------------------
Kernel::UptimeCounterServiceClass::UptimeCounterServiceClass()
{
  registerService(Kernel::UptimeCounterServiceClass::loop,(char*)"UptimeCounter Service");
}

Kernel::UptimeCounterServiceClass::~UptimeCounterServiceClass()
{
  unregisterService();
  UPTIMECOUNTER_SERVICE_LOG("UptimeCounter Service: Unregistered");
}


//==============================================================================
// Functions
//------------------------------------------------------------------------------
void Kernel::UptimeCounterServiceClass::begin(void)
{
  _uptimeInMilliSeconds = millis(); 
  _lastMillis = millis();
  UPTIMECOUNTER_SERVICE_LOG("UptimeCounter Service: Begin");
}

void Kernel::UptimeCounterServiceClass::loop(void)
{
    uint32_t localMillis = millis();

    // millis() has overflown
    if(_instance->_lastMillis > localMillis)
    {
      // Get last millis before overflow and add the millis since overflow
      _instance->_uptimeInMilliSeconds += (0xffffffff - _instance->_lastMillis) + localMillis;
      _instance->_lastMillis = localMillis;
      return;
    }

    // uint64_t cast needed, it seems the compiler is optimizing out an and illegal instruction is created
    _instance->_uptimeInMilliSeconds += ((uint64_t)localMillis - _instance->_lastMillis);
    _instance->_lastMillis = localMillis;
     UPTIMECOUNTER_SERVICE_LOG_EXTENDED("UptimeCounter Service: Second loop");
}

String Kernel::UptimeCounterServiceClass::getUptimeAsString(void)
{
  uint64_t uptimeInSecondsLocal = getUptimeInSeconds();
		
  uint32_t years = uptimeInSecondsLocal / (86400UL*365);
  uptimeInSecondsLocal -= years * (86400UL*365);
  
  uint32_t days = uptimeInSecondsLocal / 86400UL;
  uptimeInSecondsLocal -= days * 86400UL;

  uint32_t hours = uptimeInSecondsLocal / 3600;
  uptimeInSecondsLocal -= hours * 3600;
  
  uint32_t minutes = uptimeInSecondsLocal / 60;
  uptimeInSecondsLocal -= minutes * 60;
  
  uint32_t seconds = uptimeInSecondsLocal;
  
  char printedString[50] = {0};
  snprintf(printedString, sizeof(printedString)-1, "%uy %ud %uh %um %us", years, days, hours, minutes, seconds);

  String returnValue(printedString);
  return returnValue;
}