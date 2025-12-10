//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of MAIN
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Header: c:\Users\FKSN\Desktop\ESP32_Smart_Watch\ESPSmartWatch\src\main.cpp $
// $Author: FKSN $
// $Change: $
// $DateTime: Friday August 27th 2021 $
//
// Creator: 
// Compiler: Arduino PlattformIO
//-----------------------------------------------------------------------------



//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "sdkconfig.h"
#include "main.hpp"
#include "HAL/HalTWatch.hpp"

#include "Kernel/Kernel.hpp"
#include "Kernel/appHandler/appHandler.hpp"

#include "apps/FlashLightApp/FlashLightApp.hpp"
#include "apps/GpsApp/GpsApp.hpp"
#include "apps/FtpServerGuiApp/FtpServerGuiApp.hpp"
#include "apps/stepcounterApp/stepcounterApp.hpp"
#include "apps/TouchpadTesterApp/TouchpadTesterApp.hpp"
#include "apps/batteryApp/batteryApp.hpp"
#include "apps/wifiApp/wifiApp.hpp"
#include "apps/weatherApp/weatherApp.hpp"
#include "apps/calculatorApp/calculatorApp.hpp"
#include "apps/StopWatchApp/StopWatchApp.hpp"
#include "apps/aboutApp/aboutApp.hpp"
#include "apps/RemoteControlApp/RemoteControlApp.hpp"

#include "customPanicHandler/customPanicHandler.h"


//BUGS:
#warning when lwip asserts are turned on, wificlient gethostname fails in lwip udp.c, because dns_gethostbyname is called from different task than lwip
#warning https server stalls and watchdog triggers if ip is used instead of mdns name

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void setup()
{
    HalTWatch::getInstance()->begin();

    // After panic save log to SD card
    saveLastPanicToLog();

    HalTWatch::getInstance()->setBacklightIntensity(45);
    
    Kernel::getInstance()->begin();

    // Apps
    WeatherApp::getInstance();
    CalculatorAppClass::getInstance();
    StopWatchAppClass::getInstance();
    RemoteControlClass::getInstance();
    StepcounterAppClass::getInstance();
    FlashLightAppClass::getInstance();
    TouchPadTesterAppClass::getInstance();
    BatteryAppClass::getInstance();
    WifiAppClass::getInstance();
    GpsAppClass::getInstance();
    FtpServerGuiClass::getInstance();
    AboutAppClass::getInstance();
    
    Kernel::AppHandlerClass::getInstance()->printList();                    

    MAIN_LOG("MAIN: Boot finished");
    MAIN_FLUSH();
}


void loop()
{
    Kernel::getInstance()->loop();

    // static uint32_t counter=0;
    // if(counter++ >= 16000)
    // {
    //   counter=0;
    //   LOG("Arduino loop stack has %u bytes left", uxTaskGetStackHighWaterMark(NULL));
    // }
}

