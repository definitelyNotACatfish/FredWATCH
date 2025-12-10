#ifndef RTC_LIB_FIXED_H_
#define RTC_LIB_FIXED_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "RTClib.h"


//==============================================================================
// Defines
//------------------------------------------------------------------------------
#define PCF8563_ADDRESS 0x51       ///< I2C address for PCF8563
#define PCF8563_CLKOUTCONTROL 0x0D ///< CLKOUT control register
#define PCF8563_CONTROL_1 0x00     ///< Control and status register 1
#define PCF8563_CONTROL_2 0x01     ///< Control and status register 2
#define PCF8563_VL_SECONDS 0x02    ///< register address for VL_SECONDS
#define PCF8563_CLKOUT_MASK 0x83   ///< bitmask for SqwPinMode on CLKOUT pin

#define PCF8563_CONTROL_2       0x01     ///< Control and status register 2
#define PCF8563_TIMER_CONTROL   0x0e     ///< Timer control register
#define PCF8563_TIMER_REGISTER  0x0f     ///< Timer register
#define PCF8563_TC_4096HZ       0b00     /// Timer Clock sources
#define PCF8563_TC_64HZ         0b01
#define PCF8563_TC_1HZ          0b10
#define PCF8563_TC_1_60HZ       0b11     ///


//==============================================================================
// Class
//------------------------------------------------------------------------------
class RTC_PCF8563_Extended : RTC_I2C
{
  public:
  bool begin(TwoWire *wireInstance = &Wire);
  bool lostPower(void);
  void adjust(const DateTime &dt);
  DateTime now();
  void start(void);
  void stop(void);
  uint8_t isrunning();
  Pcf8563SqwPinMode readSqwPinMode();
  void writeSqwPinMode(Pcf8563SqwPinMode mode);
  void enable1HzInterruptByTimer(void);
};

#endif // RTC_LIB_FIXED_H_
