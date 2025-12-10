// SquareLine LVGL GENERATED FILE
// EDITOR VERSION: SquareLine Studio 1.1.1
// LVGL VERSION: 8.3.3
// PROJECT: SquareLine_Project

#include "./GuiService.hpp"
#include "ui.h"
#include "hal/HalTWatch.hpp"
#include "Kernel/Kernel.hpp"
#include "Kernel/PowerManager/PowerManager.hpp"
#include "Kernel/appHandler/appHandler.hpp"

void statusbarWifiClicked(lv_event_t * e)
{
	// If imgbtn not clicked, turn on wifi
    if(!(lv_obj_get_state(ui_sbImgButtonWifiMax) & LV_STATE_CHECKED))
    {
        Kernel::PowerManagerClass::getInstance()->unsubscribe(POWER_MANAGER_ESP_WIFI);       // Turn off wifi
    }
    else
    {
        Kernel::PowerManagerClass::getInstance()->subscribe(POWER_MANAGER_ESP_WIFI);         // Turn on wifi
    }
}

void statusbarBluetoothClicked(lv_event_t * e)
{
	// If imgbtn not clicked, turn on bluetooth
    if(!(lv_obj_get_state(ui_sbImgButtonBluetoothMax) & LV_STATE_CHECKED))
    {
        Kernel::PowerManagerClass::getInstance()->unsubscribe(POWER_MANAGER_ESP_BLUETOOTH);       // Turn off Bluetooth
    }
    else
    {
        Kernel::PowerManagerClass::getInstance()->subscribe(POWER_MANAGER_ESP_BLUETOOTH);         // Turn on Bluetooth
    }
}

void statusbarLocationClicked(lv_event_t * e)
{
	// If imgbtn not clicked, turn on location
    if(!(lv_obj_get_state(ui_sbImgButtonLocationMax) & LV_STATE_CHECKED))
    {
        Kernel::PowerManagerClass::getInstance()->unsubscribe(POWER_MANAGER_PER_GPS);       // Turn off GPS
    }
    else
    {
        Kernel::PowerManagerClass::getInstance()->subscribe(POWER_MANAGER_PER_GPS);         // Turn on GPS
    }
}

void statusbarAllwaysOnClicked(lv_event_t * e)
{
    // No longer used, gui service loop checks state of allways on and prevents sleep
}

void statusbarRebootReleased(lv_event_t * e)
{
	// If reboot slider is allmost on the right restart the esp32
    if(lv_slider_get_value(ui_sbSliderRebootMax) > 93)
    {
        Kernel::getInstance()->restart();
    }
}

void stausbarSetBrightnessChanged(lv_event_t * e)
{
    // Set brightness when changed
    HalTWatch::getInstance()->setBacklightIntensity(lv_slider_get_value(ui_sbSliderBrightnessMax));             // Update brightness
}

void statusbarShutdownReleased(lv_event_t * e)
{
	// If shutdown slider is allmost on the right restart the esp32
    if(lv_slider_get_value(ui_sbSliderShutdownMax) > 93)
    {
        Kernel::getInstance()->shutdown();
    }
}

void unlockScreen(lv_event_t * e)
{
    Kernel::GuiServiceClass::getInstance()->setGuiTimeout(Kernel::GuiServiceClass::getInstance()->getSettings().mainTimeout);       // Reset timeout to main timeout	
    Kernel::GuiServiceClass::getInstance()->resetLockscreen();                                                                      // Reset lockscreen
}

void mainScreenTouched(lv_event_t * e)
{
    // As soon the mainscreen is touched and the lockscreen should be shown, do it
	if(Kernel::GuiServiceClass::getInstance()->getLockscreenStatus())
    {
        lv_obj_clear_flag(ui_mainLockscreen,LV_OBJ_FLAG_HIDDEN);
    }
}

void statusbarLoad(lv_event_t * e)
{
    // Scroll to top when sb is maximized
    lv_obj_scroll_to(ui_statusbar,1,1, LV_ANIM_OFF);
    
    // Set initial brightness value for arc slider
    lv_slider_set_value(ui_sbSliderBrightnessMax,HalTWatch::getInstance()->getBacklightIntensity(),LV_ANIM_OFF);
}

void StartAppWrapper(lv_event_t *e)
{
    Kernel::AppHandlerClass::getInstance()->startApp((uint32_t)e->user_data);
}

void appScreenOnLoad(lv_event_t * e)
{
    // Clear app list
    lv_obj_clean(appList);

	/*Add buttons to the list*/
    const Kernel::AppHandlerClass::appListStruct *apps = Kernel::AppHandlerClass::getInstance()->getAppList();
    uint32_t appCount = Kernel::AppHandlerClass::getInstance()->getAppListCount();
    lv_obj_t * list_btn;
    for(uint32_t g=0;g<appCount;g++)
    {
        // Add every used app to the app list, and link the begin function of the app to it
        if(apps[g].isUsed)
        {
            list_btn = lv_list_add_btn(appList, apps[g].icon, apps[g].description);
            lv_obj_add_event_cb(list_btn, StartAppWrapper, LV_EVENT_CLICKED, (void *)g);
        }
    }
}
