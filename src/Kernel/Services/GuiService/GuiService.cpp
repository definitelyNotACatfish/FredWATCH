//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of GuiServiceClass
///
///
//-----------------------------------------------------------------------------
// $Header: c:\Users\FKSN\Desktop\ESP32_Smart_Watch\ESPSmartWatch\src\Kernel\GUI\GUI.cpp $
// $Author: FKSN $
// $Change: $
// $DateTime: Friday October 15th 2021 $
//
// Creator: 
// Compiler: PlatformIO 
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "GuiService.hpp"
#include "ui.h"
#include "./Statusbar/Statusbar.hpp"
#include "./WakeupFromUsbInterrupt/WakeupFromUsbInterrupt.hpp"
#include "./NotificationConsumer/NotificationConsumer.hpp"
#include "./WallpaperLoader/WallpaperLoader.hpp"

#include "HAL/HalTWatch.hpp"
#include "Kernel/PowerManager/PowerManager.hpp"
#include "HelperLibraries/JsonLoader/JsonLoader.hpp"
#include "kernel/Services/StepCounterService/StepCounterService.hpp"
#include "Kernel/appHandler/appHandler.hpp"
#include "Kernel/Services/UptimeCounterService/UptimeCounterService.hpp"


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::GuiServiceClass *Kernel::GuiServiceClass::_instance = 0;                                // Initialize the _instance with 0, important, that the getInstance() can create one
bool Kernel::GuiServiceClass::_showLockscreen = false;                                          // Should lockscreen be shown for GUI
uint8_t Kernel::GuiServiceClass::_appstate = HardwareInit;                                      // Statemachine of GUI

uint64_t Kernel::GuiServiceClass::_daylyDisplayOnTimeInMs = 0;
uint64_t Kernel::GuiServiceClass::_lastUptimeTimeInMs = 0;


//==============================================================================
// Constructor
//------------------------------------------------------------------------------
Kernel::GuiServiceClass::GuiServiceClass()
{
  registerService(Kernel::GuiServiceClass::loop,(char*)"GUI Service");
}

Kernel::GuiServiceClass::~GuiServiceClass()
{
  unregisterService();
  GUI_SERVICE_LOG("GUI Service: Unregistered");
}


//==============================================================================
// Functions
//------------------------------------------------------------------------------
bool Kernel::GuiServiceClass::loadSettings(void)
{ 
  JsonLoader guiServiceJsonLoader;                                                        // Get _instance of json loader
  
  DynamicJsonDocument config(GUI_SERVICE_SETTINGS_JSON_SIZE);

  if(!guiServiceJsonLoader.load(GUI_SERVICE_SETTINGS_JSON, config))
  {
    GUI_SERVICE_LOG("GUI Service: Failed to load settings, JSON document not found on card");
    return false;
  }                                                                                      // Load JSON return false if error occured
  
  _settings.lockscreenTimeout = config["lockscreenTimeout"]|GUI_SERVICE_LOCKSCREEN_TIMEOUT;                                                    // lockscreen timeout
  _settings.mainTimeout = config["mainTimeout"]|GUI_SERVICE_MAIN_TIMEOUT;                                                                      // main timeout
  _settings.enableDynamicFontColor = config["enableDynamicFontColor"]|GUI_SERVICE_ENABLE_DYNAMIC_FONT_COLOR;

  // Deallocate json loader
  guiServiceJsonLoader.unload();

  return true;
}


