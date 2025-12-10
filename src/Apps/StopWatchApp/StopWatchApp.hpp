#ifndef STOP_WATCH_APP_H_
#define STOP_WATCH_APP_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "apps/AppBaseClass.hpp"


//==============================================================================
// Define
//------------------------------------------------------------------------------
#define STOP_WATCH_APP_DEBUG                                                    // If uncommented, debug is used

#ifdef STOP_WATCH_APP_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define STOP_WATCH_APP_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define STOP_WATCH_APP_FLUSH() LOG_FLUSH()
#else
    #define STOP_WATCH_APP_LOG(fmt,...)
    #define STOP_WATCH_APP_FLUSH()
#endif


//==============================================================================
// Class
//------------------------------------------------------------------------------
class StopWatchAppClass : private AppBaseClass
{
    private:
    static class StopWatchAppClass *_instance;
    StopWatchAppClass();

    static void loopApp(void);
    static void beginApp(void);

    uint64_t _currentStopWatchTimeInMs = 0;
    uint64_t _timestampOfStopWatchLastLoopRunInMs = 0;
    bool _isStopWatchRunning = false;
    void increaseStopWatchTimeCounter(void);
    void printStopWatchTimeToScreen(void);


    bool _isTimerRunning = false;
    uint64_t _currentTimerTimeInMs = 0;
    uint64_t _timestampOfTimerLastLoopRunInMs = 0;
    void handleTimerSecondTick(void);
    void timerAlert(void);
    void printUpdatedTimerToScreen(void);
    void readInputValuesFromTimer(void);
    enum TimerHandlerSecondTicksStates{ NoAlarm, AlarmPending, Alarm};
    TimerHandlerSecondTicksStates _timerHandlerSecondTickStateMachine = NoAlarm;
    bool _timerTriggeredWatchToStayOn = false;
    

    public:
    StopWatchAppClass(StopWatchAppClass const&) = delete;
    void operator=(StopWatchAppClass const&) = delete;

    static class StopWatchAppClass *getInstance()
    {
        if (!_instance)
            _instance = new StopWatchAppClass();
        return _instance;
    }

    void startStopWatch(void);
    void stopStopWatch(void);
    void resetStopWatch(void);

    void stopTimer(void);
    void startTimer(void);

    ~StopWatchAppClass();

    static void stopApp(void);
};




#endif