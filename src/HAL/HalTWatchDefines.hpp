//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of HAL_T_Watch
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: Friday August 27th 2021 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef HAL_T_WATCH_DEFINES_H_
#define HAL_T_WATCH_DEFINES_H_

//==============================================================================
// Defines
//------------------------------------------------------------------------------

// Serial
#define LOG(fmt, ...) (HalTWatch::getInstance()->serialHal->printf("%09lu: " fmt "\n", millis(), ##__VA_ARGS__))                       // Print formated string via serial
#define LOG_FLUSH() (HalTWatch::getInstance()->serialHal->flush(false))                                                                // Flush RX and TX

// Watch name
#define HAL_WATCH_DEFAULT_NAME          "FredWATCH"                // Default name for watch

#define HAL_SERIAL_BAUD     2000000                                // Baud of debug serial

#define HAL_POWER_INT_PIN   35                                     // power chip interupt pin

#define HAL_DISPLAY_HEIGHT  240                                    // Height of display in pixel
#define HAL_DISPLAY_WIDTH   240                                    // Width of display in pixel
#define HAL_BACKLIGHT_PIN   25                                     // IO to enable the backlight on the display
#define HAL_BACKLIGHT_PWM_CHANNEL 0                                // PWM Channel for backlight control
#define HAL_ST7789_CS       GPIO_NUM_5                             // IO for CS pin of ST7789
#define HAL_ST7789_DC       GPIO_NUM_27                            // IO for DC pin of ST7789
#define HAL_ST7789_RST      GPIO_NUM_NC                            // IO for RST of ST7789 is not used
#define HAL_ST7889_MOSI     GPIO_NUM_19                            // VSPI MOSI
#define HAL_ST7889_SCK      GPIO_NUM_18                            // VSPI SCK

#define HAL_IR_PIN          2                                      // IO for IR diode

#define HAL_SD_SCK_PIN      14                                     // IO for SD Clock pin
#define HAL_SD_MISO_PIN     4                                      // IO for SD MISO
#define HAL_SD_MOSI_PIN     15                                     // IO for SD MOSI
#define HAL_SD_CS_PIN       13                                     // IO for SD CS
#define HAL_T_WATCH_SD_SPI_CLK 25000000UL                          // SPI CLK frequency
#define HAL_SD_INIT_RETRIES      3                                 // Max SD init retries

#define HAL_GPS_RAW_FRAME_BUFFER_SIZE      (16*1024)               // RX Buffer in Bytes
#define HAL_GPS_RX          36                                     // IO for GPS RX
#define HAL_GPS_TX          26                                     // IO for GPS TX
#define HAL_GPS_1PPS        34                                     // IO for GPS 1pps
#define HAL_GPS_WAKEUP      33                                     // IO for HAL GPS WAKEUP

#define HAL_VIBRATION_ENABLE AXP_GPIO_0                            // IO to enable vibration motor

#define HAL_RTC_INTERRUPT   37                                     // IO for RTC interrupt

#define HAL_ACCEL_INTERRUPT 39                                     // IO for ACCEL interrupt

#define HAL_TOUCH_INTERRUPT 38                                     // IO for Touch interrupt



// Wakeup sources for light sleep
#define HAL_SLEEP_WAKEUP_SOURCE_GPIOS   0                          // Accelerometer or power ic as wakeup source
#define HAL_SLEEP_WAKEUP_SOURCE_TIMER   1                          // Timer can wake up the watch
#define HAL_SLEEP_WAKEUP_TIME           20                          // Timer wakeup interval in s