bool Kernel::GuiServiceClass::begin(void)
{
    if(!loadSettings())return false;                                              // Load settings

    _actualTimeoutGuiMs = _settings.mainTimeout;                                  // Default is main timeout

    WallpaperLoaderClass::getInstance()->load(GUI_SERVICE_WALLPAPER_PATH_MAIN_BACKGROUND); // Load default wallpaper

    // Do not use lvgl generated init, themes are not cleared and fill the RAM
    ui_leftScreen_screen_init();
    ui_mainScreen_screen_init();
    ui_notificationScreen_screen_init();
    ui_appsScreen_screen_init();
    ui_statusbarScreen_screen_init();
    // Additional settings loaded because Studio does not implement them
    lv_obj_set_style_bg_opa(ui_mainScreen, LV_OPA_TRANSP, LV_STATE_DEFAULT);                    // Make background transparent
    lv_obj_set_style_bg_opa(ui_notificationScreen, LV_OPA_TRANSP, LV_STATE_DEFAULT);            // Make background transparent
    lv_obj_set_style_bg_opa(ui_leftScreen, LV_OPA_TRANSP, LV_STATE_DEFAULT);                    // Make background transparent
    lv_obj_set_style_bg_opa(ui_appsScreen, LV_OPA_TRANSP, LV_STATE_DEFAULT);                    // Make background transparent
    lv_obj_set_style_bg_opa(ui_statusbarScreen, LV_OPA_TRANSP, LV_STATE_DEFAULT);               // Make background transparent
    
    lv_disp_load_scr( ui_mainScreen);
    
    Kernel::PowerManagerClass::getInstance()->registerFunctionBeforeSleep(resetLoopStatemachine,(char*)"Reset GUI loop statemachine");
    
    lv_obj_clean(notificationList);
    lv_list_add_text(notificationList, "Benachrichtigungen:");
    Kernel::GuiServiceClass::NotificationConsumer::getInstance()->begin();

    updateDisplayedValues();
    return true;
}


void Kernel::GuiServiceClass::updateDisplayedValues(void)
{
    static uint32_t lastMinute = 0, lastSecond = 0, lastDay = 0;
    DateTime ts = HalTWatch::getInstance()->currentRtcTimestamp;

    Kernel::GuiServiceClass::StatusbarClass::getInstance()->loop();
    Kernel::GuiServiceClass::NotificationConsumer::getInstance()->loop();

    if (lastDay != ts.day())
    {
        lastDay = ts.day();
        GUI_SERVICE_LOG("GUI Service: Once a day trigger triggered");

        // Reset dayly ontime counter
        _daylyDisplayOnTimeInMs = 0;

        lv_calendar_set_showed_date(ui_leftScreenCalendar, ts.year(), ts.month());

        showNextRandomBackgroundPicture();
    }

    if(ts.minute() != lastMinute)
    {
        lastMinute = ts.minute();
    
        lv_calendar_set_today_date(ui_leftScreenCalendar, ts.year(), ts.month(), ts.day());
    }

    if (ts.second() != lastSecond)
    {
        lastSecond = ts.second();
        
        // Update step counter
        lv_label_set_text_fmt(ui_mainLabelStepcounter, GUI_SERVICE_LOCK_SCREEN_STEP_COUNTER_DEFAULT, 
            Kernel::StepCounterServiceClass::getInstance()->getCurrentDayStepCounter(),
            Kernel::StepCounterServiceClass::getInstance()->getCurrentDayCaloriesInKcal(),
            Kernel::StepCounterServiceClass::getInstance()->getCurrentDayWalkedDistanceKm());

        lv_label_set_text_fmt(ui_mainLabelTimeHours, GUI_SERVICE_LOCK_SCREEN_TIME_HOURS,ts.hour());
        lv_label_set_text_fmt(ui_mainLabelTimeMinutes, GUI_SERVICE_LOCK_SCREEN_TIME_MINUTES,ts.minute());
        lv_label_set_text_fmt(ui_mainLabelTimeSeconds, GUI_SERVICE_LOCK_SCREEN_TIME_SECONDS,ts.second());
        
        char days[7][3] = GUI_SERVICE_LOCK_SCREEN_WEEKDAYS_DEFAULT;
        lv_label_set_text_fmt(ui_mainLabelDateDay, GUI_SERVICE_LOCK_SCREEN_DATE_DAY,days[ts.dayOfTheWeek()]);
        lv_label_set_text_fmt(ui_mainLabelDate, GUI_SERVICE_LOCK_SCREEN_DATE,ts.day(),ts.month(),ts.year()-2000);
    }
}


