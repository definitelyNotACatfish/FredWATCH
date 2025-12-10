//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of WifiAppClass
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 03.02.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "wifiApp.hpp"
#include "HAL/HalTWatch.hpp"
#include "ui.h"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
WifiAppClass *WifiAppClass::_instance = 0;                               // Instance to 0

//==============================================================================
// Constructor
//------------------------------------------------------------------------------
WifiAppClass::WifiAppClass()
{
  // WARNING do nothing other here, registering starts when classes are instanciated before the code starts
  registerApp(WifiAppClass::begin,WifiAppClass::loop,WifiAppClass::stop,(char*)"WiFi",&ui_img_wifiicon_png);
}

WifiAppClass::~WifiAppClass()
{
  unregisterApp();
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void WifiAppClass::begin(void)
{
  // Init GUI here, when this function is called, the lvgl stack has been initialized before. Else it would cause a ESP reset
  // Do not use lvgl generated init, themes are not cleared and fill the RAM
  ui_wifiApp_screen_init();
  lv_disp_load_scr(ui_wifiApp);
  WIFI_APP_LOG("Wifi App: begin");
}

void WifiAppClass::loop(void)
{
  static uint32_t lastSecond=0;

  if(lastSecond != HalTWatch::getInstance()->currentRtcTimestamp.second())
  {
    lastSecond = HalTWatch::getInstance()->currentRtcTimestamp.second();

    lv_label_set_text_fmt(ui_labelConnected, "Verbunden: #00ff00 %s#",HalTWatch::getInstance()->wifi->isConnected()?"wahr":"falsch");
    lv_label_set_text_fmt(ui_labelTxPower, "Tx Leistung: #00ff00 %2.1f dBm#",HalTWatch::getInstance()->wifi->getTxPower()/4.0);
    lv_label_set_text_fmt(ui_labelChannel, "Kanal: #00ff00 %i#",HalTWatch::getInstance()->wifi->channel());
    lv_label_set_text_fmt(ui_labelBaseStationMac, "MAC BSSID: #00ff00 %s#",HalTWatch::getInstance()->wifi->BSSIDstr().c_str());
    lv_label_set_text_fmt(ui_labelSsid, "SSID: #00ff00 %s#",HalTWatch::getInstance()->wifi->SSID().c_str());
    lv_label_set_text_fmt(ui_labelRssi, "RSSI: #00ff00 %i dbm#",HalTWatch::getInstance()->wifi->RSSI());
    lv_label_set_text_fmt(ui_labelFredwatch, "Hostname: #00ff00 %s#",HalTWatch::getInstance()->wifi->getHostname());
    lv_label_set_text_fmt(ui_labelMdns, "mDNS Name: #00ff00 %s.local#",HalTWatch::getInstance()->wifi->getHostname());
    lv_label_set_text_fmt(ui_labelMac, "MAC: #00ff00 %s#",HalTWatch::getInstance()->wifi->macAddress().c_str());
    lv_label_set_text_fmt(ui_labelIpv4, "IPv4: #00ff00 %s#",HalTWatch::getInstance()->wifi->localIP().toString().c_str());
    lv_label_set_text_fmt(ui_labelIpv6, "#ffffff IPv6:# %s#",HalTWatch::getInstance()->wifi->localIPv6().toString().c_str());
    lv_label_set_text_fmt(ui_labelSubnetmask, "Subnetmask: #00ff00 %s#",HalTWatch::getInstance()->wifi->subnetMask().toString().c_str());
    lv_label_set_text_fmt(ui_labelGateway, "Gateway: #00ff00 %s#",HalTWatch::getInstance()->wifi->gatewayIP().toString().c_str());
    lv_label_set_text_fmt(ui_labelDns1, "DNS1: #00ff00 %s#",HalTWatch::getInstance()->wifi->dnsIP(0).toString().c_str());
    lv_label_set_text_fmt(ui_labelDns2, "DNS2: #00ff00 %s#",HalTWatch::getInstance()->wifi->dnsIP(1).toString().c_str());

    //WIFI_APP_LOG("Wifi App: loop");
  } 
}

void WifiAppClass::stop(void)
{
  lv_obj_del(ui_wifiApp);
  WIFI_APP_LOG("Wifi App: stop"); 
}
