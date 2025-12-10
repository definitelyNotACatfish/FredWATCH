//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of TestAppClass
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 17.02.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "FtpServerGuiApp.hpp"
#include "HAL/HalTWatch.hpp"
#include "ui.h"
#include "Kernel/Services/FtpServerService/FtpServerService.hpp"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
FtpServerGuiClass *FtpServerGuiClass::_instance = 0;                               // Instance to 0

HalTWatch *ftpServerGuiHal = HalTWatch::getInstance();                   // HAL

//==============================================================================
// Constructor
//------------------------------------------------------------------------------
FtpServerGuiClass::FtpServerGuiClass()
{
  // WARNING do nothing other here, registering starts when classes are instanciated before the code starts
  registerApp(FtpServerGuiClass::begin,FtpServerGuiClass::loop,FtpServerGuiClass::stop,(char*)"FTP Server",&ui_img_ftpicon_png);
}

FtpServerGuiClass::~FtpServerGuiClass()
{
  unregisterApp();
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void FtpServerGuiClass::begin(void)
{
  // Init GUI here, when this function is called, the lvgl stack has been initialized before. Else it would cause a ESP reset
  // Do not use lvgl generated init, themes are not cleared and fill the RAM
  ui_ftpGuiServerApp_screen_init();
  lv_disp_load_scr(ui_ftpGuiServerApp);
  FTP_SERVER_GUI_LOG("FTP GUI App: begin");
}

void FtpServerGuiClass::loop(void)
{
  static uint32_t lastSecond=0;

  if(lastSecond != ftpServerGuiHal->currentRtcTimestamp.second())
  {
    lastSecond = ftpServerGuiHal->currentRtcTimestamp.second();

    // Fill the labels
    lv_label_set_text_fmt(ui_labelUsername,"Username:\n#00ff00 %s#",Kernel::FtpServerServiceClass::getInstance()->getUsername().c_str());
    lv_label_set_text_fmt(ui_labelPassword,"Password:\n#00ff00 %s#",Kernel::FtpServerServiceClass::getInstance()->getPassword().c_str());
    
    // If wifi is available print address, else show no wifi
    if(ftpServerGuiHal->wifi->isConnected())
    {
      lv_label_set_text_fmt(ui_labelAddress,"Address:\n#00ff00 %s:%u#",
      ftpServerGuiHal->wifi->localIP().toString().c_str(),
      Kernel::FtpServerServiceClass::getInstance()->getControlPort());
    }
    else
    {
      lv_label_set_text_fmt(ui_labelAddress,"Address:\n#00ff00 No WIFI#");
    }
    
    //FTP_SERVER_GUI_LOG("FTP GUI App: loop");
  } 
}

void FtpServerGuiClass::stop(void)
{
  lv_obj_del(ui_ftpGuiServerApp);
  FTP_SERVER_GUI_LOG("FTP GUI App: stop"); 
}
