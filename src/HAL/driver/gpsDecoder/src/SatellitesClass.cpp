//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of sub class SatellitesClass for GpsDecoderClass
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 12.03.2023 $
//
// Creator: 
// Compiler: Arduino PlattformIO 
//-----------------------------------------------------------------------------

// ******************************************************************
// Includes
// ******************************************************************
#include "gpsDecoder.h"


// ******************************************************************
// Constructor
// ******************************************************************

// ******************************************************************
// Methods
// ******************************************************************

// Total number of visible satellites from gps, baidu and glonass with age < 1000ms
uint32_t GpsDecoderClass::SatellitesClass::totalVisibleSatellitesCnt(void)
{
    uint32_t totalNumber = 0;

    if(gps.numberSatellitesInView.age()<1000){totalNumber += gps.numberSatellitesInView.value();}
    if(baidu.numberSatellitesInView.age()<1000){totalNumber += baidu.numberSatellitesInView.value();}
    if(glonass.numberSatellitesInView.age()<1000){totalNumber += glonass.numberSatellitesInView.value();}
    
    return totalNumber;
}

// Returns a string of all active satelltite ids
String GpsDecoderClass::SatellitesClass::totalListActiveSatellites(void)
{
    String returnValue = "";

    // Get all active gps satellites
    for(uint8_t g=0;g<12;g++)
    {
        if(gps.listOfActiveSatelliteIds[g].age()<1000 && gps.listOfActiveSatelliteIds[g].value() !=0)
        {
            returnValue.concat(gps.listOfActiveSatelliteIds[g].value());
            returnValue.concat(",");
        }
    
        if(baidu.listOfActiveSatelliteIds[g].age()<1000 && baidu.listOfActiveSatelliteIds[g].value() !=0)
        {
            returnValue.concat(baidu.listOfActiveSatelliteIds[g].value());
            returnValue.concat(",");
        }
    
        if(glonass.listOfActiveSatelliteIds[g].age()<1000 && glonass.listOfActiveSatelliteIds[g].value() !=0)
        {
            returnValue.concat(glonass.listOfActiveSatelliteIds[g].value());
            returnValue.concat(",");
        }
    }

    // Return string without last , at the end
    return returnValue.substring(0,returnValue.length()-1);
}