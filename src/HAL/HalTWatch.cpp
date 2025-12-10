//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of HalTWatch
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Header: c:\Users\FKSN\Desktop\ESP32_Smart_Watch\ESPSmartWatch\src\HAL\HalTWatch.cpp $
// $Author: FKSN $
// $Change: $
// $DateTime: Friday August 27th 2021 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "HalTWatch.hpp"
#include "HalTWatchDefines.hpp"
#include <SPI.h>
#include "driver/BMA423/src/bma.h"
#include "driver/FT6236/focaltech.h"
#include "WiFi.h"
#include "esp_sleep.h"
#include "driver/LVGL/LvglInit.h"
#include "esp_heap_caps.h"


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
HalTWatch *HalTWatch::_instance = 0;
volatile bool HalTWatch::_bmaIrqStatus=false;
volatile bool HalTWatch::_rtc1sTrigger=false;
volatile bool HalTWatch::_isPowerInterruptTriggered=false;

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void HalTWatch::begin(void)
{
  serialInit(HAL_SERIAL_BAUD);

  HAL_LOG("HAL: espInit: %s",espInit() ? "true" : "false");
  
  // Only 50kHz to save 5mA power
  HAL_LOG("HAL: Wire.begin %s",Wire.begin(21,22,(uint32_t)50000) ? "true" : "false");

  HAL_LOG("HAL: powerInit %s",powerInit(Wire) ? "true" : "false");

  HAL_LOG("HAL: vibrationInit %s",vibrationInit(Wire) ? "true" : "false");
  vibrate(HAL_PATTERN_SOFT_FUZZ_60);

  HAL_LOG("HAL: rtcInit %s",rtcInit(Wire) ? "true" : "false");

  HAL_LOG("HAL: backlightInit %s",backlightInit() ? "true" : "false");

  // Only 50kHz to save 5mA power. Keep display supplied
  HAL_LOG("HAL: Wire1.begin %s",Wire1.begin(23,32,(uint32_t)50000) ? "true" : "false");
  HAL_LOG("HAL: powerDisplaytouch %s",powerDisplaytouch(true) ? "true" : "false");

  HAL_LOG("HAL: touchInit %s",touchInit(Wire1) ? "true" : "false");

  HAL_LOG("HAL: displayInit %s",displayInit() ? "true" : "false");
  HAL_LOG("HAL: lvglInit %s",LvglInitClass::getInstance()->begin() ? "true" : "false");

  irDiodeInit();
  HAL_LOG("HAL: irDiodeInit true");

  HAL_LOG("HAL: accelInit %s",accelInit(Wire) ? "true" : "false");

  // SD costs around 500µA when initialized
  HAL_LOG("HAL: sdCardInit %s",sdCardInit() ? "true" : "false");

  HAL_LOG("HAL: gpsInit %s",gpsInit() ? "true" : "false");

  HAL_LOG("HAL: wifiInit %s",wifiInit() ? "true" : "false");

  HAL_LOG("HAL: bluetoothInit: %s",bluetoothInit() ? "true" : "false");
  
  randomSeed(rtc.now().secondstime());
  HAL_LOG("HAL: Setting seed for random generator");
}

void HalTWatch::loop(void)
{
  static bool resetPowerIrq = false;
  static bool resetBmaIrq = false;

  // ReadIRQ are softinterrupts, they are available for 1 loop to all other loopCounter
  if(_isPowerInterruptTriggered)
  {
    _isPowerInterruptTriggered = false;
    resetPowerIrq = true;
    power.readIRQ();

    HAL_LOG("HAL: power interrupt triggered");
  }
  else // wait for next cycle to clear irqs
  {
    if(resetPowerIrq)
    {
      resetPowerIrq = false;
      power.clearIRQ();
    }
  }

  // getINT reads into mask variable, they are available for 1 loop to all other loopCounter
  if(_bmaIrqStatus)
  {
    _bmaIrqStatus = false;
    resetBmaIrq = true;

    accel.getINT();
    HAL_LOG("HAL: BMA423 interrup mask %u",accel.getIRQMASK());
  }
  else // wait for next cycle to clear irqs
  {
    if(resetBmaIrq)
    {
      resetBmaIrq = false;
      accel.clearIRQMASK();
    }
  }
  
  if(_rtc1sTrigger)
  {
    _rtc1sTrigger = false;
    readRtc(&currentRtcTimestamp);
  }
  
  gpsLoop();
  vibrationLoop();
}


