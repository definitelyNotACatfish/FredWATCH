// SquareLine LVGL GENERATED FILE
// EDITOR VERSION: SquareLine Studio 1.2.0
// LVGL VERSION: 8.2.0
// PROJECT: SquareLine_Project

#include "ui.h"
#include "Kernel/Kernel.hpp"
#include "kernel/appHandler/appHandler.hpp"


void buttonCloseBatteryApp(lv_event_t * e)
{
	// Tell the apphandler, that I want to stop my app
	Kernel::AppHandlerClass::getInstance()->stopApp();
}
