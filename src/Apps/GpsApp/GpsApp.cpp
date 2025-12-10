//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of gpsApp
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 06.02.2022 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "gpsApp.hpp"
#include "HAL/HalTWatch.hpp"
#include "ui.h"
#include "Kernel/PowerManager/PowerManager.hpp"


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
GpsAppClass *GpsAppClass::_instance = 0;                                          // Instance to 0
bool GpsAppClass::activatedGPS = false;                                           // Store if GPS has been activated before


//==============================================================================
// Constructor
//------------------------------------------------------------------------------
GpsAppClass::GpsAppClass()
{
  // WARNING do nothing other here, registering starts when classes are instanciated before the code starts
  registerApp(GpsAppClass::begin,GpsAppClass::loop,GpsAppClass::stop,(char*)"GPS",&ui_img_951089634);
}

GpsAppClass::~GpsAppClass()
{
  unregisterApp();
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void GpsAppClass::begin(void)
{
  // Init GUI here, when this function is called, the lvgl stack has been initialized before. Else it would cause a ESP reset
  // Do not use lvgl generated init, themes are not cleared and fill the RAM
  ui_gpsApp_screen_init();
  lv_disp_load_scr(ui_gpsApp);
  // If activated has been pressed before, toggle button to it
  if(activatedGPS)
    { lv_obj_add_state(ui_switchEnable, LV_STATE_CHECKED); }

  GPS_APP_LOG("GPS app: begin");
}


void GpsAppClass::loop(void)
{
  static uint32_t lastSecond=0;

  if(lastSecond != HalTWatch::getInstance()->currentRtcTimestamp.second())
  {
    lastSecond = HalTWatch::getInstance()->currentRtcTimestamp.second();
    
    lv_label_set_text_fmt(ui_labelStatus,"Status: #00ff00 %s#", Kernel::PowerManagerClass::getInstance()->isActive(POWER_MANAGER_PER_GPS)?"Aktiv":"Nicht aktiv");
    
    lv_label_set_text_fmt(ui_labelTtff,"TTFF: #00ff00 %u s#",GpsAppClass::getInstance()->_ttffCounter);

    if(activatedGPS && (HalTWatch::getInstance()->gps.fixedType.value() <= HalTWatch::getInstance()->gps.fixedType.noFix))
      { GpsAppClass::getInstance()->_ttffCounter++; }
    else
      { GpsAppClass::getInstance()->_ttffCounter = 0; }

    lv_label_set_text_fmt(ui_labelActiveSatelites,"Aktive Satelliten: #00ff00 %u#",HalTWatch::getInstance()->gps.satellites.activeSatellitesCnt.value());
    lv_label_set_text_fmt(ui_labelVisibleSatelites,"Sichtbare Satelliten: #00ff00 %u#",HalTWatch::getInstance()->gps.satellites.totalVisibleSatellitesCnt());
    lv_label_set_text_fmt(ui_labelTimestamp,"DateTime: #00ff00 %02u.%02u.%04u %02u:%02u:%02u#",
      HalTWatch::getInstance()->gps.date.day(),
      HalTWatch::getInstance()->gps.date.month(),
      HalTWatch::getInstance()->gps.date.year(),
      HalTWatch::getInstance()->gps.time.hour(),
      HalTWatch::getInstance()->gps.time.minute(),
      HalTWatch::getInstance()->gps.time.second());

    lv_label_set_text_fmt(ui_labelLatitude,"Latitude: #00ff00 %3.6lf#",HalTWatch::getInstance()->gps.location.lat());
    lv_label_set_text_fmt(ui_labelLongitude,"Longitude: #00ff00 %3.6lf#",HalTWatch::getInstance()->gps.location.lng());
    lv_label_set_text_fmt(ui_labelSpeed,"Geschwindigkeit: #00ff00 %3.0lf km/h#",HalTWatch::getInstance()->gps.speed.kmph());
    lv_label_set_text_fmt(ui_labelCorrectCrc,"Korrekte CRC: #00ff00 %u#",HalTWatch::getInstance()->gps.passedChecksum());
    lv_label_set_text_fmt(ui_labelIncorrectCrc,"Fehler CRC: #ff0000 %u#",HalTWatch::getInstance()->gps.failedChecksum());
    lv_label_set_text_fmt(ui_labelFixedCnt,"Mit Fix: #00ff00 %u#",HalTWatch::getInstance()->gps.sentencesWithFix());
    lv_label_set_text_fmt(ui_labelAltitude,"Höhe: #00ff00 %3.0lf m#",HalTWatch::getInstance()->gps.altitude.meters());
    lv_label_set_text_fmt(ui_labelCourse,"Richtung: #00ff00 %3.0f °#",HalTWatch::getInstance()->gps.course.value());
    lv_label_set_text_fmt(ui_labelHdop,"HDOP: #00ff00 %3.1lf#",HalTWatch::getInstance()->gps.hdop.value());
    lv_label_set_text_fmt(ui_labelVdop,"VDOP: #00ff00 %3.1lf#",HalTWatch::getInstance()->gps.vdop.value());
    lv_label_set_text_fmt(ui_labelPdop,"PDOP: #00ff00 %3.1lf#",HalTWatch::getInstance()->gps.pdop.value());
    lv_label_set_text_fmt(ui_labelListActiveSatellites,"#ffffff Aktive Satelliten:#\n%s",HalTWatch::getInstance()->gps.satellites.totalListActiveSatellites().c_str());
    
    lv_label_set_text(ui_labelDetailsVisibleSatellites1,"ID   |   SNR   |    Navsystem\n");
    for(uint8_t g=0; g<12; g++)                     
    {
      char line[30] = {0};
      memset(&line[0], 0, sizeof(line));

      // Filter for each sat system if id is actual and SNR > 0, so the satellite is used
      if(HalTWatch::getInstance()->gps.satellites.gps.listOfSatellitesInView[g].id.value() > 0
        && HalTWatch::getInstance()->gps.satellites.gps.listOfSatellitesInView[g].id.age()<1000
        && HalTWatch::getInstance()->gps.satellites.gps.listOfSatellitesInView[g].snr.value() > 0
        ){
          snprintf(line,sizeof(line)-1,"%02u  |   %02u   |   GPS\n",
            HalTWatch::getInstance()->gps.satellites.gps.listOfSatellitesInView[g].id.value(),
            HalTWatch::getInstance()->gps.satellites.gps.listOfSatellitesInView[g].snr.value());
          lv_label_ins_text(ui_labelDetailsVisibleSatellites1,LV_LABEL_POS_LAST,line);
        }
      
      if(HalTWatch::getInstance()->gps.satellites.baidu.listOfSatellitesInView[g].id.value() > 0
        && HalTWatch::getInstance()->gps.satellites.baidu.listOfSatellitesInView[g].id.age()<1000
        && HalTWatch::getInstance()->gps.satellites.baidu.listOfSatellitesInView[g].snr.value() > 0
        ){
          snprintf(line,sizeof(line)-1,"%02u  |   %02u   |   Baidu\n", 
            HalTWatch::getInstance()->gps.satellites.baidu.listOfSatellitesInView[g].id.value(),
            HalTWatch::getInstance()->gps.satellites.baidu.listOfSatellitesInView[g].snr.value());
          lv_label_ins_text(ui_labelDetailsVisibleSatellites1,LV_LABEL_POS_LAST,line);
        }

      if(HalTWatch::getInstance()->gps.satellites.glonass.listOfSatellitesInView[g].id.value() > 0
        && HalTWatch::getInstance()->gps.satellites.glonass.listOfSatellitesInView[g].id.age()<1000
        && HalTWatch::getInstance()->gps.satellites.glonass.listOfSatellitesInView[g].snr.value() > 0
        ){
          snprintf(line,sizeof(line)-1,"%02u  |   %02u   |   GLONASS\n", 
            HalTWatch::getInstance()->gps.satellites.glonass.listOfSatellitesInView[g].id.value(),
            HalTWatch::getInstance()->gps.satellites.glonass.listOfSatellitesInView[g].snr.value());  
          lv_label_ins_text(ui_labelDetailsVisibleSatellites1,LV_LABEL_POS_LAST,line);
        }
    }                     
                            
    // GPS_APP_GPS_APP_LOG("GPS app: loop");
  } 
}


void GpsAppClass::stop(void)
{
  // Delete obj of GUI, no longer needed
  
  lv_obj_del(ui_gpsApp);
  GPS_APP_LOG("GPS app: stop");
}
