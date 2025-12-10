//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of TimeSyncServiceClass
///
/// Managing the system time via GPS or WIFI and Timezone
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: Monday October 31st 2022 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "TimeSyncService.hpp"
#include "HelperLibraries/JsonLoader/JsonLoader.hpp"
#include "Kernel/PowerManager/PowerManager.hpp"
#include "HAL/HalTWatch.hpp"


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::TimeSyncServiceClass *Kernel::TimeSyncServiceClass::_instance = 0;                    // Instance to 0
bool Kernel::TimeSyncServiceClass::_manualTriggerTimeSync = false;                             // manually trigger to false
WiFiUDP Kernel::TimeSyncServiceClass::_ntpUDP;                                                // NTP client
NTPClient *Kernel::TimeSyncServiceClass::_timeClient = NULL;                                  // Time client


//==============================================================================
// Constructor
//------------------------------------------------------------------------------
Kernel::TimeSyncServiceClass::TimeSyncServiceClass()
{
  registerService(Kernel::TimeSyncServiceClass::loop,(char*)"TimeSync Service");
}

Kernel::TimeSyncServiceClass::~TimeSyncServiceClass()
{
  unregisterService();
  TIMESYNC_SERVICE_LOG("TimeSync Service: Unregistered");
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
bool Kernel::TimeSyncServiceClass::begin(void)
{
  JsonLoader timeSyncJsonLoader;
  DynamicJsonDocument config(TIMESYNC_JSON_SIZE);

  // Load JSON return false if error occured
  if(!timeSyncJsonLoader.load(TIMESYNC_JSON, config))
  {
    TIMESYNC_SERVICE_LOG("TimeSync Service: Could not load JSON from card");
    return false;
  }

  // Load settings from JSON
  _timeSyncSettings.useNTP = config["useNTP"]|TIMESYNC_USE_NTP_DEFAULT;
  _timeSyncSettings.useGPS = config["useGPS"]|TIMESYNC_USE_GPS_DEFAULT;
  _timeSyncSettings.syncIntervalSeconds = config["syncIntervalSeconds"]|TIMESYNC_SYNC_INTERVAL_SECONDS;
  _timeSyncSettings.timezone = config["timezone"]|TIMESYNC_TIMEZONE;
  _timeSyncSettings.useDaylightSavingTime = config["useDaylightSavingTime"]|TIMESYNC_USE_DAYLIGHT_SAVING_TIME;
  _timeSyncSettings.retryTimeSeconds = config["retryTimeSeconds"]|TIMESYNC_RETRY_TIME_SECONDS;
  strncpy(_timeSyncSettings.ntpAddress,config["ntpAddress"]|TIMESYNC_DEFAULT_NTP_ADDRESS,sizeof(_timeSyncSettings.ntpAddress)-1);
  _timeSyncSettings.timeoutSeconds = config["timeoutSeconds"]|TIMESYNC_DEFAULT_TIMEOUT_SECONDS;

  // retryTimeSeconds must be greater than timeoutSeconds in order to work properly
  if(_timeSyncSettings.retryTimeSeconds <= _timeSyncSettings.timeoutSeconds)
  {
    uint32_t retryTimeSecondsFixed = _timeSyncSettings.timeoutSeconds + 30;
    TIMESYNC_SERVICE_LOG("TimeSync Service: retryTimeSeconds %u must be >= timeoutSeconds %u. Set to %us to work properly",
                          _timeSyncSettings.retryTimeSeconds,
                          _timeSyncSettings.timeoutSeconds,
                          retryTimeSecondsFixed);
    _timeSyncSettings.retryTimeSeconds = retryTimeSecondsFixed;
  }

  // Unload json loader data
  timeSyncJsonLoader.unload();

  TIMESYNC_SERVICE_LOG("TimeSync Service: useNTP: %s, NTP server: %s, useGPS: %s, syncTime: %u, retryTime: %u, timezone: %2.2f, use summertime: %s, timeout: %us", _timeSyncSettings.useNTP?"true":"false",_timeSyncSettings.ntpAddress,_timeSyncSettings.useGPS?"true":"false",_timeSyncSettings.syncIntervalSeconds,_timeSyncSettings.retryTimeSeconds,_timeSyncSettings.timezone,_timeSyncSettings.useDaylightSavingTime?"true":"false",_timeSyncSettings.timeoutSeconds);
  
  // If daylight saving is enabled, calc if summertime
  if (_timeSyncSettings.useDaylightSavingTime)
  {
    _isSummertime = calcIfDateIsInSummertime(HalTWatch::getInstance()->currentRtcTimestamp);                                                    // Check if current date is allready in summertime or not
  }

  _manualTriggerTimeSync = false;                                                                                          // Manual trigger to false

  // RTC is leading time provider. This is only done that the SD library inserts the correct timestamp to the files and folders
  // The ESP internal time is UTC only, so we convert the RTCs localtime to UTC
  uint32_t secondstime = (HalTWatch::getInstance()->currentRtcTimestamp.secondstime()+SECONDS_FROM_1970_TO_2000)-(_timeSyncSettings.timezone*3600.0);
  timeval epoch = { (time_t)secondstime, 0 };   // only seconds, no millis
  settimeofday(&epoch, NULL);           // Set ESP internal time

  // UTP client init, set server address
  _timeClient = new NTPClient(_ntpUDP);
  _timeClient->begin();
  _timeClient->setPoolServerName(&_timeSyncSettings.ntpAddress[0]);

  return true;
}

void Kernel::TimeSyncServiceClass::loop(void)
{
  DateTime ts;
  static uint8_t stateMachine = idle;                                                                // First init of statemachine is idle
  static uint32_t nextRun = 0;                                                                       // Next runtime as seconds timestamp
  static uint32_t lastSecond = 0;                                                                    // Save last second here

  static uint32_t timeoutSeconds=0;                                                                  // Timeout in s
  static uint32_t lastSecondTimeout=0;                                                               // Last second saved to count timeout seconds
  static uint32_t timeoutCounter = 0;                                                                // Count the amount of timeouts

  ts = HalTWatch::getInstance()->currentRtcTimestamp;                                                // Save Timestamp for this loop here

  switch (stateMachine)
  {
    // Default always to idle
    default:
    case idle:
      if (lastSecond != ts.second())                                                                 // To aviod continous checking, check only every second
      {
        lastSecond = ts.second();                                                                    // Update last second

        // Automatic toggle from winter- to summertime and back
        if(Kernel::TimeSyncServiceClass::getInstance()->_timeSyncSettings.useDaylightSavingTime)
        {
          //TIMESYNC_SERVICE_LOG("TimeSync service: Checking if summertime can be changed");
          // Last Sunday of March at 2:00 start of summertime
          if (ts.day() >= 25 
          && ts.day() <= 31 
          && ts.month() == 3 
          && ts.dayOfTheWeek() == 0 
          && ts.hour() == 2 
          && Kernel::TimeSyncServiceClass::getInstance()->_isSummertime == false)
          {
            Kernel::TimeSyncServiceClass::getInstance()->_isSummertime = true;
            DateTime dateTimeTmp((int32_t)ts.secondstime() + 3600 + SECONDS_FROM_1970_TO_2000);      // Adjust with +1 hour
            HalTWatch::getInstance()->adjustRtc(dateTimeTmp);                                                    // Adjust RTC
            TIMESYNC_SERVICE_LOG("TimeSync service: Summertime now enabled");
          }
  				// Last Sunday of October at 3:00 wintertime starts
          if (ts.day() >= 25 
          && ts.day() <= 31
          && ts.month() == 10 
          && ts.dayOfTheWeek() == 0 
          && ts.hour()== 3 
          && Kernel::TimeSyncServiceClass::getInstance()->_isSummertime)	
          {
            Kernel::TimeSyncServiceClass::getInstance()->_isSummertime = false;
            DateTime dateTimeTmp((int32_t)ts.secondstime() - 3600 + SECONDS_FROM_1970_TO_2000);                             // Adjust with -1 hour
            HalTWatch::getInstance()->adjustRtc(dateTimeTmp);                                                                            // Adjust RTC
            TIMESYNC_SERVICE_LOG("TimeSync service: Wintertime now enabled");
          }
        }       

        uint32_t secondstime = ts.secondstime();                                                                             // Convert time to senconds since 1.1.2000
        if((nextRun <= secondstime) || _manualTriggerTimeSync)                                                                // If next run should be startet
        {
          _manualTriggerTimeSync = false;                                                                                     // Reset manual trigger
          nextRun = secondstime + Kernel::TimeSyncServiceClass::getInstance()->_timeSyncSettings.syncIntervalSeconds;         // Calc next runtime                                                                        
          stateMachine = syncStart;                                                                                          // Change statemachine to sync
          TIMESYNC_SERVICE_LOG("TimeSync service: Next sync triggered, changing statemachine to sync");
        }
      }
      break;

    // On sync start keep esp on and proceed to try    
    case syncStart:
      Kernel::PowerManagerClass::getInstance()->subscribe(POWER_MANAGER_ESP_ACTIVE);    // Keep ESP running
      Kernel::PowerManagerClass::getInstance()->activate(POWER_MANAGER_PER_GPS);        // Turn GPS in active, if it was in sleep mode
      Kernel::PowerManagerClass::getInstance()->activate(POWER_MANAGER_ESP_WIFI);       // Activate WIFI

      stateMachine = syncTry;
      TIMESYNC_SERVICE_LOG("TimeSync service: Sync has now stared");
      break;

    case syncTry:
      //TIMESYNC_SERVICE_LOG("TimeSync service: Try to sync");
      // Check if GPS is ready to be used and can be used to update time
      if(Kernel::PowerManagerClass::getInstance()->isReady(POWER_MANAGER_PER_GPS) 
      && Kernel::PowerManagerClass::getInstance()->isActive(POWER_MANAGER_PER_GPS) 
      && Kernel::TimeSyncServiceClass::getInstance()->_timeSyncSettings.useGPS)
      {
        // Keep GPS running, till it gets an positive result
        if(HalTWatch::getInstance()->gps.date.isUpdated() && 
           HalTWatch::getInstance()->gps.date.isValid() &&
           HalTWatch::getInstance()->gps.date.age()<=1000 && 
           HalTWatch::getInstance()->gps.time.isUpdated() && 
           HalTWatch::getInstance()->gps.time.isValid() && 
           HalTWatch::getInstance()->gps.time.age()<=1000)
        {
          TIMESYNC_SERVICE_LOG("TimeSync service: New time via GPS received");
          stateMachine = syncSuccess;
          nextRun = ts.secondstime() + Kernel::TimeSyncServiceClass::getInstance()->_timeSyncSettings.syncIntervalSeconds;            // Calc next runtime                                                                        
          
          // GPS dateTime is UTC convert to local and save it
          DateTime utc(HalTWatch::getInstance()->gps.date.year(),
          HalTWatch::getInstance()->gps.date.month(),
          HalTWatch::getInstance()->gps.date.day(),
          HalTWatch::getInstance()->gps.time.hour(),
          HalTWatch::getInstance()->gps.time.minute(),
          HalTWatch::getInstance()->gps.time.second());
          Kernel::TimeSyncServiceClass::getInstance()->adjustRtcFromUtcToLocal(utc);
          break;
        }
      }

      // Check if WIFI is ready to use and if NTP is allowed
      if(Kernel::PowerManagerClass::getInstance()->isReady(POWER_MANAGER_ESP_WIFI) 
      && Kernel::PowerManagerClass::getInstance()->isActive(POWER_MANAGER_ESP_WIFI) 
      && Kernel::TimeSyncServiceClass::getInstance()->_timeSyncSettings.useNTP)
      {
        // Keep running till wifi gets an positive result
        if(HalTWatch::getInstance()->wifi->isConnected())
        {
          // Get time via NTP and set clock by positive result
          if(_timeClient->forceUpdate())
          {
            // Convert Espressif time format to DateTime
            DateTime utc(_timeClient->getEpochTime());

            char str[40] = {"DD.MM.YYYY hh:mm:ss"};                // Input and output string
            utc.toString(str);
            TIMESYNC_SERVICE_LOG("TimeSync service: New time \"%s\" via WIFI received",str);
            stateMachine = syncSuccess;
            nextRun = ts.secondstime() + Kernel::TimeSyncServiceClass::getInstance()->_timeSyncSettings.syncIntervalSeconds;            // Calc next runtime                                                                        
            
            // GPS dateTime is UTC convert to local and save it
            Kernel::TimeSyncServiceClass::getInstance()->adjustRtcFromUtcToLocal(utc);
            break;
          }
        }
      }

      // An sync has to happen, but no interface to get date and time is on, or timeout, reduce snyc time to retry time only
      if((!Kernel::PowerManagerClass::getInstance()->isReady(POWER_MANAGER_ESP_WIFI) 
      && !Kernel::PowerManagerClass::getInstance()->isActive(POWER_MANAGER_ESP_WIFI)
      && !Kernel::PowerManagerClass::getInstance()->isReady(POWER_MANAGER_PER_GPS)
      && !Kernel::PowerManagerClass::getInstance()->isActive(POWER_MANAGER_PER_GPS))
      || (timeoutSeconds >= Kernel::TimeSyncServiceClass::getInstance()->_timeSyncSettings.timeoutSeconds))      
      {
        TIMESYNC_SERVICE_LOG("TimeSync service: No interface is ready or timeout happend for time sync");
        stateMachine = syncFinish;

        if(timeoutCounter >= 3)
        {
          // More than 3 timeouts in a row, wait 3 times longer to resync
          uint32_t retryTimeExtended = Kernel::TimeSyncServiceClass::getInstance()->_timeSyncSettings.retryTimeSeconds*3;                // Calc extended retry time
          nextRun = ts.secondstime() + retryTimeExtended;                                                                               // Calc next runtime                                                                        
          TIMESYNC_SERVICE_LOG("TimeSync service: %u timeouts in a row, extending retry time to %us",timeoutCounter,retryTimeExtended);
        }
        else
        {
          // If timeoutCounter is smaller than 3 use the normal retrytime
          nextRun = ts.secondstime() + Kernel::TimeSyncServiceClass::getInstance()->_timeSyncSettings.retryTimeSeconds;            // Calc next runtime                                                                        
          TIMESYNC_SERVICE_LOG("TimeSync service: Setting retry time to %us",Kernel::TimeSyncServiceClass::getInstance()->_timeSyncSettings.retryTimeSeconds);
        }

        // count up the timeouts
        timeoutCounter++;

        break;
      }

      // Count the timeout
      if(lastSecondTimeout != ts.second())
      {
        lastSecondTimeout = ts.second();
        timeoutSeconds++;
      }
      break;

    // On success fall through case
    case syncSuccess:
      timeoutCounter = 0;                                                                 // On success reset timeout counter
    case syncFinish:
      lastSecondTimeout=0;                                                                // Reset last timeout second
      timeoutSeconds = 0;                                                                 // Reset timeout counter seconds
      Kernel::PowerManagerClass::getInstance()->unsubscribe(POWER_MANAGER_ESP_ACTIVE);    // Release ESP in sleep from our side
      Kernel::PowerManagerClass::getInstance()->deactivate(POWER_MANAGER_PER_GPS);        // Turn GPS in in standby
      Kernel::PowerManagerClass::getInstance()->deactivate(POWER_MANAGER_ESP_WIFI);       // Release WIFI

      stateMachine = idle;
      TIMESYNC_SERVICE_LOG("TimeSync service: sync has finished");
      break;
  }
}

void Kernel::TimeSyncServiceClass::triggerTimeSync(void)
{
  _manualTriggerTimeSync = true;                                       // Set trigger to true
}

void Kernel::TimeSyncServiceClass::adjustRtcFromUtcToLocal(DateTime utc)
{
  TIMESYNC_SERVICE_LOG("TimeSync service: UTC time to set RTC: %02u:%02u:%02u %02u.%02u.%04u",utc.hour(),utc.minute(),utc.second(),utc.day(),utc.month(),utc.year());
  DateTime dt1 = getLocalFromUtc(utc);
  
  TIMESYNC_SERVICE_LOG("TimeSync service: Adjusted RTC to local time: %02u:%02u:%02u %02u.%02u.%04u",dt1.hour(),dt1.minute(),dt1.second(),dt1.day(),dt1.month(),dt1.year());
  HalTWatch::getInstance()->adjustRtc(dt1);
}

bool Kernel::TimeSyncServiceClass::calcIfDateIsInSummertime(DateTime dt)
{
  DateTime summerTimeStart(dt.year(),3,25,2,0,0);              // Set to first possible day in march this year
  DateTime winterTimeStart(dt.year(),10,25,3,0,0);             // Set to first possible day in october this year
  
  uint8_t dayOfWeek = summerTimeStart.dayOfTheWeek();          // Save time and use variable
  if(dayOfWeek != 0)                                           // Summertime start not found on beginning
  {
    // 31 = last day; dayOfWeek-1 = if dOW is a Monday then we know the 31 must be a sunday, so - 1 to compensate the Monday and keep 31
    summerTimeStart = DateTime(dt.year(),3,31-(dayOfWeek-1),2,0,0);
  }
  #ifdef TIMESYNC_SERVICE_DEBUG
    char str[40] = {"DD.MM.YYYY hh:mm:ss"};               // Copy format in it
    summerTimeStart.toString(str);                       // Print string
  #endif
  TIMESYNC_SERVICE_LOG("TimeSync service: Summertime start \"%s\"",str);

  dayOfWeek = winterTimeStart.dayOfTheWeek();                  // Save time and use variable
  if(dayOfWeek != 0)                                           // Summertime start not found on beginning
  {
    // Same explanation as summerTimeStart
    winterTimeStart = DateTime(dt.year(),10,31-(dayOfWeek-1),3,0,0);
  }
  #ifdef TIMESYNC_SERVICE_DEBUG
    strcpy(str,"DD.MM.YYYY hh:mm:ss");      // Copy format in it
    winterTimeStart.toString(str);                       // Print string
  #endif
  TIMESYNC_SERVICE_LOG("TimeSync service: Wintertime start \"%s\"",str);

  // Print timestamp to string as debug
  #ifdef TIMESYNC_SERVICE_DEBUG
    strcpy(str,"DD.MM.YYYY hh:mm:ss");      // Copy format in it
    dt.toString(str);                       // Print string
  #endif

  // If we are greater or equal than summerTimeStart and smaller than winterTimeStart its summer time
  if((dt >= summerTimeStart) && (dt < winterTimeStart))
  {
    TIMESYNC_SERVICE_LOG("TimeSync service: Asked date \"%s\" is in summertime",str);
    return true;
  }

  TIMESYNC_SERVICE_LOG("TimeSync service: Asked date \"%s\" is in wintertime",str);
  return false;
}

DateTime Kernel::TimeSyncServiceClass::getUtcDateTime(void)
{
  // Take local time, substract timezone
  uint32_t seconds = HalTWatch::getInstance()->currentRtcTimestamp.secondstime() - (3600.0*_timeSyncSettings.timezone) + SECONDS_FROM_1970_TO_2000;      // Adjust with timezone
  DateTime dt1(seconds);                                                                                    // Calc new date time including time zone

  if(_timeSyncSettings.useDaylightSavingTime)                                                                // If daylight saving time is used
  {
    // Set summertime bit accordingly
    _isSummertime = calcIfDateIsInSummertime(dt1);                                                           // Check if time including timezone is summertime
    
    // If summertime add 3600 else keep the current time
    seconds -= _isSummertime ? 3600:0;                                                                       // Add one hour
  }
  dt1 = seconds;                                                                                            // reset variable with new value
  TIMESYNC_SERVICE_LOG("TimeSync service: UTC time is: %02u:%02u:%02u %02u.%02u.%04u",dt1.hour(),dt1.minute(),dt1.second(),dt1.day(),dt1.month(),dt1.year());

  // Return utc time
  return dt1;
}

DateTime Kernel::TimeSyncServiceClass::getLocalFromUtc(DateTime utc)
{
  // Add timezone to UTC. Values are treated as fload and the result casted to uint32_t
  uint32_t seconds = utc.secondstime() + (3600.0*_timeSyncSettings.timezone) + SECONDS_FROM_1970_TO_2000;      // Adjust with timezone

  DateTime dt1(seconds);                                                                                    // Calc new date time including time zone

  if(_timeSyncSettings.useDaylightSavingTime)                                                                // If daylight saving time is used
  {
    // Set summertime bit accordingly
    _isSummertime = calcIfDateIsInSummertime(dt1);                                                           // Check if time including timezone is summertime
    
    // If summertime add 3600 else keep the current time
    seconds += _isSummertime ? 3600:0;                                                                       // Add one hour
  }
  dt1 = seconds;                                                                                            // reset variable with new value
  TIMESYNC_SERVICE_LOG("TimeSync service: Local time from UTC is: %02u:%02u:%02u %02u.%02u.%04u",dt1.hour(),dt1.minute(),dt1.second(),dt1.day(),dt1.month(),dt1.year());

  return dt1;
}
