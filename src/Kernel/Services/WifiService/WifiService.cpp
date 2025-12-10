//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of WifiServiceClass
///
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: Sunday February 6nd 2022 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "WifiService.hpp"
#include <esp_wpa2.h>
#include <esp_wifi.h>
#include "HAL/HalTWatch.hpp"
#include "HelperLibraries/JsonLoader/JsonLoader.hpp"
#include "Kernel/Services/UptimeCounterService/UptimeCounterService.hpp"
#include "mdns.h"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::WifiServiceClass *Kernel::WifiServiceClass::_instance = 0;                                       // Instance to 0
uint32_t Kernel::WifiServiceClass::_statemachine = off;
uint32_t Kernel::WifiServiceClass::_activeWifiId = 0;
Kernel::WifiServiceClass::mdns Kernel::WifiServiceClass::_mDNS_Services[WIFI_SERVICE_MAX_MDNS_SERVICES];

//==============================================================================
// Constructor
//------------------------------------------------------------------------------
Kernel::WifiServiceClass::WifiServiceClass()
{
  registerService(Kernel::WifiServiceClass::loop,(char*)"Basic WIFI handler");
}


Kernel::WifiServiceClass::~WifiServiceClass()
{
  unregisterService();
  WIFI_SERVICE_LOG("WIFI Service: Unregistered");
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void Kernel::WifiServiceClass::begin(void)
{
  if(!loadJsonIntoMemory())
  {
    unregisterService();
    WIFI_SERVICE_LOG("WIFI Service: Failed to load config JSON, unregister service");
  }
  WIFI_SERVICE_LOG("WIFI Service: Begin");
}


bool Kernel::WifiServiceClass::loadJsonIntoMemory()
{
  JsonLoader jsonLoader;                                                                     // Json loader
  DynamicJsonDocument config(WIFI_JSON_SIZE);

  // Load JSON return false if error occured
  if(!jsonLoader.load(WIFI_JSON, config))
  {
    WIFI_SERVICE_LOG("WIFI Service: Could not load JSON with WIFIs into memory");
    return false;                        
  }

  // Save the first items in memory
  _wifiConfig.hostname = config["hostname"]|HAL_WATCH_DEFAULT_NAME;
  _wifiConfig.countryCode = config["countryCode"]|"";

  // Load default slot, normaly 0
  _wifiConfig.lastConnected = WIFI_SERVICE_DEFAULT_WIFI;

  // Create array to point to stored wifis
  JsonArray array = config["wifis"].as<JsonArray>();
  
  // Check if loaded array has to many props in them
  uint32_t wifisToLoad=array.size();
  if(array.size() > WIFI_MAX_WIFIS_LOADED)
  {
    wifisToLoad = WIFI_MAX_WIFIS_LOADED;
    WIFI_SERVICE_LOG("WIFI Service: Not all wifis stored in JSON could be loaded into memory. Maximum is: %u", WIFI_MAX_WIFIS_LOADED);
  }

  // Save loaded wifi count
  _wifiConfig.storedWifiCount = wifisToLoad;

  // Load wifi settings into memory
  for(uint32_t g=0;g<wifisToLoad;g++)
  {
    _wifiConfig.wifis[g].used = true;
    _wifiConfig.wifis[g].name = array[g]["name"]|"";
    _wifiConfig.wifis[g].password = array[g]["password"]|"";
    _wifiConfig.wifis[g].ipv6Enabled = array[g]["ipv6Enabled"]|false;
    _wifiConfig.wifis[g].enterprise = array[g]["enterprise"]|false;
    _wifiConfig.wifis[g].enterpriseId = array[g]["enterpriseId"]|"";
    _wifiConfig.wifis[g].enterpriseUser = array[g]["enterpriseUser"]|"";
    _wifiConfig.wifis[g].hidden = array[g]["hidden"]|false;
    _wifiConfig.wifis[g].ipv4.dhcp = array[g]["ipv4"]["dhcp"]|false;
    _wifiConfig.wifis[g].ipv4.ip = array[g]["ipv4"]["ip"]|"";
    _wifiConfig.wifis[g].ipv4.subnetmask = array[g]["ipv4"]["subnetmask"]|"";
    _wifiConfig.wifis[g].ipv4.gateway = array[g]["ipv4"]["gateway"]|"";
    _wifiConfig.wifis[g].ipv4.dns1 = array[g]["ipv4"]["dns1"]|"";
    _wifiConfig.wifis[g].ipv4.dns2 = array[g]["ipv4"]["dns2"]|"";
  }

  // After all dealocate memory
  jsonLoader.unload();

  WIFI_SERVICE_LOG("WIFI Service: Loaded JSON with %u WIFIs into memory", _wifiConfig.storedWifiCount);
  return true;
}


void Kernel::WifiServiceClass::loop(void)
{
  static uint64_t oldWaitingMs = 0;
  static uint32_t old_seconds_idle = 0;                                                                 // Old seconds idle need to be static
  static uint32_t oldMinutesIdle=0;
  static uint32_t oldSecondsReconnectScanWaiting = 0;                                                   // Old seconds for scan waiting
  static int32_t scanResult = 0;                                                                        // Scan result
  uint32_t wifiFound=0;

  DateTime timestamp = HalTWatch::getInstance()->currentRtcTimestamp;

  switch(_statemachine)
  {
    default:
    case off:
    break;

    case idle:
      if (timestamp.second() != old_seconds_idle)
      {
        //WIFI_SERVICE_LOG("WIFI Service: 1s tick");
        old_seconds_idle = timestamp.second();
      }

      if(!HalTWatch::getInstance()->wifi->isConnected())
      {
        _statemachine = connectWifi;
        break;
      }

      if((timestamp.minute() != oldMinutesIdle))
      {
        oldMinutesIdle = timestamp.minute();
        _instance->startMdns();
      }
    break;

    case connectWifi:
      Kernel::WifiServiceClass::getInstance()->connect();
      oldWaitingMs = Kernel::UptimeCounterServiceClass::getInstance()->getUptimeInMilliSeconds();
      _statemachine = waitingWifiConnect;
      WIFI_SERVICE_LOG("WIFI Service: Waiting till WIFI is connected");
    break;
    
    case waitingWifiConnect:
      if ((Kernel::UptimeCounterServiceClass::getInstance()->getUptimeInMilliSeconds() - oldWaitingMs) >= WIFI_SERVICE_CONNECT_TIMEOUT)
      { 
        _statemachine = reconnectToAnyWifi;
        break;
      }
      
      if(HalTWatch::getInstance()->wifi->isConnected())
        { _statemachine = updateConfig; }
    break;

    case reconnectToAnyWifi:
      WIFI_SERVICE_LOG("WIFI Service: Trigger scan of WIFI networks");

      // Must disconnect before and wait
      HalTWatch::getInstance()->wifi->disconnect();
      delay(100);

      // Beconing is at 100ms so 110ms should be fine
      scanResult = HalTWatch::getInstance()->wifi->scanNetworks(true, true, true, 110);
      _statemachine = reconnectScanWaiting;
      
      if(scanResult == WIFI_SCAN_FAILED)
      {
        // If scan fails, goto idle and try again in the next cycle
        WIFI_SERVICE_LOG("WIFI Service: Trigger scan failed");
        _statemachine = idle;
      }
    break;

    case reconnectScanWaiting:
      if (timestamp.second() != oldSecondsReconnectScanWaiting)
      {
        oldSecondsReconnectScanWaiting = timestamp.second();

        // If scan finished, go into next step
        scanResult = HalTWatch::getInstance()->wifi->scanComplete();
        if(scanResult>=0)
        {
          _statemachine = reconnectScanFinish;
        }
        WIFI_SERVICE_LOG("WIFI Service: Waiting for finish of WIFI scans");
      }
    break;

    case reconnectScanFinish:
      WIFI_SERVICE_LOG("WIFI Service: WIFI scan finished");
      
      if(Kernel::WifiServiceClass::getInstance()->compareWifiConfigWithScanResult(scanResult, &wifiFound))
      {
        if(Kernel::WifiServiceClass::getInstance()->connectFromConfig(wifiFound))
        {
          WIFI_SERVICE_LOG("WIFI Service: Found visible network \"%s\" in _wifiConfig and try to connect to",Kernel::WifiServiceClass::getInstance()->_wifiConfig.wifis[wifiFound].name.c_str());
          _statemachine = waitingWifiConnect;
          oldWaitingMs = Kernel::UptimeCounterServiceClass::getInstance()->getUptimeInMilliSeconds();
          break;
        }
      }

      WIFI_SERVICE_LOG("WIFI Service: No visible known network found, retry with an hidden one");
      _statemachine = reconnectTryHidden;
    break;

    case reconnectTryHidden:
      WIFI_SERVICE_LOG("WIFI Service: Try to connect to hidden WIFI");

      // Get next known hidden network from _wifiConfig
      if(Kernel::WifiServiceClass::getInstance()->returnNextHiddenWifi(&wifiFound,false))
      {
        if(Kernel::WifiServiceClass::getInstance()->connectFromConfig(wifiFound))
        {
          WIFI_SERVICE_LOG("WIFI Service: Found hidden network \"%s\" in _wifiConfig and try to connect to", Kernel::WifiServiceClass::getInstance()->_wifiConfig.wifis[wifiFound].name.c_str());
          _statemachine = waitingWifiConnect;
          oldWaitingMs = Kernel::UptimeCounterServiceClass::getInstance()->getUptimeInMilliSeconds();
          break;
        }
      }

      WIFI_SERVICE_LOG("WIFI Service: No known hidden network found goto idle");
      // No hidden wifi has been found in list, go back to idle
      _statemachine = idle;
    break;

    case updateConfig:
      Kernel::WifiServiceClass::getInstance()->_wifiConfig.lastConnected = _activeWifiId;              // Update last connected wifi with courrent value
      WIFI_SERVICE_LOG("WIFI Service: New lastConnected Wifi: %u", _activeWifiId);
      WIFI_SERVICE_LOG("WIFI Service: Hostname %s.local IP: %s", HalTWatch::getInstance()->wifi->getHostname(),HalTWatch::getInstance()->wifi->localIP().toString().c_str());
      
      _instance->startMdns();
      _statemachine = idle;
    break;
  }
}


bool Kernel::WifiServiceClass::returnNextHiddenWifi(uint32_t *foundWifi, bool resetCounter)
{
  static uint32_t lastTriedNetworkCounter = 0;

  if(resetCounter){lastTriedNetworkCounter=0;}                                              // If counter should be reseted do this

  // Check if there are any wifis stored to compare to
  if (_wifiConfig.storedWifiCount == 0)                                                      // If no wifi available, return from function
  {
    WIFI_SERVICE_LOG("WIFI Service: No wifis found in _wifiConfig. Could not get the next hidden WIFI");
    *foundWifi = 0;
    return false;
  }

  // Go through stored wifis and return first found hidden wifi
  for(uint32_t wifi=lastTriedNetworkCounter; wifi<_wifiConfig.storedWifiCount; wifi++)
  {
    if(_wifiConfig.wifis[wifi].hidden)
    {
      // Copy wifi in active wifi
      *foundWifi = wifi;

      // Save last tried network position + 1 to start with the next
      lastTriedNetworkCounter = wifi+1;
      return true;
    }
  }    

  // No network found, reset try counter
  lastTriedNetworkCounter = 0;
  foundWifi = 0;
  return false;
}


bool Kernel::WifiServiceClass::compareWifiConfigWithScanResult(uint32_t scanResultCount, uint32_t *foundWifi)
{
  if (_wifiConfig.storedWifiCount == 0 || scanResultCount == 0)
  {
    WIFI_SERVICE_LOG("WIFI Service: No WIFIs stored in _wifiConfig, or scanresult is 0. Could not compare anything");
    return false;
  }

  // Go through arrays and find match, scan result starts at 1
  for (uint32_t result = 0; result < scanResultCount; ++result) 
  {
    WIFI_SERVICE_LOG("WIFI Service: Try find match for scanned network \"%s\" in _wifiConfig",
                                                                            HalTWatch::getInstance()->wifi->SSID(result).c_str());
    for(uint32_t wifiId=0; wifiId < _wifiConfig.storedWifiCount; wifiId++)
    {
      //WIFI_SERVICE_LOG("WIFI Service:    Try \"%s\" from _wifiConfig",_wifiConfig.wifis[wifi].name);

      if(HalTWatch::getInstance()->wifi->SSID(result) == _wifiConfig.wifis[wifiId].name)
      {
        *foundWifi = wifiId;
        return true;
      }
    }    
  }

  *foundWifi = 0;
  return false;
}


int32_t Kernel::WifiServiceClass::addMdnsService(const char *name, const char *protocol, uint16_t port, const char *keyDescriptor, const char *valueDescriptor)
{
  uint32_t return_value=-1;                                                                             // Return value
  for(uint32_t g=0; g < WIFI_SERVICE_MAX_MDNS_SERVICES; g++)                                                // Loop and find new place to store service
  {
    if(!_mDNS_Services[g].in_use)                                                                        // Check for free entry spot
    {
      _mDNS_Services[g].in_use = true;
      strncpy(&_mDNS_Services[g].name[0],name,sizeof(_mDNS_Services[g].name)-1);                          // -1 is neccessary to prevent overflow
      strncpy(&_mDNS_Services[g].protocol[0],protocol,sizeof(_mDNS_Services[g].protocol)-1);              // -1 is neccessary to prevent overflow
      strncpy(&_mDNS_Services[g].keyDescriptor[0],keyDescriptor,sizeof(_mDNS_Services[g].keyDescriptor)-1);              // -1 is neccessary to prevent overflow
      strncpy(&_mDNS_Services[g].valueDescriptor[0],valueDescriptor,sizeof(_mDNS_Services[g].valueDescriptor)-1);              // -1 is neccessary to prevent overflow
      _mDNS_Services[g].port = port;
      return_value = g;
      WIFI_SERVICE_LOG("WIFI Service: Register mDNS service _%s._%s on port %u",name,protocol,port);
      break;
    }
  }
  return return_value;                                                                                  // return -1 if error, >-1 == position in table
}


void Kernel::WifiServiceClass::deleteMdnsService(uint32_t position)
{
  if(position < WIFI_SERVICE_MAX_MDNS_SERVICES)                                                         // Protect other memory
  {
    memset(&_mDNS_Services[position],0,sizeof(_mDNS_Services[position]));                                 // memset size of entry to 0
  }
}


void Kernel::WifiServiceClass::connect(void)
{
  connectFromConfig(-1);                                                               // try to connect to _wifiConfig.lastConnected wifi
  WIFI_SERVICE_LOG("WIFI Service: Try to reconnect to last connected WIFI");
}


bool Kernel::WifiServiceClass::connectFromConfig(int32_t wifiId)
{
  bool result = false;
  
  if(_wifiConfig.storedWifiCount == 0 || wifiId > (int32_t)_wifiConfig.storedWifiCount)                                     // If nothing to connect return false
  {
    WIFI_SERVICE_LOG("WIFI Service: No wifi stored, or wifiId out of range");
    return false;
  }

  // If wifiId -1 use the last connected one, else use the one of _wifiConfig
  _activeWifiId = (wifiId==-1)?_wifiConfig.lastConnected:wifiId;
  
  esp_wifi_set_country_code(_wifiConfig.countryCode.c_str(),true);                                      // Set country code, 802.11d true

  HalTWatch::getInstance()->wifi->persistent(false);                                                       // Store config in RAM    
  HalTWatch::getInstance()->wifi->setAutoReconnect(false);                                                 // Auto reconnect to false

  WIFI_SERVICE_LOG("WIFI Service: WIFI using connection from slot \"%u\"", _activeWifiId);

  if(!_wifiConfig.wifis[_activeWifiId].ipv4.dhcp)                                                        // If DHCP should not be used, set static config
  {
    IPAddress ip;
    IPAddress subnetmask;
    IPAddress gateway;
    IPAddress dns1;
    IPAddress dns2;

    // Important to load the ips from string, because IPAddress() has no operater to pass IPAddress("192.168.178.3")
    ip.fromString(_wifiConfig.wifis[_activeWifiId].ipv4.ip);
    subnetmask.fromString(_wifiConfig.wifis[_activeWifiId].ipv4.subnetmask.c_str());
    gateway.fromString(_wifiConfig.wifis[_activeWifiId].ipv4.gateway.c_str());
    dns1.fromString(_wifiConfig.wifis[_activeWifiId].ipv4.dns1.c_str());
    dns2.fromString(_wifiConfig.wifis[_activeWifiId].ipv4.dns2.c_str());

    WIFI_SERVICE_LOG("WIFI Service: WIFI Using static settings\nIP: %s\nSubnetmask: %s\nGateway: %s\nDNS1: %s\nDNS2: %s",
    ip.toString().c_str(),subnetmask.toString().c_str(),gateway.toString().c_str(),dns1.toString().c_str(),dns2.toString().c_str());

    result = HalTWatch::getInstance()->wifi->config(ip,gateway,subnetmask,dns1,dns2);
  }
  else
  {
    WIFI_SERVICE_LOG("WIFI Service: WIFI using DHCP");
    result = HalTWatch::getInstance()->wifi->config(IPADDR_ANY,IPADDR_ANY,IPADDR_ANY,IPADDR_ANY,IPADDR_ANY);                  // Used to enable setHostname
  }

  WIFI_SERVICE_LOG("WIFI Service: Setting hostname to \"%s\"", _wifiConfig.hostname.c_str());
  result = HalTWatch::getInstance()->wifi->setHostname(_wifiConfig.hostname.c_str());                            // Set hostname must be called before begin()

  WIFI_SERVICE_LOG("WIFI Service: Clearing WPA Enterprise Certs");
  // Reset all values
  esp_wifi_sta_wpa2_ent_clear_ca_cert();
  esp_wifi_sta_wpa2_ent_clear_cert_key();
  esp_wifi_sta_wpa2_ent_clear_username();
  esp_wifi_sta_wpa2_ent_clear_identity();
  esp_wifi_sta_wpa2_ent_clear_password();
  esp_wifi_sta_wpa2_ent_clear_new_password();
  esp_wifi_sta_wpa2_ent_disable();

  // Sort by signal
  HalTWatch::getInstance()->wifi->setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  // Fast scan, stop if SSID has been found
  HalTWatch::getInstance()->wifi->setScanMethod(WIFI_FAST_SCAN);

  if(_wifiConfig.wifis[_activeWifiId].enterprise == false)                                                        // If not WPA2 Enterprise is used
  {
      if(HalTWatch::getInstance()->wifi->begin(_wifiConfig.wifis[_activeWifiId].name.c_str(),_wifiConfig.wifis[_activeWifiId].password.c_str())==WL_CONNECT_FAILED)
      {
        result = false;    // Try to connect to the wifi
      }
      WIFI_SERVICE_LOG("WIFI Service: Try to connect to wifi \"%s\"", _wifiConfig.wifis[_activeWifiId].name.c_str());
  }
  else
  {
    WIFI_SERVICE_LOG("WIFI Service: Try to connect to WPA Enterprise");
    
    esp_wifi_sta_wpa2_ent_set_identity((uint8_t *)_wifiConfig.wifis[_activeWifiId].enterpriseId.c_str(), strlen(_wifiConfig.wifis[_activeWifiId].enterpriseId.c_str()));
    esp_wifi_sta_wpa2_ent_set_username((uint8_t *)_wifiConfig.wifis[_activeWifiId].enterpriseUser.c_str(), strlen(_wifiConfig.wifis[_activeWifiId].enterpriseUser.c_str()));
    esp_wifi_sta_wpa2_ent_set_password((uint8_t *)_wifiConfig.wifis[_activeWifiId].password.c_str(), strlen(_wifiConfig.wifis[_activeWifiId].password.c_str()));

    if(esp_wifi_sta_wpa2_ent_enable() != ESP_OK)
    {
        WIFI_SERVICE_LOG("WIFI Service: WIFI Failed to enable WPA2");
        result = false;                                                               // return with error, wpa could not be initialized
    }

    if(HalTWatch::getInstance()->wifi->begin(_wifiConfig.wifis[_activeWifiId].name.c_str())==WL_CONNECT_FAILED)
    {
      result = false;
    }

    WIFI_SERVICE_LOG("WIFI Service: Try to connect to enterprise wifi \"%s\"", _wifiConfig.wifis[_activeWifiId].name.c_str());
  }

  if(_wifiConfig.wifis[_activeWifiId].ipv6Enabled)                                                       // If IPv6 should also be used, use it
  {
    bool ipV6Enabled = HalTWatch::getInstance()->wifi->enableIpV6();
    WIFI_SERVICE_LOG("WIFI Service: WIFI enable IPv6 successful: %s", ipV6Enabled ? "true":"false");
  }

  // Get current tx power and print it
  int8_t currentTxpower = 0;
  esp_wifi_get_max_tx_power(&currentTxpower);
  WIFI_SERVICE_LOG("WIFI Service: Current tx power %2.2f dbm", currentTxpower*0.25);

  return result;
}


void Kernel::WifiServiceClass::startMdns(void)
{
  HalTWatch::getInstance()->mdns->end();

  if(!HalTWatch::getInstance()->mdns->begin(HalTWatch::getInstance()->wifi->getHostname()))
  { 
    WIFI_SERVICE_LOG("WIFI Service: Enabling mDNS failed");
    return;
  }

  WIFI_SERVICE_LOG("WIFI Service: Enabling mDNS successful");
  HalTWatch::getInstance()->mdns->setInstanceName("FredWATCH by Fredsoft");

  for(uint32_t g=0;g<WIFI_SERVICE_MAX_MDNS_SERVICES;g++)                                           // Add each service, when WIFI reconnects
  {
    if(!_mDNS_Services[g].in_use)
      { continue; }
    
    HalTWatch::getInstance()->mdns->addService(_mDNS_Services[g].name, _mDNS_Services[g].protocol, _mDNS_Services[g].port); // Add service to MDNS responder
    HalTWatch::getInstance()->mdns->addServiceTxt(_mDNS_Services[g].name, _mDNS_Services[g].protocol, _mDNS_Services[g].keyDescriptor, _mDNS_Services[g].valueDescriptor);
    WIFI_SERVICE_LOG("WIFI Service: Adding to ESP MDNS service _%s._%s on port %u", _mDNS_Services[g].name, _mDNS_Services[g].protocol, _mDNS_Services[g].port);
  }
}


bool Kernel::WifiServiceClass::setMode(wifi_mode_t mode)
{
  bool result = false;
  
  switch (mode)
  {
    case WIFI_MODE_STA:
      result = HalTWatch::getInstance()->wifi->mode(WIFI_MODE_STA);                                      // Go into station mode     
      _statemachine = connectWifi;                                                                       // _statemachine in loop() will try to connect
    break;
    
    case WIFI_MODE_NULL:
      HalTWatch::getInstance()->mdns->end();                                                             // End mDNS before going to sleep

      // Sometimes disabling fails
      result = HalTWatch::getInstance()->wifi->mode(WIFI_MODE_NULL);                                     // Turn Wifi off
      // If failed retry disabling after some time
      if(!result)
      {
        delay(100);
        result = HalTWatch::getInstance()->wifi->mode(WIFI_MODE_NULL);                                   // Turn Wifi off
        WIFI_SERVICE_LOG("WIFI Service: Failed to prior disabling wifi, but now was %s",result?"true":"false");
      }

      _statemachine = off;                                                                               // _statemachine in loop() is still running, but in off mode
    break;

    default:
    break;
  }

  WIFI_SERVICE_LOG("WIFI Service: Set mode to %u was %s", mode, result?"true":"false");
  return result;
}