bool HalTWatch::serialInit(uint32_t baud)
{
  Serial.begin(baud);
  serialHal = &Serial;
  return true;
}


bool HalTWatch::powerInit(TwoWire &theWire = Wire)
{
    int8_t result = power.begin(theWire);
    power.setShutdownTime(AXP_POWER_OFF_TIME_4S);
    power.adc1Enable(AXP202_BATT_VOL_ADC1|AXP202_BATT_CUR_ADC1|AXP202_VBUS_VOL_ADC1|AXP202_VBUS_CUR_ADC1,true);
    power.DisableCoulombcounter();

    power.setChargeControlCur(300);
    power.setChargingTargetVoltage(AXP202_TARGET_VOL_4_1V);
    HAL_LOG("HAL: Charging current is set to %dmA and 4.1V (90%%) to avoid fully charge to 4.2V (100%%)", power.getChargeControlCur());
    power.setChgLEDMode(AXP20X_LED_OFF);
    
    //0x00 00 00 reg44   reg43 reg42 reg41 reg40
    // Disasble every interrupt
    power.enableIRQ(0x000000ffffffffff,false);
    power.readIRQ();
    power.clearIRQ();
    // Enable interrupts for vbus connected, vbus remove, long PEK, short PEK
    power.enableIRQ(0x000000000003000c,true);

    // https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf page 54
    // Interrupt pin as input, esp hardware pin does not have pullup or down
    pinMode(HAL_POWER_INT_PIN, INPUT);
    attachInterrupt(HAL_POWER_INT_PIN, powerInterrupt, FALLING);
    gpio_wakeup_enable((gpio_num_t)HAL_POWER_INT_PIN, GPIO_INTR_LOW_LEVEL);

    return result == AXP_PASS ? true : false;
}

// Have to build our edge detection via interrupt by ourself, because ESP does not support it
// Had to move gpio_wakeup_enable also to here, because the needed deatachInterrupt also disables the wakeup
// https://www.espressif.com/sites/default/files/documentation/eco_and_workarounds_for_bugs_in_esp32_en.pdf
void IRAM_ATTR HalTWatch::powerInterruptReset(void)
{
  detachInterrupt(HAL_POWER_INT_PIN);
  attachInterrupt(HAL_POWER_INT_PIN, powerInterrupt, FALLING);
  gpio_wakeup_enable((gpio_num_t)HAL_POWER_INT_PIN, GPIO_INTR_LOW_LEVEL);
}

// Have to build our edge detection via interrupt by ourself, because ESP does not support it
// Had to move gpio_wakeup_enable also to here, because the needed deatachInterrupt also disables the wakeup
// https://www.espressif.com/sites/default/files/documentation/eco_and_workarounds_for_bugs_in_esp32_en.pdf
void IRAM_ATTR HalTWatch::powerInterrupt(void)
{
  _isPowerInterruptTriggered = true;
  detachInterrupt(HAL_POWER_INT_PIN);
  attachInterrupt(HAL_POWER_INT_PIN, powerInterruptReset, RISING);
  gpio_wakeup_enable((gpio_num_t)HAL_POWER_INT_PIN, GPIO_INTR_HIGH_LEVEL);
}


bool HalTWatch::sdCardInit(void)
{
  sdCardSpi = new SPIClass(HSPI);
  sdCardSpi->begin(HAL_SD_SCK_PIN,HAL_SD_MISO_PIN,HAL_SD_MOSI_PIN,HAL_SD_CS_PIN);

  // Dedicated SPI does not set the pins correct before sleeping, so lets stick to shared SPI
  SdSpiConfig sdConfig(HAL_SD_CS_PIN, SHARED_SPI, HAL_T_WATCH_SD_SPI_CLK, sdCardSpi);

  for(uint8_t g = 0; g < HAL_SD_INIT_RETRIES; g++)
  {
    if(sdCard.begin(sdConfig))
      { return true; }
    delay(100);
  }
  
  return false;
}


