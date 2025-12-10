// SquareLine LVGL GENERATED FILE
// EDITOR VERSION: SquareLine Studio 1.2.0
// LVGL VERSION: 8.2.0
// PROJECT: GPS

#include "ui.h"
#include "kernel/appHandler/appHandler.hpp"
#include "Kernel/PowerManager/PowerManager.hpp"
#include "gpsApp.hpp"
#include "Kernel/Services/GpsSatelliteUpdaterService/GpsSatelliteUpdaterService.hpp"

void buttonCloseApp1(lv_event_t * e)
{
	// Tell the apphandler, that I want to stop my app
	Kernel::AppHandlerClass::getInstance()->stopApp();
}

void activateGPS(lv_event_t * e)
{
	// Activate location on if checked, or turn it off
	if(lv_obj_get_state(ui_switchEnable) & LV_STATE_CHECKED)
    {
		// If gps has not been activated, do so
		if(!GpsAppClass::getInstance()->activatedGPS)
		{
	        Kernel::PowerManagerClass::getInstance()->activate(POWER_MANAGER_PER_GPS);
			GpsAppClass::getInstance()->activatedGPS = true;
		}
    }
    else
    {
		// If gps has been activated, deactivate it
		if(GpsAppClass::getInstance()->activatedGPS)
		{
        	Kernel::PowerManagerClass::getInstance()->deactivate(POWER_MANAGER_PER_GPS);
			GpsAppClass::getInstance()->activatedGPS = false;
		}
	}
}

void TriggerGpsSync(lv_event_t * e)
{
	Kernel::GpsSatelliteUpdaterServiceClass::getInstance()->triggerUpdate();
}
