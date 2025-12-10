//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "GpsSatelliteUpdaterService.hpp"
#include "Kernel/Kernel.hpp"
#include "Kernel/PowerManager/PowerManager.hpp"
#include "Kernel/Services/TimeSyncService/TimeSyncService.hpp"
#include "ArduinoJson.h"
#include "Kernel/Services/SystemNotificationService/SystemNotificationService.hpp"


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::GpsSatelliteUpdaterServiceClass *Kernel::GpsSatelliteUpdaterServiceClass::_instance = 0;



//==============================================================================
// Constructor
//------------------------------------------------------------------------------
Kernel::GpsSatelliteUpdaterServiceClass::GpsSatelliteUpdaterServiceClass()
{
  registerService(Kernel::GpsSatelliteUpdaterServiceClass::loop,(char*)"GPS satellite updater");
}

Kernel::GpsSatelliteUpdaterServiceClass::~GpsSatelliteUpdaterServiceClass()
{
  unregisterService();
  GPS_SATELLITE_UPDATER_SERVICE_LOG("GPS Sat Updater: Unregistered");
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void Kernel::GpsSatelliteUpdaterServiceClass::begin(void)
{
  _waitForGpsHasBootedUp = 0;
  _oldSecondInIdleTriggered = 0;
  _previouslyTriggeredByUsb = false;
  _manualTriggerUpdate = false;
  _loopStatemachineState = idle;
  _wifiConnectionTimeoutInSeconds = 0;
  _geolocationApiClient.begin(GPS_SATELLITE_UPDATER_GEOLOCATION_API);
  GPS_SATELLITE_UPDATER_SERVICE_LOG("GPS Sat Updater: Begin");
}


void Kernel::GpsSatelliteUpdaterServiceClass::loop(void)
{
  switch (_instance->_loopStatemachineState)
  {
    default:
    case idle:
      if(_instance->_oldSecondInIdleTriggered != HalTWatch::getInstance()->currentRtcTimestamp.second())
      {
        _instance->_oldSecondInIdleTriggered = HalTWatch::getInstance()->currentRtcTimestamp.second();
        _instance->checkIfUpdateShouldStart();
      }
    break;

    case triggering:
      _instance->_manualTriggerUpdate = false;
      _instance->_previouslyTriggeredByUsb = true;
      _instance->_wifiConnectionTimeoutInSeconds = 0;
      _instance->activateNeededHardware();
      _instance->_loopStatemachineState = waitForWifi;
      GPS_SATELLITE_UPDATER_SERVICE_LOG("GPS Sat Updater: Triggered");
    break;

    case waitForWifi:
      if(_instance->_oldSecondInIdleTriggered != HalTWatch::getInstance()->currentRtcTimestamp.second())
      {
        _instance->_oldSecondInIdleTriggered = HalTWatch::getInstance()->currentRtcTimestamp.second();
        _instance->waitForWifiConnection();
      }
    break;

    case requestGeolocationFromApi:      
      if (_instance->_geolocationApiClient.GET() <= 0) 
      {
        GPS_SATELLITE_UPDATER_SERVICE_LOG("GPS Sat Updater: API call for geolocation failed, stopping here");

        _instance->publishSytemNotification((char*)"GPS updater failed: API call failed");
        _instance->_loopStatemachineState = finish;
        break;
      }

      if(_instance->resolveLocationFromRequest(_instance->_geolocationApiClient.getString().c_str()))
      {
        _instance->_loopStatemachineState = waitForGpsHasBooted;
        _instance->_waitForGpsHasBootedUp = 0;
        break;
      }

      GPS_SATELLITE_UPDATER_SERVICE_LOG("GPS Sat Updater: Geolocation API didn't return success");
      _instance->publishSytemNotification((char*)"GPS updater failed: API returned failure");
      _instance->_loopStatemachineState = finish;
    break;

    case waitForGpsHasBooted:
      if(_instance->_oldSecondInIdleTriggered != HalTWatch::getInstance()->currentRtcTimestamp.second())
      {
        _instance->_oldSecondInIdleTriggered = HalTWatch::getInstance()->currentRtcTimestamp.second();
        _instance->checkIfGpsHasBootedUp();
      }
    break;
    
    case updateGPS:
      _instance->sendCasicAgnssAidIniFrame();
      _instance->_loopStatemachineState = WaitingForGpsFix;
      _instance->_waitForFixTimeoutInUtc = Kernel::TimeSyncServiceClass::getInstance()->getUtcDateTime() + TimeSpan(GPS_SATELLITE_UPDATER_WAIT_FOR_FIX_TIMEOUT_IN_SECONDS);
    break;

    case WaitingForGpsFix:
      _instance->checkEverSecondIfFixIsReady();
    break;

    case finish:
      _instance->releaseNeededHardware();
      _instance->_loopStatemachineState = idle;
      GPS_SATELLITE_UPDATER_SERVICE_LOG("GPS Sat Updater: Update finished. See previous messages if been successful");
    break;
  }
}


DATETIME_STR Kernel::GpsSatelliteUpdaterServiceClass::formatSystemUtcToGpsUtcDateTime(void)
{
  DateTime localUtc = Kernel::TimeSyncServiceClass::getInstance()->getUtcDateTime();
  DATETIME_STR gpsDateTime;

  gpsDateTime.day = localUtc.day();
  gpsDateTime.month = localUtc.month();
  gpsDateTime.year = localUtc.year();
  gpsDateTime.hour = localUtc.hour();
  gpsDateTime.minute = localUtc.minute();
  gpsDateTime.second = localUtc.second();
  gpsDateTime.ms = 0;
  gpsDateTime.valid = 1;

  return gpsDateTime;
}


void Kernel::GpsSatelliteUpdaterServiceClass::activateNeededHardware(void)
{
  Kernel::PowerManagerClass::getInstance()->subscribe(POWER_MANAGER_ESP_ACTIVE);
  Kernel::PowerManagerClass::getInstance()->activate(POWER_MANAGER_ESP_WIFI);
  Kernel::PowerManagerClass::getInstance()->activate(POWER_MANAGER_PER_GPS);
}


void Kernel::GpsSatelliteUpdaterServiceClass::releaseNeededHardware(void)
{
  Kernel::PowerManagerClass::getInstance()->unsubscribe(POWER_MANAGER_ESP_ACTIVE);
  Kernel::PowerManagerClass::getInstance()->deactivate(POWER_MANAGER_ESP_WIFI);
  Kernel::PowerManagerClass::getInstance()->deactivate(POWER_MANAGER_PER_GPS);
}


void Kernel::GpsSatelliteUpdaterServiceClass::checkEverSecondIfFixIsReady(void)
{
  if(_oldSecondInIdleTriggered != HalTWatch::getInstance()->currentRtcTimestamp.second())
  {
    _oldSecondInIdleTriggered = HalTWatch::getInstance()->currentRtcTimestamp.second();
    
    if(!HalTWatch::getInstance()->power.isVBUSPlug()
      || Kernel::PowerManagerClass::getInstance()->getSubscribers(POWER_MANAGER_ESP_WIFI) == 0
      || Kernel::PowerManagerClass::getInstance()->getSubscribers(POWER_MANAGER_PER_GPS) == 0
      || _waitForFixTimeoutInUtc <= Kernel::TimeSyncServiceClass::getInstance()->getUtcDateTime())
    {
      GPS_SATELLITE_UPDATER_SERVICE_LOG("GPS Sat Updater: An error happend, like timeout or gps off, wifi off, usb unplug");
      _instance->publishSytemNotification((char*)"GPS updater failed: timeout or so");
      _loopStatemachineState = finish;
      return;
    }

    if(HalTWatch::getInstance()->gps.fixedType.value() >= HalTWatch::getInstance()->gps.fixedType._2D)
    {
      GPS_SATELLITE_UPDATER_SERVICE_LOG("GPS Sat Updater: Yay GPS got an fix!");
      _loopStatemachineState = finish;
      return;
    }
  }
}


void Kernel::GpsSatelliteUpdaterServiceClass::checkIfUpdateShouldStart(void)
{
  if(HalTWatch::getInstance()->power.isVBUSPlug()
    && Kernel::PowerManagerClass::getInstance()->isReady(POWER_MANAGER_ESP_WIFI)
    && Kernel::PowerManagerClass::getInstance()->isReady(POWER_MANAGER_PER_GPS)
    && (!_previouslyTriggeredByUsb || _manualTriggerUpdate))
  {
    _loopStatemachineState = triggering;
    return;
  }

  if(!HalTWatch::getInstance()->power.isVBUSPlug() && _previouslyTriggeredByUsb)
  {
    _previouslyTriggeredByUsb = false;
    GPS_SATELLITE_UPDATER_SERVICE_LOG("GPS Sat Updater: Reset _previouslyTriggeredByUsb");
  }
}


void Kernel::GpsSatelliteUpdaterServiceClass::sendCasicAgnssAidIniFrame(void)
{
  char aidIniMessage[66];

  casicAgnssAidIni(formatSystemUtcToGpsUtcDateTime(), _gpsCoordinates, &aidIniMessage[0]);
  HalTWatch::getInstance()->gpsWrite(&aidIniMessage[0], 66);
  GPS_SATELLITE_UPDATER_SERVICE_LOG("GPS Sat Updater: Casic AGNSS aid ini send");
}


void Kernel::GpsSatelliteUpdaterServiceClass::checkIfGpsHasBootedUp(void)
{
  if(_waitForGpsHasBootedUp == (GPS_SATELLITE_UPDATER_WAIT_TIME_IF_GPS_BOOTED_IN_SECONDS - 1))
  {
    GPS_SATELLITE_UPDATER_SERVICE_LOG("GPS Sat Updater: GPS should have booted up"); 
    _loopStatemachineState = updateGPS;
    return;
  }
  
  _waitForGpsHasBootedUp++;
}


void Kernel::GpsSatelliteUpdaterServiceClass::waitForWifiConnection(void)
{
  if(HalTWatch::getInstance()->wifi->isConnected())
  {
    _loopStatemachineState = requestGeolocationFromApi;
    GPS_SATELLITE_UPDATER_SERVICE_LOG("GPS Sat Updater: Wifi is connected, stepping further");
    return;
  }

  if(_wifiConnectionTimeoutInSeconds >= (GPS_SATELLITE_UPDATER_WIFI_CONNCTION_TIMEOUT_SECONDS-1))
  {
    _loopStatemachineState = finish;
    GPS_SATELLITE_UPDATER_SERVICE_LOG("GPS Sat Updater: Failed to connect to wifi, stop here");
    _instance->publishSytemNotification((char*)"GPS updater failed: No Wifi");
    return;
  }
  _wifiConnectionTimeoutInSeconds++;
}


bool Kernel::GpsSatelliteUpdaterServiceClass::resolveLocationFromRequest(String rawJsonApiResponse)
{
  DynamicJsonDocument geolocationApiJsonData(256);
  DeserializationError jsonDeserilizationError;
  
  GPS_SATELLITE_UPDATER_SERVICE_LOG("GPS Sat Updater: Geolocation raw answer \"%s\"", rawJsonApiResponse.c_str());

  jsonDeserilizationError = deserializeJson(geolocationApiJsonData, rawJsonApiResponse);
  if(jsonDeserilizationError != DeserializationError::Ok)
  {
    GPS_SATELLITE_UPDATER_SERVICE_LOG("GPS Sat Updater: Couldn't decode Geolocation API JSON format: %s", jsonDeserilizationError.c_str());
    _instance->publishSytemNotification((char*)"GPS updater failed: API decoding error");
    _instance->_loopStatemachineState = finish;
    return false;
  }

  _gpsCoordinates.lat = geolocationApiJsonData["lat"] | 0.0;
  _gpsCoordinates.lon = geolocationApiJsonData["lon"] | 0.0;
  _gpsCoordinates.alt = 0;
  _gpsCoordinates.valid = 1;
  GPS_SATELLITE_UPDATER_SERVICE_LOG("GPS Sat Updater: Geolocation API returned: Lat: %3.5f Lon: %3.5f", _gpsCoordinates.lat, _gpsCoordinates.lon);
        
  return strncmp((geolocationApiJsonData["status"]|""), "success", 10) == 0 ? true : false;
}


void Kernel::GpsSatelliteUpdaterServiceClass::publishSytemNotification(char *message)
{
  LV_IMG_DECLARE(ui_img_gpsicon32px_png);
  Kernel::SystemNotificationServiceClass::systemNotification_t notificationMessage;
  notificationMessage.image = (lv_img_dsc_t*)&ui_img_gpsicon32px_png;
  strncpy(notificationMessage.text, message, sizeof(notificationMessage.text)-1);

  Kernel::SystemNotificationServiceClass::getInstance()->publish(notificationMessage, sizeof(notificationMessage));
}