void HalTWatch::irDiodeInit(void)
{
  // Get ir diode a new instance and begin
  irDiode = new IRsend(HAL_IR_PIN);
  irDiode->begin();
}


bool HalTWatch::powerDisplaytouch(bool onOff)
{
  bool result = power.setLDO3Voltage(3300);
  bool result1 = power.setPowerOutPut(AXP202_LDO3,onOff);

  return ((result == AXP_PASS)&&(result1 == AXP_PASS)) ? true : false;
}

bool HalTWatch::displayInit()
{
  spi_clock_speed(SPI_MASTER_FREQ_80M);
  spi_master_init(&currentDisplayConfig, HAL_ST7889_MOSI, HAL_ST7889_SCK, HAL_ST7789_CS, HAL_ST7789_DC, HAL_ST7789_RST, GPIO_NUM_NC);
  lcdInit(&currentDisplayConfig, HAL_DISPLAY_WIDTH, HAL_DISPLAY_HEIGHT, 0, 0);
  return true;
}

bool HalTWatch::switchDisplay(bool on_off)
{
  if(on_off)
    { lcdDisplayOn(&currentDisplayConfig); }
  else
    { lcdDisplayOff(&currentDisplayConfig); }
  return true;
}


bool HalTWatch::backlightInit(void)
{
    int8_t result = power.setLDO2Voltage(3300);
    ledcSetup(HAL_BACKLIGHT_PWM_CHANNEL, 60, 8);                                  
    ledcAttachPin(HAL_BACKLIGHT_PIN, HAL_BACKLIGHT_PWM_CHANNEL);
    setBacklight(false);
    return (result == AXP_PASS) ? true : false;
}

bool HalTWatch::setBacklight(bool On_Off)
{
    int8_t result1 = power.setPowerOutPut(AXP202_LDO2, On_Off);

    // Important to save 1.5mA wired power consumption during sleep because LED PWM pin draws current when 1
    ledcWrite(HAL_BACKLIGHT_PWM_CHANNEL, On_Off ? ((_setBacklightIntensityInPercent*0xff) / 100) : 0);

    return (result1 == AXP_PASS) ? true : false;
}

bool HalTWatch::setBacklightIntensity(uint8_t intensityInPercent)
{
    _setBacklightIntensityInPercent = intensityInPercent > 100 ? 100 : intensityInPercent;
    ledcWrite(HAL_BACKLIGHT_PWM_CHANNEL,(_setBacklightIntensityInPercent*0xff)/100);
    return true;
}


bool HalTWatch::touchInit(TwoWire &theBus)
{
  bool result = false, result1 = false;

  result1 = resetTouch();
  result = touch.begin(theBus);
  touch.setTheshold(32);
  touch.disableINT();

  // Important: Autocalibration changes the monitor time, reduces the time to hibernation. Saves 3mA current
  touch.enableAutoCalibration();
  return result && result1;
}

bool HalTWatch::resetTouch(void)
{
  int8_t result = power.setPowerOutPut(AXP202_EXTEN,true);
  delay(15);
  power.setPowerOutPut(AXP202_EXTEN, false);
  //Trst Min = 5ms
  delay(10);
  power.setPowerOutPut(AXP202_EXTEN, true);

  return (result == AXP_PASS) ? true : false;
}


bool HalTWatch::gpsInit(void)
{
    _gpsRawFrameBuffer = (char*) ps_malloc(HAL_GPS_RAW_FRAME_BUFFER_SIZE);
    
    HAL_LOG("HAL: Resizing gps RX Buffer from default to %u. Buffer size is now %u", 
      HAL_GPS_RAW_FRAME_BUFFER_SIZE,
      Serial1.setRxBufferSize(HAL_GPS_RAW_FRAME_BUFFER_SIZE));
    
    pinMode(HAL_GPS_1PPS, INPUT);
    pinMode(HAL_GPS_WAKEUP, OUTPUT);
    
    switchGps(true,true);
    delay(2000);

    // Set default baud fro 9600 to 115200
    Serial1.begin(9600, SERIAL_8N1, HAL_GPS_RX, HAL_GPS_TX);
    Serial1.println("$PCAS01,5*19");
    Serial1.flush();
    delay(1000);

    // Go back to configured baud
    Serial1.updateBaudRate(115200);
    HAL_LOG("HAL: Setting GPS default baud from 9600 to 115200. Serial1 baud is now: %u", Serial1.baudRate());

    // Set default satellite systems to use is GPS only
    Serial1.println("$PCAS04,7*1E");
    HAL_LOG("HAL: Enabling GPS + BAIDU + GLONASS as default");
    
    Serial1.flush();
    delay(1000);

    switchGps(false,false);

    // Read garbage data
    while(Serial1.available())
      { Serial1.read(); }
    return true;
}

