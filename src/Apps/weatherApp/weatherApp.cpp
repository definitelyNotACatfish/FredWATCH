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


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "weatherApp.hpp"
#include "HAL/HalTWatch.hpp"
#include "ui.h"
#include "HelperLibraries/JsonLoader/JsonLoader.hpp"
#include "Kernel/PowerManager/PowerManager.hpp"
#include "Kernel/Services/TimeSyncService/TimeSyncService.hpp"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
WeatherApp *WeatherApp::_instance = 0;
HTTPClient WeatherApp::_httpWeatherApiClient;


//==============================================================================
// Constructor
//------------------------------------------------------------------------------
WeatherApp::WeatherApp()
{
  // WARNING do nothing other here, registering starts when classes are instanciated before the code starts
  registerApp(WeatherApp::beginApp,WeatherApp::loopApp,WeatherApp::stopApp,(char*)"Wetter",&ui_img_weathericon_png);
}


WeatherApp::~WeatherApp()
{
  unregisterApp();
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void WeatherApp::beginApp(void)
{
  // Init GUI here, when this function is called, the lvgl stack has been initialized before. Else it would cause a ESP reset
  // Do not use lvgl generated init, themes are not cleared and fill the RAM
  ui_weatherApp_screen_init();
  ui_weatherAppRight_screen_init();
  ui_weatherAppLeft_screen_init();
  ui_weatherAppBottom_screen_init();
  lv_disp_load_scr(ui_weatherApp);

  WeatherApp::getInstance()->loadAppSettingsFromJson();

  _httpWeatherApiClient.begin("https://placeholder.com");
  _httpWeatherApiClient.setTimeout(5000);
  _httpWeatherApiClient.setConnectTimeout(5000);

  WeatherApp::getInstance()->triggerRefreshWeatherData();

  lv_label_set_text(ui_labelCity,WeatherApp::getInstance()->_appSettings.locationData[0].name.c_str());

  WEATHER_APP_LOG("Weather App: begin");
}


void WeatherApp::loopApp(void)
{
  if(WeatherApp::getInstance()->_refreshWeatherDataTriggered)
  {
    WeatherApp::getInstance()->_refreshWeatherDataTriggered = false;
    WeatherApp::getInstance()->refreshApp();
  }
}


void WeatherApp::stopApp(void)
{
  lv_obj_del(ui_weatherApp);
  lv_obj_del(ui_weatherAppLeft);
  lv_obj_del(ui_weatherAppRight);
  WEATHER_APP_LOG("Weather App: Stop app"); 
}


bool WeatherApp::loadAppSettingsFromJson(void)
{
  JsonLoader weatherAppJsonLoader;
  DynamicJsonDocument config(WEATHER_APP_CONFIG_JSON_SIZE);

  if(!weatherAppJsonLoader.load(WEATHER_APP_CONFIG_JSON, config))
  {
    WEATHER_APP_LOG("Weather App: Could not read JSON from card");
    return false;
  }

  JsonArray array = config.as<JsonArray>();
  
  uint32_t locationsToLoad = array.size();
  if(array.size() > WEATHER_APP_CONFIG_MAX_LOCATIONS)
  {
    locationsToLoad = WEATHER_APP_CONFIG_MAX_LOCATIONS;
    WEATHER_APP_LOG("Weather App: Not all locations stored in JSON could be loaded into memory. Maximum is: %u", WEATHER_APP_CONFIG_MAX_LOCATIONS);
  }

  _appSettings.loadedLocationsCount = locationsToLoad;

  for(uint32_t g=0; g < locationsToLoad; g++)
  {
    _appSettings.locationData[g].dataSlotUsed = true;
    _appSettings.locationData[g].name = array[g]["name"]|"";
    _appSettings.locationData[g].latitude = array[g]["lat"]|0.0;
    _appSettings.locationData[g].longitude = array[g]["lng"]|0.0;

    WEATHER_APP_LOG("Weather App: name: %s, lat: %f, lng: %f", 
      _appSettings.locationData[g].name.c_str(),
      _appSettings.locationData[g].latitude,
      _appSettings.locationData[g].longitude);
    }

  weatherAppJsonLoader.unload();
  
  WEATHER_APP_LOG("Weather App: Read %u entries from JSON", locationsToLoad);  
  return true;
}


String WeatherApp::buildUrlByLocationName(String location)
{
  char returnvalue[400] = {0};

  for(uint32_t t=0; t < _appSettings.loadedLocationsCount; t++)
  {
    if(_appSettings.locationData[t].dataSlotUsed && _appSettings.locationData[t].name == location)
    {
      snprintf(returnvalue,sizeof(returnvalue)-1,WEATHER_APP_API_STRING,
      _appSettings.locationData[t].latitude,
      _appSettings.locationData[t].longitude,
      resolveTimezoneToLocation(Kernel::TimeSyncServiceClass::getInstance()->getCurrentTimezone()).c_str()
      );      
      return returnvalue;
    }
  }

  return "";
}


String WeatherApp::resolveUVIndexToReadable(float index)
{
  if(index <= 2.5){return "niedrig";}
  else if(index <= 5.5){return "mäßig";}
  else if(index <= 7.5){return "hoch";}
  else if(index <= 10.5){return "sehr hoch";}
  else if(index > 10.5){return "extrem";}
  else {return "";}
}


lv_img_dsc_t *WeatherApp::resolveWmoCodeToPicuture(uint8_t wmoCode, bool isDay)
{
  switch(wmoCode)
  {
    // Clear sky
    case 0:
      // If after sunset and before sunrise, show moon
      return isDay ? (lv_img_dsc_t *) &ui_img_weathercodeicons_sunny_png : (lv_img_dsc_t *) &ui_img_weathercodeicons_clearnight_png;
      break;

    // Mainly clear, partly cloudy, and overcast
    case 1:
    case 2:
      return isDay ? (lv_img_dsc_t *) &ui_img_weathercodeicons_lightcloudysun_png : 
                                    (lv_img_dsc_t *) &ui_img_weathercodeicons_cloudynight_png;
      break;
    case 3:
      return isDay ? (lv_img_dsc_t *) &ui_img_weathercodeicons_heavycloudysun_png : 
                                    (lv_img_dsc_t *) &ui_img_weathercodeicons_cloudynight_png;
      break;

    // Fog
    case 45:
    case 48:
      return (lv_img_dsc_t *) &ui_img_weathercodeicons_foggy_png;
      break;

    // Drizzle
    case 51:
    case 53:
    case 55:
    // Freezing drizzle
    case 56:
    case 57:
      return (lv_img_dsc_t *) &ui_img_weathercodeicons_drizzle_png;
      break;

    // Snow fall
    case 71:
    case 73:
    case 75:
    // Snow grains:
    case 77:
      return (lv_img_dsc_t *) &ui_img_weathercodeicons_snow_png;
      break;

    // Rain
    case 61:
    case 63:
    case 65:
    // Freezing Rain
    case 66:
    case 67:
    // Rain shower
    case 80:
    case 81:
    case 82:
      return (lv_img_dsc_t *) &ui_img_weathercodeicons_rain_png;
      break;

    // Snow showers:
    case 85:
    case 86:
      return (lv_img_dsc_t *) &ui_img_weathercodeicons_snowshower_png;
      break;

    // Thunderstorm
    case 95:
      return (lv_img_dsc_t *) &ui_img_weathercodeicons_thunderstorm_png;
      break;

    // Thunderstorm with hail
    // Thunderstorm forecast with hail is only available in Central Europe
    case 96:
    case 99:
      return (lv_img_dsc_t *) &ui_img_weathercodeicons_thunderstormhail_png;
      break;

    // On default show error
    default:
      return (lv_img_dsc_t *) &ui_img_weathercodeicons_noicon_png;
  }
}


String WeatherApp::resolveTimezoneToLocation(float timezone)
{
  // Return an example city, which is inside the timezone
  if(timezone == 1.0){return "Europe/Berlin";}
  else  {return "";}
}


const char *WeatherApp::resolveUvIndexHint(float uvIndex)
{
  if(uvIndex < 1.0)
    { return "Ist die Sonne überhaupt an?"; }
  else if(uvIndex <= 2.5)
    { return "Kein Schutz notwendig\n\nSonnenbrandgefahr nach #0CEF1E 60# Minuten."; }
  else if(uvIndex <= 5.5)
    { return "Sonnencreme 20 ist sinnvoll. Hut und Sonnenbrille mitnehmen\n\nSonnenbrandgefahr nach #0CEF1E 45# Minuten."; }
  else if( uvIndex <= 7.5)
    { return "Sonnencreme 40 verwenden. Mittagssonne meiden. Hut und Sonnenbrille mitnehmen\n\nSonnenbrandgefahr nach #0CEF1E 30# Minuten."; }
  else if(uvIndex > 7.5)
    { return "Sonnencreme 50+ verwenden. Bleib zuhause. Lange blickdichte Kleidung, Hut und Sonnenbrille.\n\nSonnenbrandgefahr nach #0CEF1E 15# Minuten."; }
  else
    { return "Hinweis für UV-Index nicht gefunden"; }
}


bool WeatherApp::refreshApp(void)
{
  String _httpWeatherApiClientResponseData;
  int _httpWeatherApiClientResponseCode;

  lv_label_set_text(ui_labelLastRefresh,"Lade");

  if(!Kernel::PowerManagerClass::getInstance()->isActive(POWER_MANAGER_ESP_WIFI))
  {
    WEATHER_APP_LOG("Weather App: WIFI not acitve, can not refresh");
    lv_label_set_text(ui_labelLastRefresh,"WIFI aus");
    return false;
  }

  String url = buildUrlByLocationName(lv_label_get_text(ui_labelCity));
  WEATHER_APP_LOG("Weather App: API url: \"%s\"", url.c_str());
  if(url == "")
  {
    WEATHER_APP_LOG("Weather App: API url couldn't be resolved");
    lv_label_set_text(ui_labelLastRefresh,"Error");
    return false;
  }

  _httpWeatherApiClient.setURL(url);
  _httpWeatherApiClientResponseCode = _httpWeatherApiClient.GET();
  
  if (_httpWeatherApiClientResponseCode <= 0) 
  {
    WEATHER_APP_LOG("Weather App: API call for weather data failed");
    lv_label_set_text(ui_labelLastRefresh,"Error");
    return false;
  }

  _httpWeatherApiClientResponseData = _httpWeatherApiClient.getString();  

  DynamicJsonDocument clientResponseDataAsJson(WEATHER_APP_API_RESPONSE_JSON_SIZE);
  DeserializationError err = deserializeJson(clientResponseDataAsJson, _httpWeatherApiClientResponseData);
  if(err != DeserializationError::Ok)
  {
    WEATHER_APP_LOG("Weather App: JSON deserialization error: %s", err.c_str());
    lv_label_set_text(ui_labelLastRefresh,"Error");
    return false;
  }

  if(clientResponseDataAsJson["error"])
  {
    WEATHER_APP_LOG("Weather App: API returned error: %s", clientResponseDataAsJson["reason"]|"");
    lv_label_set_text(ui_labelLastRefresh,"Error");
    return false;
  }

  updateMainScreen(clientResponseDataAsJson);
  updateRightScreen(clientResponseDataAsJson);
  updateLeftScreen(clientResponseDataAsJson);
  updateBottomScreen(clientResponseDataAsJson);

  WEATHER_APP_LOG("Weather App: Data updated");
  WEATHER_APP_FLUSH();
  return true;
}


void WeatherApp::updateMainScreen(DynamicJsonDocument &apiData)
{
  uint32_t currentHour = HalTWatch::getInstance()->currentRtcTimestamp.hour();

  _todaysWeatherData.current.temperatureInDegC = apiData["hourly"]["temperature_2m"][currentHour];                             // Array fits hour counting so use this
  _todaysWeatherData.current.wmoWeathercode = apiData["hourly"]["weathercode"][currentHour];                                   // Array fits hour counting so use this
  _todaysWeatherData.current.precipitationProbabilityInPercent = apiData["hourly"]["precipitation_probability"][currentHour];  // Array fits hour counting so use this
  _todaysWeatherData.current.uvIndexCode = apiData["hourly"]["uv_index"][currentHour];                                         // Array fits hour counting so use this
  _todaysWeatherData.current.isDay = apiData["hourly"]["is_day"][currentHour];                                                 // Array fits hour counting so use this
  _todaysWeatherData.current.windSpeed10m = apiData["hourly"]["wind_speed_10m"][currentHour];                                  // Array fits hour counting so use this
  
  _todaysWeatherData.wmoWeathercode = apiData["daily"]["weathercode"][0];
  _todaysWeatherData.temperature2mMin = apiData["daily"]["temperature_2m_min"][0];
  _todaysWeatherData.temperature2mMax = apiData["daily"]["temperature_2m_max"][0];
  _todaysWeatherData.uvIndexCodeMax = apiData["daily"]["uv_index_max"][0];
  _todaysWeatherData.precipitationProbabilityInPercentMax = apiData["daily"]["precipitation_probability_max"][0];
  _todaysWeatherData.precipitationHours = apiData["daily"]["precipitation_hours"][0];
  _todaysWeatherData.sunrise = DateTime((const char*) apiData["daily"]["sunrise"][0]);
  _todaysWeatherData.sunset = DateTime((const char*) apiData["daily"]["sunset"][0]);

  // Print debug
  char sunriseBuffer[30] = {"DD.MM.YYYY hh:mm:ss"};
  char sunsetBuffer[30] = {"DD.MM.YYYY hh:mm:ss"};
  WEATHER_APP_LOG("Weather App: wind speed 10m (current): %f, wmo (current): %u, temp (current): %f, min: %f, max: %f, uv: %f, rain (max): %u %%, rain hours (max): %u h, rain (current): %u %%, sunrise: %s, sunset %s",
    _todaysWeatherData.current.windSpeed10m,
    _todaysWeatherData.current.wmoWeathercode,
    _todaysWeatherData.current.temperatureInDegC,
    _todaysWeatherData.temperature2mMin,
    _todaysWeatherData.temperature2mMax,
    _todaysWeatherData.current.uvIndexCode,
    _todaysWeatherData.precipitationProbabilityInPercentMax,
    _todaysWeatherData.precipitationHours,
    _todaysWeatherData.current.precipitationProbabilityInPercent,
    _todaysWeatherData.sunrise.toString(sunriseBuffer),
    _todaysWeatherData.sunset.toString(sunsetBuffer));
  WEATHER_APP_FLUSH();

  // Update labels with values, load fitting weather picture
  lv_img_set_src(ui_imageWeatherSymbolToday, resolveWmoCodeToPicuture(_todaysWeatherData.current.wmoWeathercode, _todaysWeatherData.current.isDay));
  lv_label_set_text_fmt(ui_labelWind,"%3.1f km/h",_todaysWeatherData.current.windSpeed10m);
  lv_label_set_text_fmt(ui_labelWeatherActualTempToday,"%2.0f °C",_todaysWeatherData.current.temperatureInDegC);
  lv_label_set_text_fmt(ui_labelWeatherMinMaxTempToday,"%2.0f °C / %2.0f °C",_todaysWeatherData.temperature2mMin, _todaysWeatherData.temperature2mMax);
  lv_label_set_text_fmt(ui_labelWeatherUvIndexToday,"%s", resolveUVIndexToReadable(_todaysWeatherData.current.uvIndexCode).c_str());
  lv_label_set_text_fmt(ui_labelWeatherRainToday,"%u %% (%u h)",_todaysWeatherData.current.precipitationProbabilityInPercent, _todaysWeatherData.precipitationHours);
  lv_label_set_text_fmt(ui_labelSunriseTimeToday,"%02u:%02u",_todaysWeatherData.sunrise.hour(),_todaysWeatherData.sunrise.minute());  
  lv_label_set_text_fmt(ui_labelSunsetTimeToday,"%02u:%02u",_todaysWeatherData.sunset.hour(),_todaysWeatherData.sunset.minute());
  
  lv_label_set_text_fmt(ui_labelLastRefresh,"%02u:%02u",
    HalTWatch::getInstance()->currentRtcTimestamp.hour(),
    HalTWatch::getInstance()->currentRtcTimestamp.minute());
}


void WeatherApp::updateRightScreen(DynamicJsonDocument &apiData)
{
  char entryDesc[120] = {0};

  lv_obj_clean(weatherListHourly);
  lv_list_add_text(weatherListHourly, "Tagesverlauf:");

  for(uint32_t g=0; g<24; g++)
  {  
    snprintf(entryDesc, sizeof(entryDesc)-1, "%02u:00:  %2.1f °C\nRegen: %u %%\nUV: %s\nWind: %3.1f km/h", 
      g,
      apiData["hourly"]["temperature_2m"][g] | 0.0, 
      apiData["hourly"]["precipitation_probability"][g] | 0,
      resolveUVIndexToReadable(apiData["hourly"]["uv_index"][g] | 0.0).c_str(),
      apiData["hourly"]["wind_speed_10m"][g] | 0.0
      );

    // We only care about the hours not the days
    DateTime ts(String(apiData["hourly"]["time"][g]|"").c_str());
  
    lv_obj_t* button = lv_list_add_btn(weatherListHourly, 
                  resolveWmoCodeToPicuture(apiData["hourly"]["weathercode"][g] | 0, apiData["hourly"]["is_day"][g] | 0),
                  entryDesc);
  
    // When reaching the entry with the current our, auto scroll to it
    if(g == HalTWatch::getInstance()->currentRtcTimestamp.hour())
      { lv_obj_scroll_to_view(button, LV_ANIM_OFF); }
  }

  
}


void WeatherApp::updateLeftScreen(DynamicJsonDocument &apiData)
{
  const char weekdays[7][3]={"So","Mo","Di","Mi","Do","Fr","Sa"};

  for(uint32_t day=0, dataIndex=1; day < 3; day++, dataIndex++)
  {
    _threeDayForecastData[day].wmoWeathercode = apiData["daily"]["weathercode"][dataIndex];
    _threeDayForecastData[day].temperature2mMin = apiData["daily"]["temperature_2m_min"][dataIndex];
    _threeDayForecastData[day].temperature2mMax = apiData["daily"]["temperature_2m_max"][dataIndex];
    _threeDayForecastData[day].uvIndexCodeMax = apiData["daily"]["uv_index_max"][dataIndex];
    _threeDayForecastData[day].precipitationProbabilityInPercentMax = apiData["daily"]["precipitation_probability_max"][dataIndex];
    _threeDayForecastData[day].precipitationHours = apiData["daily"]["precipitation_hours"][dataIndex];
    _threeDayForecastData[day].sunrise = DateTime((const char*) apiData["daily"]["sunrise"][dataIndex]);
    _threeDayForecastData[day].sunset = DateTime((const char*) apiData["daily"]["sunset"][dataIndex]);
  }
  
  DateTime dateDayTomorrow(HalTWatch::getInstance()->currentRtcTimestamp.secondstime() + 86400UL + SECONDS_FROM_1970_TO_2000);
  lv_label_set_text_fmt(ui_labelDateTomorrow,"%s,\n%02u.%02u. :",
    weekdays[dateDayTomorrow.dayOfTheWeek()],
    dateDayTomorrow.day(),
    dateDayTomorrow.month());
  
  DateTime dateDayAfterTomorrow(dateDayTomorrow.secondstime() + 86400UL + SECONDS_FROM_1970_TO_2000);
  lv_label_set_text_fmt(ui_labelDateDayAfterTomorrow,"%s,\n%02u.%02u. :",
    weekdays[dateDayAfterTomorrow.dayOfTheWeek()],
    dateDayAfterTomorrow.day(),
    dateDayAfterTomorrow.month());

  DateTime dateDayAfterTomorrowAfterTomorrow(dateDayAfterTomorrow.secondstime() + 86400UL + SECONDS_FROM_1970_TO_2000);
  lv_label_set_text_fmt(ui_labelDateDayAfterTommorw2,"%s,\n%02u.%02u. :",
    weekdays[dateDayAfterTomorrowAfterTomorrow.dayOfTheWeek()],
    dateDayAfterTomorrowAfterTomorrow.day(),
    dateDayAfterTomorrowAfterTomorrow.month());

  lv_img_set_src(ui_imageWmoTomorrow, resolveWmoCodeToPicuture(_threeDayForecastData[0].wmoWeathercode, true));
  lv_img_set_src(ui_imageWmoDayAfterTomorrow, resolveWmoCodeToPicuture(_threeDayForecastData[1].wmoWeathercode, true));
  lv_img_set_src(ui_imageWmoDayAfterTomorrow2, resolveWmoCodeToPicuture(_threeDayForecastData[2].wmoWeathercode, true));
  
  lv_label_set_text_fmt(ui_labelWeatherMinMaxTomorrow,"%2.0f °C / %2.0f °C", _threeDayForecastData[0].temperature2mMin, _threeDayForecastData[0].temperature2mMax);
  lv_label_set_text_fmt(ui_labelWeatherMinMaxDayAftTomorrow,"%2.0f °C / %2.0f °C", _threeDayForecastData[1].temperature2mMin, _threeDayForecastData[1].temperature2mMax);
  lv_label_set_text_fmt(ui_labelWeatherMinMaxDayAfTomorrow2,"%2.0f °C / %2.0f °C", _threeDayForecastData[2].temperature2mMin, _threeDayForecastData[2].temperature2mMax);

  lv_label_set_text_fmt(ui_labelWeatherRainTomorrow,"%u %% (%u h)", _threeDayForecastData[0].precipitationProbabilityInPercentMax, _threeDayForecastData[0].precipitationHours);
  lv_label_set_text_fmt(ui_labelWeatherRainDayAfterTomorrow,"%u %% (%u h)", _threeDayForecastData[1].precipitationProbabilityInPercentMax, _threeDayForecastData[1].precipitationHours);
  lv_label_set_text_fmt(ui_labelWeatherRainDayAftrTomorrow2,"%u %% (%u h)", _threeDayForecastData[2].precipitationProbabilityInPercentMax, _threeDayForecastData[2].precipitationHours);
}


void WeatherApp::updateBottomScreen(DynamicJsonDocument &apiData)
{
  uint32_t currentHour = HalTWatch::getInstance()->currentRtcTimestamp.hour();

  float currentUvIndex = apiData["hourly"]["uv_index"][currentHour];

  lv_label_set_text_fmt(ui_labelUvIndexNowValue, "%2.1f", currentUvIndex);

  lv_label_set_text(ui_labelUvIndexHint, resolveUvIndexHint(currentUvIndex));
}
