// SquareLine LVGL GENERATED FILE
// EDITOR VERSION: SquareLine Studio 1.2.0
// LVGL VERSION: 8.2.0
// PROJECT: SquareLine_Project

#include "ui.h"
#include "HAL/HalTWatch.hpp"
#include "kernel/appHandler/appHandler.hpp"

HalTWatch *flashLightEvents = HalTWatch::getInstance();                   // HAL


void screenLoadStart(lv_event_t * e)
{
	// When screen is loaded get current brightness
	lv_slider_set_value(ui_sliderBrightness,flashLightEvents->getBacklightIntensity(),LV_ANIM_OFF);
}

void sliderValueChanged(lv_event_t * e)
{
	// Set new brightness here
	flashLightEvents->setBacklightIntensity(lv_slider_get_value(ui_sliderBrightness));
}


void closeProgram(lv_event_t * e)
{
	// Tell the apphandler, that I want to stop my app
	Kernel::AppHandlerClass::getInstance()->stopApp();
}