bool HalTWatch::switchGps(bool On_Off, bool Wakeup)
{
  while(Serial1.available())
    { Serial1.read(); }

  int8_t result = power.setLDO4Voltage(AXP202_LDO4_3300MV);
  int8_t result1 = power.setPowerOutPut(AXP202_LDO4,On_Off);

  // As long as wakeup is high, the gps module is sending data
  wakeupGps(Wakeup);

  return ((result == AXP_PASS) && (result1 == AXP_PASS)) ? true : false;
}

void HalTWatch::wakeupGps(bool onOff)
{
  if(onOff)
  {
    HAL_LOG("HAL: Reset gps data before turning gps on from wakeup");

    // Create a clean class and override the existing with with
    GpsDecoderClass tmp;
    gps = tmp;
  }
  
  // As long as wakeup is high, the gps module is sending data
  digitalWrite(HAL_GPS_WAKEUP,onOff);
}

bool HalTWatch::gpsLoop(void)
{
  uint32_t count = Serial1.available();
  if(count == 0)
   { return false; }

  if(count > HAL_GPS_RAW_FRAME_BUFFER_SIZE)
    { count = HAL_GPS_RAW_FRAME_BUFFER_SIZE; }

  Serial1.read(&_gpsRawFrameBuffer[0], count);
  for(uint32_t g = 0; g < count; g++)
  {
    //Serial.write(_gpsRawFrameBuffer[g]);
    gps.decode(_gpsRawFrameBuffer[g]);
  }
  return true;
}

size_t HalTWatch::gpsWrite(const char * buffer, size_t size)
{
    return Serial1.write((uint8_t*) buffer, size);
}

bool HalTWatch::vibrationInit(TwoWire &theWire = Wire)
{
  int8_t result = power.setGPIOMode(HAL_VIBRATION_ENABLE, AXP_IO_OUTPUT_HIGH_MODE);

  bool result1 = vibration.begin(&theWire);
  vibration.selectLibrary(1);
  
  // I2C trigger by sending 'go' command 
  // default, internal trigger when sending GO command
  vibration.setMode(DRV2605_MODE_INTTRIG);

  power.setGPIOMode(HAL_VIBRATION_ENABLE, AXP_IO_OUTPUT_LOW_MODE);

  return (result == AXP_PASS && result1 == true) ? true : false;
}

bool HalTWatch::vibrate(uint8_t pattern)
{
  int8_t result = power.setGPIOMode(HAL_VIBRATION_ENABLE, AXP_IO_OUTPUT_HIGH_MODE);

  // Play waveform. Pattern=0 to stop after that
  vibration.setWaveform(0, pattern);
  vibration.setWaveform(1, 0);
  _isvibrationTriggered = true;
  vibration.go();

  return (result == AXP_PASS) ? true : false;
}

void HalTWatch::vibrationLoop(void)
{
  if(!_isvibrationTriggered)
    { return; }
  
  // If no longer playing, reset
  if (vibration.readRegister8(DRV2605_REG_GO) == 0)
  {
      _isvibrationTriggered = false;
      power.setGPIOMode(HAL_VIBRATION_ENABLE, AXP_IO_OUTPUT_LOW_MODE);
  }
}


