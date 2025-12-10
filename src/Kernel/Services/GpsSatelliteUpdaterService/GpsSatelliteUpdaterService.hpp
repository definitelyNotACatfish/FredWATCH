#ifndef GPS_SATELLITE_UPDATER_SERVICE_H_
#define GPS_SATELLITE_UPDATER_SERVICE_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"
#include "Kernel/Services/ServiceBaseClass.hpp"
#include "HAL/HalTWatch.hpp"
#include "HTTPClient.h"
#include "casicAgnssAidIni.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define GPS_SATELLITE_UPDATER_SERVICE_DEBUG_OUTPUT_ENABLE

#ifdef GPS_SATELLITE_UPDATER_SERVICE_DEBUG_OUTPUT_ENABLE
    #define GPS_SATELLITE_UPDATER_SERVICE_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define GPS_SATELLITE_UPDATER_SERVICE_FLUSH() LOG_FLUSH()
#else
    #define GPS_SATELLITE_UPDATER_SERVICE_LOG(fmt,...)
    #define GPS_SATELLITE_UPDATER_SERVICE_FLUSH()
#endif

#define GPS_SATELLITE_UPDATER_WIFI_CONNCTION_TIMEOUT_SECONDS        20
#define GPS_SATELLITE_UPDATER_WAIT_TIME_IF_GPS_BOOTED_IN_SECONDS    3
#define GPS_SATELLITE_UPDATER_WAIT_FOR_FIX_TIMEOUT_IN_SECONDS       300
#define GPS_SATELLITE_UPDATER_GEOLOCATION_API                       "http://ip-api.com/json/?fields=lat,lon,status"


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
union doubleToChar
{
    double value;
    char arr[8];
};


//==============================================================================
// Class
//------------------------------------------------------------------------------
class Kernel::GpsSatelliteUpdaterServiceClass : private Kernel::ServiceBaseClass
{
    private:
    enum _stateMachineStatesEnum {idle=0, triggering, waitForWifi, requestGeolocationFromApi, waitForGpsHasBooted, updateGPS, WaitingForGpsFix, finish};

    static class Kernel::GpsSatelliteUpdaterServiceClass *_instance;
    GpsSatelliteUpdaterServiceClass();

    static void loop(void);
    bool _manualTriggerUpdate;
    HTTPClient _geolocationApiClient;
    _stateMachineStatesEnum _loopStatemachineState;
    uint8_t _oldSecondInIdleTriggered;  // Specifically made uint8_t sometimes an loadstoreerror happens in loop when trying to compare to last second of timestamp
    bool _previouslyTriggeredByUsb;
    uint32_t _waitForGpsHasBootedUp;
    DateTime _waitForFixTimeoutInUtc;
    uint32_t _wifiConnectionTimeoutInSeconds;
    POS_LLA_STR _gpsCoordinates;

    void releaseNeededHardware(void);
    void activateNeededHardware(void);
    void checkEverSecondIfFixIsReady(void);
    void checkIfUpdateShouldStart(void);
    void checkIfGpsHasBootedUp();
    DATETIME_STR formatSystemUtcToGpsUtcDateTime(void);
    void sendCasicAgnssAidIniFrame(void);
    void waitForWifiConnection(void);
    bool resolveLocationFromRequest(String rawJsonApiResponse);

    void publishSytemNotification(char *message);

    public:
    ~GpsSatelliteUpdaterServiceClass();

    GpsSatelliteUpdaterServiceClass(GpsSatelliteUpdaterServiceClass const&) = delete;
    void operator=(GpsSatelliteUpdaterServiceClass const&) = delete;

    static class Kernel::GpsSatelliteUpdaterServiceClass *getInstance()
    {
        if (!_instance)
            _instance = new Kernel::GpsSatelliteUpdaterServiceClass();
        return _instance;
    }

    void triggerUpdate(void){ _manualTriggerUpdate = true; }
    void begin();
};

#endif


