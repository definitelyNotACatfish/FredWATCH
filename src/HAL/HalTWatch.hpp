//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of HalTWatch
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Header: c:\Users\FKSN\Desktop\ESP32_Smart_Watch\ESPSmartWatch\src\HAL\HalTWatch.h $
// $Author: FKSN $
// $Change: $
// $DateTime: Friday August 27th 2021 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef HAL_T_WATCH_H_
#define HAL_T_WATCH_H_


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "HalTWatchDefines.hpp"
#include <Arduino.h>
#include <SPI.h>
#include "hal/driver/AXP202X_Library/src/axp20x.h"
#include "hal/driver/gpsDecoder/src/gpsDecoder.h"
#include "Adafruit_DRV2605.h"
#include "driver/RtcLibExtension/RtcLibExtension.h"
#include "driver/BMA423/src/bma.h"
#include "driver/FT6236/focaltech.h"
#include "SdFat.h"
#include "WiFi.h"
#include "HAL/driver/LVGL/LvglInit.h"
#include "Esp.h"
#include "ESPmDNS.h"
#include "IRremoteESP8266.h"
#include "IRsend.h"
#include "driver/esp-idf-st7789-master/src/st7789.h"


//==============================================================================
// Defines
//------------------------------------------------------------------------------
// More defines are in HalTWatchDefines.hpp
#define HAL_DEBUG                                                  // If uncommented, debug is used

#ifdef HAL_DEBUG
    #define HAL_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define HAL_FLUSH() LOG_FLUSH()
#else
    #define HAL_LOG(fmt,...)
    #define HAL_FLUSH()
#endif


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
class HalTWatch
{
    private:
    
    static HalTWatch *_instance;
    HalTWatch(){};

    // Serial
    bool serialInit(uint32_t baud);                                 // Init serial port

    // Accelerometer
    static volatile bool _bmaIrqStatus;
    bool accelInit(TwoWire &theWire);

    // Ir diode
    void irDiodeInit(void);

    // Sd card
    bool sdCardInit(void);
    SPIClass *sdCardSpi;

    // Power management
    bool powerInit(TwoWire &theWire);
    static void IRAM_ATTR powerInterrupt(void);
    static void IRAM_ATTR powerInterruptReset(void);                 // to avoid an esp bug, interrupt is set from low to high and low again to imitate edge detection
    static volatile bool _isPowerInterruptTriggered;

    // RTC
    RTC_PCF8563_Extended rtc;
    static void IRAM_ATTR rtcInterrupt(void);
    static volatile bool _rtc1sTrigger;
    bool rtcInit(TwoWire &theWire);
    bool readRtc(DateTime *dt);

    // DRV2605L vibration motor
    bool vibrationInit(TwoWire &theWire);
    void vibrationLoop(void);
    bool _isvibrationTriggered;

    // Read and Write Callback for I2C of BMA423
    TwoWire *_accelI2cBus;
    static uint16_t accelReadRegister(uint8_t address, uint8_t reg, uint8_t *data, uint16_t len);
    static uint16_t accelWriteRegister(uint8_t address, uint8_t reg, uint8_t *data, uint16_t len);
    static void IRAM_ATTR accelInterrupt(void);
    static void IRAM_ATTR accelInterruptReset(void);                // to avoid an esp bug, interrupt is set from low to high and low again to imitate edge detection

    // Display
    bool displayInit();
    bool backlightInit(void);
    uint8_t _setBacklightIntensityInPercent;
    uint8_t _actualBacklightIntensity;

    // GPS
    bool gpsInit(void);
    bool gpsLoop(void);
    char *_gpsRawFrameBuffer;

    // WIFI
    bool wifiInit(void);

    // Bluetooth
    bool bluetoothInit(void);

    // ESP32
    bool espInit(void);



    public:
    void begin(void);
    void loop(void);

    ~HalTWatch();
    HalTWatch (HalTWatch const&) = delete;          		        // We don't want Constructor outside
    void operator=(HalTWatch const&)  = delete;       		        // We don't want new accessible
    static class HalTWatch *getInstance()
    {
        if (!_instance)
            _instance = new HalTWatch();
        return _instance;
    }

    // Serial
    HardwareSerial *serialHal;

    // Power management
    AXP20X_Class power;

    // IR diode
    IRsend *irDiode;

    // SD Card
    SdFat sdCard;

    // Display and touch FT6236
    FocalTech_Class touch;
    TFT_t currentDisplayConfig;
    bool switchDisplay(bool onOff);
    bool powerDisplaytouch(bool onOff);

    bool setBacklight(bool On_Off);
    bool setBacklightIntensity(uint8_t intensityInPercent);
    uint8_t getBacklightIntensity(void){return _setBacklightIntensityInPercent;}

    bool touchInit(TwoWire &theBus);
    bool resetTouch(void);

    // L76 gps
    GpsDecoderClass gps;
    bool switchGps(bool onOff, bool wakeup = true);
    void wakeupGps(bool onOff);
    size_t gpsWrite(const char * buffer, size_t size);

    // DRV2605L Motor
    Adafruit_DRV2605 vibration;
    bool vibrate(uint8_t pattern);
    bool isVibrating(void){return _isvibrationTriggered;}

    // RTC PCF8563
    DateTime currentRtcTimestamp;
    void adjustRtc(DateTime dt);
    void rtcSet1sTrigger(void){_rtc1sTrigger=true;}
    
    // accel BMA423
    BMA423 accel;

    // WIFI
    WiFiClass *wifi;
    MDNSResponder *mdns;

    // ESP
    EspClass *esp;
    bool espSetCpuFrequency(uint32_t frequencyMhz);
    void putEspToSleep(void);
    bool espSetWakeupSource(uint8_t source);
    uint8_t espGetWakeupSource();
};







#endif // HalTWatch_H_ //