bool HalTWatch::rtcInit(TwoWire &theWire = Wire)
{
  // https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf page 54
  // Output from RTC is Open-Drain, esp23 pin does not have pullup or down
  pinMode(HAL_RTC_INTERRUPT,INPUT);
  attachInterrupt(HAL_RTC_INTERRUPT, rtcInterrupt, FALLING);

  bool result = rtc.begin(&theWire);
  rtc.writeSqwPinMode(PCF8563_SquareWaveOFF);
  rtc.start();
  rtc.enable1HzInterruptByTimer();

  readRtc(&currentRtcTimestamp);
  return result;
}

void IRAM_ATTR HalTWatch::rtcInterrupt(void)
{
  _rtc1sTrigger = true;
}

void HalTWatch::adjustRtc(DateTime dt)
{
  rtc.adjust(dt);
  rtc.start();

  // IMPORTANT: Enable 1Hz interrupt clock, else the watch won't work
  rtc.enable1HzInterruptByTimer();
}

bool HalTWatch::readRtc(DateTime *dt)
{
  DateTime tmpStamp = rtc.now();

  if(!tmpStamp.isValid())
  {
    HAL_LOG("HAL: Read RTC time in loop is not valid");
    return false;
  }

  *dt = tmpStamp;
  return true;
}


bool HalTWatch::accelInit(TwoWire &theWire = Wire)
{
  _accelI2cBus = &theWire;
  bool result = accel.begin(accelReadRegister, accelWriteRegister, delay);

  Acfg cfg;
  // Check in 12.5Hz pattern for data. At least 12.5Hz to recognize tap-tap on display
  cfg.odr = BMA4_OUTPUT_DATA_RATE_12_5HZ;
  cfg.range = BMA4_ACCEL_RANGE_2G;
  cfg.bandwidth = BMA4_ACCEL_NORMAL_AVG4;
  // Continous mode neccessary to detect tap-tap on display
  cfg.perf_mode = BMA4_CONTINUOUS_MODE;
  accel.setAccelConfig(cfg);

  // Warning : Need to use feature, you must first enable the accelerometer
  accel.enableAccel();

  struct bma4_int_pin_config config ;
  config.edge_ctrl = BMA4_LEVEL_TRIGGER;
  config.lvl = BMA4_ACTIVE_HIGH;
  config.od = BMA4_PUSH_PULL;
  config.output_en = BMA4_OUTPUT_ENABLE;
  config.input_en = BMA4_INPUT_DISABLE;
  accel.setINTPinConfig(config, BMA4_INTR1_MAP);

  // https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf page 54
  pinMode(HAL_ACCEL_INTERRUPT, INPUT);
  attachInterrupt(HAL_ACCEL_INTERRUPT, accelInterrupt, RISING);
  gpio_wakeup_enable((gpio_num_t)HAL_ACCEL_INTERRUPT, GPIO_INTR_HIGH_LEVEL);

  // Need to raise the wrist function, need to set the correct axis
  // https://www.mouser.com/datasheet/2/783/BST-BMA423-DS000-1509600.pdf
  struct bma423_axes_remap remap_data;
  remap_data.x_axis = 1;
  remap_data.x_axis_sign = 1;
  remap_data.y_axis = 0;
  remap_data.y_axis_sign = 1;
  remap_data.z_axis  = 2;
  remap_data.z_axis_sign  = 1;
  accel.setRemapAxes(&remap_data);

  accel.enableFeature(BMA423_STEP_CNTR, true);
  accel.enableFeature(BMA423_WAKEUP, true);
  accel.enableFeature(BMA423_TILT, true);

  accel.resetStepCounter();

  accel.enableWakeupInterrupt();
  accel.enableTiltInterrupt();

  accel.getINT();

  return result;
}

// Have to build our edge detection via interrupt by ourself, because ESP does not support it
// Had to move gpio_wakeup_enable also to here, because the needed deatachInterrupt also disables the wakeup
// https://www.espressif.com/sites/default/files/documentation/eco_and_workarounds_for_bugs_in_esp32_en.pdf
void IRAM_ATTR HalTWatch::accelInterruptReset(void)
{
  detachInterrupt(HAL_ACCEL_INTERRUPT);
  attachInterrupt(HAL_ACCEL_INTERRUPT, accelInterrupt, RISING);
  gpio_wakeup_enable((gpio_num_t)HAL_ACCEL_INTERRUPT,GPIO_INTR_HIGH_LEVEL);
}

