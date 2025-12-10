//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "StopWatchApp.hpp"
#include "Kernel/Services/UptimeCounterService/UptimeCounterService.hpp"
#include "Kernel/PowerManager/PowerManager.hpp"
#include "ui.h"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
StopWatchAppClass *StopWatchAppClass::_instance = 0;                               // Instance to 0

//==============================================================================
// Constructor
//------------------------------------------------------------------------------
StopWatchAppClass::StopWatchAppClass()
{
  // WARNING do nothing other here, registering starts when classes are instanciated before the code starts
  registerApp(StopWatchAppClass::beginApp, StopWatchAppClass::loopApp, StopWatchAppClass::stopApp, 
                (char*)"Stopuhr", &ui_img_clock_png);
}

StopWatchAppClass::~StopWatchAppClass()
{
  unregisterApp();
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void StopWatchAppClass::beginApp(void)
{
  // Init GUI here, when this function is called, the lvgl stack has been initialized before. Else it would cause a ESP reset
  // Do not use lvgl generated init, themes are not cleared and fill the RAM
  ui_StopWatchRoot_screen_init();
  ui_StopWatchTimer_screen_init();
  lv_disp_load_scr(ui_StopWatchRoot);
  STOP_WATCH_APP_LOG("Stop Watch App: begin");
}


void StopWatchAppClass::loopApp(void)
{
  static uint64_t lastMillisStopWatch = 0;
  static uint64_t lastMillisTimer = 0;

  uint64_t currentMillis = Kernel::UptimeCounterServiceClass::getInstance()->getUptimeInMilliSeconds();

  if(((currentMillis - lastMillisStopWatch) > 100) & _instance->_isStopWatchRunning)
  {
    lastMillisStopWatch = currentMillis;
    _instance->printStopWatchTimeToScreen();
    _instance->increaseStopWatchTimeCounter();
  }

  if(((currentMillis - lastMillisTimer) > 500) & _instance->_isTimerRunning)
  {
    lastMillisTimer = currentMillis;
    _instance->handleTimerSecondTick();
  }
}


void StopWatchAppClass::stopApp(void)
{
  _instance->stopStopWatch();
  _instance->resetStopWatch();

  _instance->stopTimer();

  lv_obj_del(ui_StopWatchRoot);
  lv_obj_del(ui_StopWatchTimer);
  STOP_WATCH_APP_LOG("Stop Watch App: stop");
}


void StopWatchAppClass::printStopWatchTimeToScreen(void)
{
  uint32_t _stopWatchTimeInSeconds = _instance->_currentStopWatchTimeInMs / (uint64_t)1000;
  uint32_t minutes = _stopWatchTimeInSeconds / 60;
  _stopWatchTimeInSeconds -= minutes * 60;
  uint32_t seconds = _stopWatchTimeInSeconds;
  uint32_t milliSeconds = _instance->_currentStopWatchTimeInMs % 1000;

  lv_label_set_text_fmt(ui_MinutesSecondsLabel, "%02u:%02u", minutes, seconds );
  lv_label_set_text_fmt(ui_MilliSecondsLabel, "%03u", milliSeconds);
}


void StopWatchAppClass::startStopWatch(void)
{
  _isStopWatchRunning = true;
  _timestampOfStopWatchLastLoopRunInMs = Kernel::UptimeCounterServiceClass::getInstance()->getUptimeInMilliSeconds();
  STOP_WATCH_APP_LOG("Stop Watch App: Start Stopwatch");
}


void StopWatchAppClass::stopStopWatch(void)
{
  _isStopWatchRunning = false;
  STOP_WATCH_APP_LOG("Stop Watch App: Stop Stopwatch");
}


void StopWatchAppClass::resetStopWatch(void)
{
  _timestampOfStopWatchLastLoopRunInMs = Kernel::UptimeCounterServiceClass::getInstance()->getUptimeInMilliSeconds();
  _currentStopWatchTimeInMs = 0;
  printStopWatchTimeToScreen();
  STOP_WATCH_APP_LOG("Stop Watch App: Reset Stopwatch");
}


void StopWatchAppClass::increaseStopWatchTimeCounter(void)
{
  _currentStopWatchTimeInMs += Kernel::UptimeCounterServiceClass::getInstance()->getUptimeInMilliSeconds() - _timestampOfStopWatchLastLoopRunInMs;
  _timestampOfStopWatchLastLoopRunInMs = Kernel::UptimeCounterServiceClass::getInstance()->getUptimeInMilliSeconds();
}


void StopWatchAppClass::startTimer(void)
{
  lv_obj_add_state(ui_HoursRoller, LV_STATE_DISABLED);
  lv_obj_add_state(ui_MinutesRoller, LV_STATE_DISABLED);
  lv_obj_add_state(ui_SecondsRoller, LV_STATE_DISABLED);
  lv_obj_add_state(ui_ResetButtonTimer, LV_STATE_DISABLED);

  readInputValuesFromTimer();
  _timestampOfTimerLastLoopRunInMs = Kernel::UptimeCounterServiceClass::getInstance()->getUptimeInMilliSeconds();

  _isTimerRunning = true;
}


void StopWatchAppClass::stopTimer(void)
{
  _isTimerRunning = false;
  lv_obj_clear_state(ui_HoursRoller, LV_STATE_DISABLED);
  lv_obj_clear_state(ui_MinutesRoller, LV_STATE_DISABLED);
  lv_obj_clear_state(ui_SecondsRoller, LV_STATE_DISABLED);
  lv_obj_clear_state(ui_ResetButtonTimer, LV_STATE_DISABLED);

  if(_timerTriggeredWatchToStayOn)
  {
    _timerTriggeredWatchToStayOn = false;
    Kernel::PowerManagerClass::getInstance()->unsubscribe(POWER_MANAGER_ESP_ACTIVE);
    STOP_WATCH_APP_LOG("Timer triggered watch to stay on, reset this here");
  }

  _timerHandlerSecondTickStateMachine = NoAlarm;
}


void StopWatchAppClass::handleTimerSecondTick()
{
  static uint8_t lastSecond = 0;

  switch(_timerHandlerSecondTickStateMachine)
  {
    case NoAlarm:
      if(_currentTimerTimeInMs <= (HAL_SLEEP_WAKEUP_TIME * 1000))
      {
        Kernel::PowerManagerClass::getInstance()->subscribe(POWER_MANAGER_ESP_ACTIVE);
        _timerTriggeredWatchToStayOn = true;
        _timerHandlerSecondTickStateMachine = AlarmPending;
        STOP_WATCH_APP_LOG("Alarm is happening in less than %us. Watch stays on from here. Switch to alarm pending", 
                              HAL_SLEEP_WAKEUP_TIME);
      }
    break;

    case AlarmPending:
      if(_currentTimerTimeInMs == 0)
      {
        _timerHandlerSecondTickStateMachine = Alarm;
        timerAlert();
        STOP_WATCH_APP_LOG("Alarm is happening. Switch to alarm");
      }
    break;

    case Alarm:
      if(lastSecond != HalTWatch::getInstance()->currentRtcTimestamp.second())
      {
        lastSecond = HalTWatch::getInstance()->currentRtcTimestamp.second();
        timerAlert();
        STOP_WATCH_APP_LOG("Active alarm: Triggering alert");
        return;
      }
    break;

    default:
      STOP_WATCH_APP_LOG("StopWatch: Critical error in handleTimerSecondTick, stopping app");
      STOP_WATCH_APP_FLUSH();
      stopApp();
    break;
  }

  uint64_t passedTimeToSubstractFromTimerInMs = 
                Kernel::UptimeCounterServiceClass::getInstance()->getUptimeInMilliSeconds() - _timestampOfTimerLastLoopRunInMs;
  
  // Prevent underflow, set _currentTimerTimeInMs to 0 if needed
  _currentTimerTimeInMs -= passedTimeToSubstractFromTimerInMs <= _currentTimerTimeInMs 
                                      ? passedTimeToSubstractFromTimerInMs : _currentTimerTimeInMs;

  printUpdatedTimerToScreen();
  _timestampOfTimerLastLoopRunInMs = Kernel::UptimeCounterServiceClass::getInstance()->getUptimeInMilliSeconds();
}


void StopWatchAppClass::timerAlert(void)
{
  // Alarm works, vibration takes some time till it starts
  HalTWatch::getInstance()->vibrate(HAL_PATTERN_750_MS_ALERT_100);
}


void StopWatchAppClass::printUpdatedTimerToScreen(void)
{
  uint64_t currentTimerTimeInSeconds = _currentTimerTimeInMs / 1000;
  uint32_t hours = currentTimerTimeInSeconds / 3600;
  currentTimerTimeInSeconds -= hours * 3600;
  uint32_t minutes = currentTimerTimeInSeconds / 60;
  currentTimerTimeInSeconds -= minutes * 60;
  uint32_t seconds = currentTimerTimeInSeconds;

  lv_roller_set_selected(ui_HoursRoller, hours, LV_ANIM_OFF);
  lv_roller_set_selected(ui_MinutesRoller, minutes, LV_ANIM_OFF);
  lv_roller_set_selected(ui_SecondsRoller, seconds, LV_ANIM_OFF);
}


void StopWatchAppClass::readInputValuesFromTimer(void)
{
  // Index here matches the seconds and minutes timer practically
  uint32_t hours = lv_roller_get_selected(ui_HoursRoller);  
  uint32_t minutes = lv_roller_get_selected(ui_MinutesRoller);  
  uint32_t seconds = lv_roller_get_selected(ui_SecondsRoller);

  _currentTimerTimeInMs = (hours*(uint32_t)3600000) + (minutes*(uint32_t)60000) + (seconds*(uint32_t)1000);
  STOP_WATCH_APP_LOG("Stop Watch: Timer set to %llu ms from %02u:%02u:%02u", 
      _currentTimerTimeInMs
      , hours
      , minutes
      , seconds);
}