void Kernel::GuiServiceClass::showNextRandomBackgroundPicture()
{
    File32 wallpaperDir = HalTWatch::getInstance()->sdCard.open(GUI_SERVICE_WALLPAPER_PATH, FILE_READ);
    File32 temporaryFile;
    uint32_t filesInCurrentDir = 0;

    wallpaperDir.rewindDirectory();
    temporaryFile = wallpaperDir.openNextFile();
    while(temporaryFile)
    {
        if(temporaryFile)
            filesInCurrentDir++;

        temporaryFile = wallpaperDir.openNextFile();
    }
    
    uint32_t rand = random(0, filesInCurrentDir);
    wallpaperDir.rewindDirectory();
    for(uint32_t g=0;g<rand;g++)
    {
        temporaryFile = wallpaperDir.openNextFile();
    }
    if(temporaryFile)
    {
        if (!temporaryFile.isDirectory())
        {
            String absolutePath(GUI_SERVICE_WALLPAPER_PATH);
            absolutePath.concat("/");
            char filename[255] = {0};
            temporaryFile.getName(filename, sizeof(filename) - 1);
            absolutePath.concat(filename);
            GUI_SERVICE_LOG("GUI Service: Open next wallpaper \"%s\"", absolutePath.c_str());                      // Build absolute file path
            WallpaperLoaderClass::getInstance()->load(absolutePath.c_str());                                       // Open Wallpaper
        
            // If dynamic font color should be used
            if(Kernel::GuiServiceClass::getInstance()->_settings.enableDynamicFontColor)
            {
                lv_color_t value = WallpaperLoaderClass::getInstance()->fontColor;
                lv_obj_set_style_text_color(ui_mainLabelTimeHours, value,  LV_PART_MAIN | LV_STATE_DEFAULT);
                lv_obj_set_style_text_color(ui_mainLabelTimeMinutes, value,  LV_PART_MAIN | LV_STATE_DEFAULT);
                lv_obj_set_style_text_color(ui_mainLabelTimeSeconds, value,  LV_PART_MAIN | LV_STATE_DEFAULT);
                lv_obj_set_style_text_color(ui_mainLabelStepcounter, value,  LV_PART_MAIN | LV_STATE_DEFAULT);
                lv_obj_set_style_text_color(ui_mainLabelDate, value,  LV_PART_MAIN | LV_STATE_DEFAULT);
                lv_obj_set_style_text_color(ui_mainLabelDateDay, value,  LV_PART_MAIN | LV_STATE_DEFAULT);

                lv_obj_set_style_img_recolor(ui_mainImgStepcounterMin, value, LV_PART_MAIN | LV_STATE_DEFAULT);
                lv_obj_set_style_img_recolor_opa(ui_mainImgStepcounterMin, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

                lv_obj_set_style_img_recolor(ui_mainImgLocationMin, value, LV_PART_MAIN | LV_STATE_DEFAULT);
                lv_obj_set_style_img_recolor_opa(ui_mainImgLocationMin, 128, LV_PART_MAIN | LV_STATE_DEFAULT);
                
                lv_obj_set_style_img_recolor(ui_mainImgBluetoothMin, value, LV_PART_MAIN | LV_STATE_DEFAULT);
                lv_obj_set_style_img_recolor_opa(ui_mainImgBluetoothMin, 128, LV_PART_MAIN | LV_STATE_DEFAULT);
                
                lv_obj_set_style_img_recolor(ui_mainImgWifiMin, value, LV_PART_MAIN | LV_STATE_DEFAULT);
                lv_obj_set_style_img_recolor_opa(ui_mainImgWifiMin, 128, LV_PART_MAIN | LV_STATE_DEFAULT);
                
                lv_obj_set_style_img_recolor(ui_mainImgBatteryMin, value, LV_PART_MAIN | LV_STATE_DEFAULT);
                lv_obj_set_style_img_recolor_opa(ui_mainImgBatteryMin, 128, LV_PART_MAIN | LV_STATE_DEFAULT);
            }
        }
    }
}


void Kernel::GuiServiceClass::resetLoopStatemachine(void)
{
    // Reset _appstate before sleep to hardware init
    _appstate = HardwareInit;
    GUI_SERVICE_LOG("GUI Service: Reset to HardwareInit before sleep");
}


void Kernel::GuiServiceClass::loop(void)
{
    Kernel::GuiServiceClass::WakeupFromUsbInterruptClass::getInstance()->loop();

    switch(_appstate)
    {
        // Hardware Init is necessary because, the hw needs one cycle to organize its stuff first after sleep
        // Falls intentionally through
        case HardwareInit:            
            if(HalTWatch::getInstance()->espGetWakeupSource() == POWER_WAKEUP_CAUSE_TIMER)
            {
                _appstate = DisplayOffMode;
                Kernel::PowerManagerClass::getInstance()->subscribe(POWER_MANAGER_ESP_ACTIVE);
                GUI_SERVICE_LOG("GUI Service: Hardware Init in display off mode");
                break;
            }

        case HardwareInitWhileAppRunning:            
            Kernel::PowerManagerClass::getInstance()->subscribe(POWER_MANAGER_ESP_ACTIVE);
            Kernel::PowerManagerClass::getInstance()->subscribe(POWER_MANAGER_PER_DISP_TOUCH);
            Kernel::PowerManagerClass::getInstance()->activate(POWER_MANAGER_ESP_WIFI);
            Kernel::PowerManagerClass::getInstance()->activate(POWER_MANAGER_ESP_BLUETOOTH);

            lv_disp_trig_activity(NULL);
            _appstate = DisplayOnMode;

            GUI_SERVICE_LOG("GUI Service: HardwareInit(WhileAppRunning) when display turns on");
            break;

        case DisplayOffMode:
            updateDisplayedValues();
            _appstate = DeInitDisplayOffMode;          
        break;

        case DisplayOnMode:
            _lastUptimeTimeInMs = Kernel::UptimeCounterServiceClass::getInstance()->getUptimeInMilliSeconds();
            GUI_SERVICE_LOG("GUI Service: Last uptime %llu ms", _lastUptimeTimeInMs);

            Kernel::PowerManagerClass::getInstance()->subscribe(POWER_MANAGER_PER_BACKLIGHT);                                    // Turn on backlight
            
            if(Kernel::AppHandlerClass::getInstance()->isAppRunning())
            {
                _appstate = AppRunning;
                lv_obj_invalidate(lv_scr_act());
                break;
            }
            
            _showLockscreen = true;
            _appstate = LoadGUI;
        break;

        case LoadGUI:
            lv_scr_load(ui_mainScreen);
            lv_obj_add_flag(ui_mainLockscreen, LV_OBJ_FLAG_HIDDEN);

            lv_obj_invalidate(lv_scr_act());
            
            _appstate = DisplayOnModeLoop;
        break;

        case AppRunning:
            if(HalTWatch::getInstance()->power.isPEKLongtPressIRQ())
            {
                GUI_SERVICE_LOG("GUI Service: Force stopping current running app");
                Kernel::AppHandlerClass::getInstance()->stopApp();
            }

            // If app decides to stop, load watch GUI now
            if(!Kernel::AppHandlerClass::getInstance()->isAppRunning())
            {
                GUI_SERVICE_LOG("GUI Service: App is no longer running, return to watch GUI");
                _appstate = LoadGUI;
                break;
            }

            if(((lv_disp_get_inactive_time(NULL) >= Kernel::GuiServiceClass::getInstance()->_actualTimeoutGuiMs)
                || HalTWatch::getInstance()->power.isPEKShortPressIRQ())
                && !(lv_obj_get_state(ui_sbImgButtonAllwaysOnMax) && LV_STATE_CHECKED))
            {
                _appstate = DeInitDisplayOnMode;

                Kernel::GuiServiceClass::getInstance()->_actualTimeoutGuiMs = Kernel::GuiServiceClass::getInstance()->_settings.mainTimeout;                       // Change Timeout when lock screen is visible
                Kernel::PowerManagerClass::getInstance()->unsubscribe(POWER_MANAGER_PER_BACKLIGHT);
                Kernel::PowerManagerClass::getInstance()->deactivate(POWER_MANAGER_ESP_WIFI);
                Kernel::PowerManagerClass::getInstance()->activate(POWER_MANAGER_ESP_BLUETOOTH);
            }
        break;

        case DisplayOnModeLoop:
            if(Kernel::AppHandlerClass::getInstance()->isAppRunning())
            {
                _appstate = AppRunning;
                break;
            }

            updateDisplayedValues();
            
            if(((lv_disp_get_inactive_time(NULL) >= Kernel::GuiServiceClass::getInstance()->_actualTimeoutGuiMs) 
                || HalTWatch::getInstance()->power.isPEKShortPressIRQ())
                && !(lv_obj_get_state(ui_sbImgButtonAllwaysOnMax) && LV_STATE_CHECKED))
            {
                _appstate = DeInitDisplayOnMode;
                Kernel::GuiServiceClass::getInstance()->_actualTimeoutGuiMs = Kernel::GuiServiceClass::getInstance()->_settings.lockscreenTimeout;
                Kernel::PowerManagerClass::getInstance()->unsubscribe(POWER_MANAGER_PER_BACKLIGHT);
                Kernel::PowerManagerClass::getInstance()->deactivate(POWER_MANAGER_ESP_WIFI);
                Kernel::PowerManagerClass::getInstance()->deactivate(POWER_MANAGER_ESP_BLUETOOTH);
            }
        break;

        // Case intentionally falls through
        case DeInitDisplayOnMode:
            Kernel::PowerManagerClass::getInstance()->unsubscribe(POWER_MANAGER_PER_DISP_TOUCH);

            GUI_SERVICE_LOG("GUI Service: Uptime before sleep %llu ms", Kernel::UptimeCounterServiceClass::getInstance()->getUptimeInMilliSeconds());
            _daylyDisplayOnTimeInMs += (Kernel::UptimeCounterServiceClass::getInstance()->getUptimeInMilliSeconds() - _lastUptimeTimeInMs);
            GUI_SERVICE_LOG("GUI Service: Dayly display ontime %llu ms", _daylyDisplayOnTimeInMs);

        case DeInitDisplayOffMode:
            Kernel::PowerManagerClass::getInstance()->unsubscribe(POWER_MANAGER_ESP_ACTIVE);
            
            // If someone else uses the esp, goto preSleep, else deinit
            if(Kernel::PowerManagerClass::getInstance()->getSubscribers(POWER_MANAGER_ESP_ACTIVE)>=1)
            {
                GUI_SERVICE_LOG("GUI: Going to pre sleep");
                _appstate = PreSleep;
            }
            else{_appstate = HardwareInit;}
        break;

        // Someone keeps the ESP running, wait till the watch goes to sleep
        case PreSleep:
            if(HalTWatch::getInstance()->power.isPEKShortPressIRQ() || HalTWatch::getInstance()->accel.isDoubleClick() || HalTWatch::getInstance()->accel.isTilt())
            {
                _appstate = Kernel::AppHandlerClass::getInstance()->isAppRunning() ? HardwareInitWhileAppRunning : HardwareInit;
                GUI_SERVICE_LOG("GUI: Going from pre sleep to HardwareInit or HardwareInitWhileAppRunning");
            }
        break;

        // If something strange happens
        default:
            GUI_SERVICE_LOG("GUI: Statemachine falls into unknown state");
        break;
    }
}