// Pattern for vibration motor
#define HAL_PATTERN_STRONG_CLICK_100     1
#define HAL_PATTERN_STRONG_CLICK_60     2
#define HAL_PATTERN_STRONG_CLICK_30     3
#define HAL_PATTERN_SHARP_CLICK_100     4
#define HAL_PATTERN_SHARP_CLICK_60     5
#define HAL_PATTERN_SHARP_CLICK_30     6
#define HAL_PATTERN_SOFT_BUMP_100     7
#define HAL_PATTERN_SOFT_BUMP_60     8
#define HAL_PATTERN_SOFT_BUMP_30     9
#define HAL_PATTERN_DOUBLE_CLICK_100     10
#define HAL_PATTERN_DOUBLE_CLICK_60     11
#define HAL_PATTERN_TRIPLE_CLICK_100     12
#define HAL_PATTERN_SOFT_FUZZ_60     13
#define HAL_PATTERN_STRONG_BUZZ_100     14
#define HAL_PATTERN_750_MS_ALERT_100     15
#define HAL_PATTERN_1000_MS_ALERT_100     16
#define HAL_PATTERN_STRONG_CLICK_1_100     17
#define HAL_PATTERN_STRONG_CLICK_2_80     18
#define HAL_PATTERN_STRONG_CLICK_3_60     19
#define HAL_PATTERN_STRONG_CLICK_4_30     20
#define HAL_PATTERN_MEDIUM_CLICK_1_100     21
#define HAL_PATTERN_MEDIUM_CLICK_2_80     22
#define HAL_PATTERN_MEDIUM_CLICK_3_60     23
#define HAL_PATTERN_SHARP_TICK_1_100     24
#define HAL_PATTERN_SHARP_TICK_2_80     25
#define HAL_PATTERN_SHARP_TICK_3_60     26
#define HAL_PATTERN_SHORT_DOUBLE_CLICK_STRONG_1_100     27
#define HAL_PATTERN_SHORT_DOUBLE_CLICK_STRONG_2_80     28
#define HAL_PATTERN_SHORT_DOUBLE_CLICK_STRONG_3_60     29
#define HAL_PATTERN_SHORT_DOUBLE_CLICK_STRONG_4_30     30
#define HAL_PATTERN_SHORT_DOUBLE_CLICK_MEDIUM_1_100     31
#define HAL_PATTERN_SHORT_DOUBLE_CLICK_MEDIUM_2_80     32
#define HAL_PATTERN_SHORT_DOUBLE_CLICK_MEDIUM_3_60     33
#define HAL_PATTERN_SHORT_DOUBLE_SHARP_TICK_1_100     34
#define HAL_PATTERN_SHORT_DOUBLE_SHARP_TICK_2_80     35
#define HAL_PATTERN_SHORT_DOUBLE_SHARP_TICK_3_60     36
#define HAL_PATTERN_LONG_DOUBLE_SHARP_CLICK_STRONG_1_100     37
#define HAL_PATTERN_LONG_DOUBLE_SHARP_CLICK_STRONG_2_80     38
#define HAL_PATTERN_LONG_DOUBLE_SHARP_CLICK_STRONG_3_60     39
#define HAL_PATTERN_LONG_DOUBLE_SHARP_CLICK_STRONG_4_30     40
#define HAL_PATTERN_LONG_DOUBLE_SHARP_CLICK_MEDIUM_1_100     41
#define HAL_PATTERN_LONG_DOUBLE_SHARP_CLICK_MEDIUM_2_80     42
#define HAL_PATTERN_LONG_DOUBLE_SHARP_CLICK_MEDIUM_3_60     43
#define HAL_PATTERN_LONG_DOUBLE_SHARP_TICK_1_100     44
#define HAL_PATTERN_LONG_DOUBLE_SHARP_TICK_2_80     45
#define HAL_PATTERN_LONG_DOUBLE_SHARP_TICK_3_60     46
#define HAL_PATTERN_BUZZ_1_100     47
#define HAL_PATTERN_BUZZ_2_80     48
#define HAL_PATTERN_BUZZ_3_60     49
#define HAL_PATTERN_BUZZ_4_40     50
#define HAL_PATTERN_BUZZ_5_20     51
#define HAL_PATTERN_PULSING_STRONG_1_100     52
#define HAL_PATTERN_PULSING_STRONG_2_60     53
#define HAL_PATTERN_PULSING_MEDIUM_1_100     54
#define HAL_PATTERN_PULSING_MEDIUM_2_60     55
#define HAL_PATTERN_PULSING_SHARP_1_100     56
#define HAL_PATTERN_PULSING_SHARP_2_60     57
#define HAL_PATTERN_TRANSITION_CLICK_1_100     58
#define HAL_PATTERN_TRANSITION_CLICK_2_80     59
#define HAL_PATTERN_TRANSITION_CLICK_3_60     60
#define HAL_PATTERN_TRANSITION_CLICK_4_40     61
#define HAL_PATTERN_TRANSITION_CLICK_5_20     62
#define HAL_PATTERN_TRANSITION_CLICK_6_10     63
#define HAL_PATTERN_TRANSITION_HUM_1_100     64
#define HAL_PATTERN_TRANSITION_HUM_2_80     65
#define HAL_PATTERN_TRANSITION_HUM_3_60     66
#define HAL_PATTERN_TRANSITION_HUM_4_40     67
#define HAL_PATTERN_TRANSITION_HUM_5_20     68
#define HAL_PATTERN_TRANSITION_HUM_6_10     69
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_LONG_SMOOTH_1_100_to_0     70
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_LONG_SMOOTH_2_100_to_0     71
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_MEDIUM_SMOOTH_1_100_to_0     72
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_MEDIUM_SMOOTH_2_100_to_0     73
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_SHORT_SMOOTH_1_100_to_0     74
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_SHORT_SMOOTH_2_100_to_0     75
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_LONG_SHARP_1_100_to_0     76
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_LONG_SHARP_2_100_to_0     77
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_MEDIUM_SHARP_1_100_to_0     78
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_MEDIUM_SHARP_2_100_to_0     79
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_SHORT_SHARP_1_100_to_0     80
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_SHORT_SHARP_2_100_to_0     81
#define HAL_PATTERN_TRANSITION_RAMP_UP_LONG_SMOOTH_1_0_to_100     82
#define HAL_PATTERN_TRANSITION_RAMP_UP_LONG_SMOOTH_2_0_to_100     83
#define HAL_PATTERN_TRANSITION_RAMP_UP_MEDIUM_SMOOTH_1_0_to_100     84
#define HAL_PATTERN_TRANSITION_RAMP_UP_MEDIUM_SMOOTH_2_0_to_100     85
#define HAL_PATTERN_TRANSITION_RAMP_UP_SHORT_SMOOTH_1_0_to_100     86
#define HAL_PATTERN_TRANSITION_RAMP_UP_SHORT_SMOOTH_2_0_to_100     87
#define HAL_PATTERN_TRANSITION_RAMP_UP_LONG_SHARP_1_0_to_100     88
#define HAL_PATTERN_TRANSITION_RAMP_UP_LONG_SHARP_2_0_to_100     89
#define HAL_PATTERN_TRANSITION_RAMP_UP_MEDIUM_SHARP_1_0_to_100     90
#define HAL_PATTERN_TRANSITION_RAMP_UP_MEDIUM_SHARP_2_0_to_100     91
#define HAL_PATTERN_TRANSITION_RAMP_UP_SHORT_SHARP_1_0_to_100     92
#define HAL_PATTERN_TRANSITION_RAMP_UP_SHORT_SHARP_2_0_to_100     93
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_LONG_SMOOTH_1_50_to_0     94
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_LONG_SMOOTH_2_50_to_0     95
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_MEDIUM_SMOOTH_1_50_to_0     96
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_MEDIUM_SMOOTH_2_50_to_0     97
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_SHORT_SMOOTH_1_50_to_0     98
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_SHORT_SMOOTH_2_50_to_0     99
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_LONG_SHARP_1_50_to_0     100
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_LONG_SHARP_2_50_to_0     101
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_MEDIUM_SHARP_1_50_to_0     102
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_MEDIUM_SHARP_2_50_to_0     103
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_SHORT_SHARP_1_50_to_0     104
#define HAL_PATTERN_TRANSITION_RAMP_DOWN_SHORT_SHARP_2_50_to_0     105
#define HAL_PATTERN_TRANSITION_RAMP_UP_LONG_SMOOTH_1_0_to_50     106
#define HAL_PATTERN_TRANSITION_RAMP_UP_LONG_SMOOTH_2_0_to_50     107
#define HAL_PATTERN_TRANSITION_RAMP_UP_MEDIUM_SMOOTH_1_0_to_50     108
#define HAL_PATTERN_TRANSITION_RAMP_UP_MEDIUM_SMOOTH_2_0_to_50     109
#define HAL_PATTERN_TRANSITION_RAMP_UP_SHORT_SMOOTH_1_0_to_50     110
#define HAL_PATTERN_TRANSITION_RAMP_UP_SHORT_SMOOTH_2_0_to_50     111
#define HAL_PATTERN_TRANSITION_RAMP_UP_LONG_SHARP_1_0_to_50     112
#define HAL_PATTERN_TRANSITION_RAMP_UP_LONG_SHARP_2_0_to_50     113
#define HAL_PATTERN_TRANSITION_RAMP_UP_MEDIUM_SHARP_1_0_to_50     114
#define HAL_PATTERN_TRANSITION_RAMP_UP_MEDIUM_SHARP_2_0_to_50     115
#define HAL_PATTERN_TRANSITION_RAMP_UP_SHORT_SHARP_1_0_to_50     116
#define HAL_PATTERN_TRANSITION_RAMP_UP_SHORT_SHARP_2_0_to_50     117
#define HAL_PATTERN_LONG_BUZZ_FOR_PROGRAMMATIC_STOPPING_100     118
#define HAL_PATTERN_SMOOTH_HUM_1_NO_KICK_OR_BRAKE_PULSE_50     119
#define HAL_PATTERN_SMOOTH_HUM_2_NO_KICK_OR_BRAKE_PULSE_40     120
#define HAL_PATTERN_SMOOTH_HUM_3_NO_KICK_OR_BRAKE_PULSE_30     121
#define HAL_PATTERN_SMOOTH_HUM_4_NO_KICK_OR_BRAKE_PULSE_20    122
#define HAL_PATTERN_SMOOTH_HUM_5_NO_KICK_OR_BRAKE_PULSE_10     123

#endif // HAL_T_Watch_H_ //


