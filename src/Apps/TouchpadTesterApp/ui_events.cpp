// SquareLine LVGL GENERATED FILE
// EDITOR VERSION: SquareLine Studio 1.2.1
// LVGL VERSION: 8.2.0
// PROJECT: touchPadTester

#include "ui.h"
#include "kernel/appHandler/appHandler.hpp"


void buttonCloseTouchPadTesterApp(lv_event_t * e)
{
	// Tell the apphandler, that I want to stop my app
	Kernel::AppHandlerClass::getInstance()->stopApp();
}