// Have to build our edge detection via interrupt by ourself, because ESP does not support it
// Had to move gpio_wakeup_enable also to here, because the needed deatachInterrupt also disables the wakeup
// https://www.espressif.com/sites/default/files/documentation/eco_and_workarounds_for_bugs_in_esp32_en.pdf
void IRAM_ATTR HalTWatch::accelInterrupt(void)
{
  _bmaIrqStatus = true;
  detachInterrupt(HAL_ACCEL_INTERRUPT);
  attachInterrupt(HAL_ACCEL_INTERRUPT, accelInterruptReset, FALLING);
  gpio_wakeup_enable((gpio_num_t)HAL_ACCEL_INTERRUPT, GPIO_INTR_LOW_LEVEL);
}

uint16_t HalTWatch::accelReadRegister(uint8_t address, uint8_t reg, uint8_t *data, uint16_t len)
{
  _instance->_accelI2cBus->beginTransmission(address);
  _instance->_accelI2cBus->write(reg);
  _instance->_accelI2cBus->endTransmission();
  _instance->_accelI2cBus->requestFrom((uint8_t)address, (uint8_t)len);
  uint8_t i = 0;
  while (_instance->_accelI2cBus->available()) {
      data[i++] = _instance->_accelI2cBus->read();
  }
  return 0;
}

uint16_t HalTWatch::accelWriteRegister(uint8_t address, uint8_t reg, uint8_t *data, uint16_t len)
{
  _instance->_accelI2cBus->beginTransmission(address);
  _instance->_accelI2cBus->write(reg);
  _instance->_accelI2cBus->write(data, len);
  return (0 !=  _instance->_accelI2cBus->endTransmission());
}


bool HalTWatch::wifiInit(void)
{
  wifi = &WiFi;
  mdns = &MDNS;
  
  // Force wifi driver in another state to create needed classes for higher things like servers
  wifi->mode(WIFI_MODE_STA);

  // Delay to avoid errors in reg cb
  delay(100);
  bool result = wifi->mode(WIFI_MODE_NULL);
  
  return result;
}


bool HalTWatch::bluetoothInit(void)
{
  // Nothing to test here, so for legacy its just true
  return true;
}


bool HalTWatch::espInit(void)
{
  // Everything below 0 bytes is stored internally, the rest automatically in PSRAM
  heap_caps_malloc_extmem_enable(0);

  esp = &ESP;

  // 80MHz is minium, below, SD wont work and ESP reboots, because task watchdog throws errors
  // Set it to 240, that we have the right clock for I2C and so on during 240Mhz. If set to 80 later it will reduce correctly
  // If not, the frequencys would be 3 times higher causing more current consumption
  espSetCpuFrequency(240);
  return true;
}

bool HalTWatch::espSetCpuFrequency(uint32_t frequencyMhz)
{
  // flush serial before cpu freq changing
  serialHal->flush();

  bool res = setCpuFrequencyMhz(frequencyMhz);
  
  // Init serial, to get HAL_LOG working after frequency changing
  serialInit(HAL_SERIAL_BAUD);                                                            

  HAL_LOG("HAL: Set CPU frequency to %u MHz was %s", frequencyMhz, res ? "ok" : "not ok");
  return res;
}

void HalTWatch::putEspToSleep(void)
{
  esp_light_sleep_start();
}

bool HalTWatch::espSetWakeupSource(uint8_t source)
{
  switch (source)
  {
    case HAL_SLEEP_WAKEUP_SOURCE_GPIOS:
      HAL_LOG("HAL: Enable GPIO interrupts %s", esp_sleep_enable_gpio_wakeup() == ESP_OK?"true":"false");
    break;

    case HAL_SLEEP_WAKEUP_SOURCE_TIMER:
      HAL_LOG("HAL: Enable timer interrupt %s", esp_sleep_enable_timer_wakeup(HAL_SLEEP_WAKEUP_TIME*1000000) == ESP_OK?"true":"false");
    break;

    default:
      return false;
    break;
  }
  return true;
}

uint8_t HalTWatch::espGetWakeupSource()
{
  return (uint8_t)esp_sleep_get_wakeup_cause();
}