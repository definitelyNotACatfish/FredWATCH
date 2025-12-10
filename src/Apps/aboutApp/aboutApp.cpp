//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of AboutAppClass
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 03.09.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "aboutApp.hpp"
#include "Kernel/Services/VersionInfoService/VersionInfoService.hpp"
#include "ui.h"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
AboutAppClass *AboutAppClass::_instance = 0;                               // Instance to 0


//==============================================================================
// Constructor
//------------------------------------------------------------------------------
AboutAppClass::AboutAppClass()
{
  // WARNING do nothing other here, registering starts when classes are instanciated before the code starts
  registerApp(AboutAppClass::begin, AboutAppClass::loop, AboutAppClass::stop, (char*)"Über diese Uhr", &ui_img_about_png);
}

AboutAppClass::~AboutAppClass()
{
  unregisterApp();
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void AboutAppClass::begin(void)
{
  // Init GUI here, when this function is called, the lvgl stack has been initialized before. Else it would cause a ESP reset
  // Do not use lvgl generated init, themes are not cleared and fill the RAM
  ui_aboutApp_screen_init();
  lv_disp_load_scr(ui_aboutApp);

  lv_label_set_text_fmt(ui_FirmwareVersion, "FW Version: %s", Kernel::VersionInfoServiceClass::getInstance()->firmwareVersion.c_str());
  lv_label_set_text_fmt(ui_HardwareVersion, "HW Version: %s", Kernel::VersionInfoServiceClass::getInstance()->hardwareVersion.c_str());
  lv_label_set_text_fmt(ui_HardwareInformation, "HW Infos:\n%s",Kernel::VersionInfoServiceClass::getInstance()->hardwareInformation.c_str());
  lv_label_set_text_fmt(ui_UsedLibraries, "Bibliotheken:\n%s", Kernel::VersionInfoServiceClass::getInstance()->libraryVersions.c_str());
  ABOUT_APP_LOG("About App: begin");
}

void AboutAppClass::loop(void)
{
}

void AboutAppClass::stop(void)
{
  lv_obj_del(ui_aboutApp);
  ABOUT_APP_LOG("About App: stop"); 
}
