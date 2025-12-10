// SquareLine LVGL GENERATED FILE
// EDITOR VERSION: SquareLine Studio 1.2.0
// LVGL VERSION: 8.2.0
// PROJECT: SquareLine_Project

#include "ui.h"
#include "kernel/appHandler/appHandler.hpp"
#include "weatherApp.hpp"

void buttonCloseWeatherApp(lv_event_t * e)
{
	// Tell the apphandler, that I want to stop my app
	Kernel::AppHandlerClass::getInstance()->stopApp();
}

void refreshWeatherInfos(lv_event_t * e)
{
	// Trigger only refresh, so refresh is not done in render task
	WeatherApp::getInstance()->triggerRefreshWeatherData();
}
