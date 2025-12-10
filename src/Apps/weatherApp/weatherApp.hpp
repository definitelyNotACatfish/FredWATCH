//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of WeatherApp
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 30.03.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef WEATHER_APP_H_
#define WEATHER_APP_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "apps/AppBaseClass.hpp"
#include "HTTPClient.h"
#include "ArduinoJson.h"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define WEATHER_APP_DEBUG                                                    // If uncommented, debug is used

#ifdef WEATHER_APP_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define WEATHER_APP_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define WEATHER_APP_FLUSH() LOG_FLUSH()
#else
    #define WEATHER_APP_LOG(fmt,...)
    #define WEATHER_APP_FLUSH()
#endif

#define WEATHER_APP_CONFIG_JSON_SIZE        1000                                            // Size of the wethrApp.jsn
#define WEATHER_APP_API_RESPONSE_JSON_SIZE  17000                                           // Size of API returned JSON data
#define WEATHER_APP_CONFIG_JSON             (char*)"/apps/wethrApp/wethrApp.jsn"            // Path to wetherApp.jsn settings
#define WEATHER_APP_CONFIG_MAX_LOCATIONS    1                                               // Maximum number of loadable locations
#define WEATHER_APP_API_STRING              "https://api.open-meteo.com/v1/forecast?latitude=%f&longitude=%f&hourly=wind_speed_10m,uv_index,temperature_2m,precipitation_probability,weathercode,is_day&daily=weathercode,temperature_2m_max,temperature_2m_min,sunrise,sunset,uv_index_max,precipitation_hours,precipitation_probability_max,windspeed_10m_max,winddirection_10m_dominant&forecast_days=4&timezone=%s"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class WeatherApp : private AppBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class WeatherApp *_instance;
    WeatherApp();

    static HTTPClient _httpWeatherApiClient;
    bool _refreshWeatherDataTriggered = false;

    static void loopApp(void);
    static void beginApp(void);
    bool refreshApp(void);

    bool loadAppSettingsFromJson(void);
    String buildUrlByLocationName(String location);
    String resolveUVIndexToReadable(float index);
    String resolveTimezoneToLocation(float timezone);
    lv_img_dsc_t *resolveWmoCodeToPicuture(uint8_t wmoCode, bool isDay);
    const char *resolveUvIndexHint(float uvIndex);
    

    void updateMainScreen(DynamicJsonDocument &apiData);
    void updateRightScreen(DynamicJsonDocument &apiData);
    void updateLeftScreen(DynamicJsonDocument &apiData);
    void updateBottomScreen(DynamicJsonDocument &apiData);

    struct todaysWeatherDataStruct
    {
        struct currentHourDataStruct
        {
            float temperatureInDegC;
            uint8_t wmoWeathercode;
            uint8_t precipitationProbabilityInPercent;
            float uvIndexCode;
            bool isDay;
            float windSpeed10m;
        }current;
        uint8_t wmoWeathercode;
        float temperature2mMin;
        float temperature2mMax;
        float uvIndexCodeMax;                               // UV index see: https://de.wikipedia.org/wiki/UV-Index
        uint8_t precipitationProbabilityInPercentMax;
        uint8_t precipitationHours;
        DateTime sunrise;
        DateTime sunset;
    }_todaysWeatherData;

    struct threeDayForecastDataStruct
    {
        uint8_t wmoWeathercode;
        float temperature2mMin;
        float temperature2mMax;
        float uvIndexCodeMax;                               // UV index see: https://de.wikipedia.org/wiki/UV-Index
        uint8_t precipitationProbabilityInPercentMax;
        uint8_t precipitationHours;
        DateTime sunrise;
        DateTime sunset;
    }_threeDayForecastData[3];

    struct appSettingsStruct
    {
        uint32_t loadedLocationsCount;
        struct locationDataStruct
        {
            bool dataSlotUsed;
            String name;
            double latitude;
            double longitude;
        }locationData[WEATHER_APP_CONFIG_MAX_LOCATIONS];
    }_appSettings;
    


    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    ~WeatherApp();
    WeatherApp(WeatherApp const&) = delete;   // We don't want Constructor outside
    void operator=(WeatherApp const&) = delete;    // We don't want new accessible

    static class WeatherApp *getInstance()
    {
        if (!_instance)
            _instance = new WeatherApp();
        return _instance;
    }

    static void stopApp(void);

    void triggerRefreshWeatherData(){_refreshWeatherDataTriggered = true;}
};




#endif // WEATHER_APP_H_ //


