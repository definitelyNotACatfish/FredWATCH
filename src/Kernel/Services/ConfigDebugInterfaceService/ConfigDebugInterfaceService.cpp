// $Author: FKSN $
// $Change: $
// $DateTime: 01.10.2022 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "ConfigDebugInterfaceService.hpp"
#include "HAL/HalTWatch.hpp"
#include "Kernel/Kernel.hpp"
#include "Kernel/PowerManager/PowerManager.hpp"
#include "Kernel/ScreenRendering/ScreenRendering.h"
#include "Kernel/Services/WifiService/WifiService.hpp"
#include "Kernel/Services/CycleTimeMonitorService/CycleTimeMonitorService.hpp"
#include "Kernel/Services/TimeSyncService/TimeSyncService.hpp"
#include "Kernel/Services/StepCounterService/StepCounterService.hpp"
#include "Kernel/Services/GuiService/WallpaperLoader/WallpaperLoader.hpp"
#include "HAL/driver/LVGL/LvglInit.h"
#include "Kernel/appHandler/appHandler.hpp"
#include "Kernel/Services/Servicehandler.hpp"
#include "Kernel/Services/GpsSatelliteUpdaterService/GpsSatelliteUpdaterService.hpp"
#include "Kernel/Services/UptimeCounterService/UptimeCounterService.hpp"
#include "Kernel/Services/VersionInfoService/VersionInfoService.hpp"
#include "Kernel/Services/SystemNotificationService/SystemNotificationService.hpp"
#include "HelperLibraries/SsdpClientAsync/SsdpClientAsync.hpp"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::ConfigDebugInterfaceService *Kernel::ConfigDebugInterfaceService::_instance = 0;         // Instance to 0


//==============================================================================
// Constructor
//------------------------------------------------------------------------------
Kernel::ConfigDebugInterfaceService::ConfigDebugInterfaceService()
{
  registerService(Kernel::ConfigDebugInterfaceService::loop,(char*)"Config Debug Interface Service");
}


Kernel::ConfigDebugInterfaceService::~ConfigDebugInterfaceService()
{
  unregisterService();
  CONFIG_DEBUG_INTERFACE_LOG("Config Debug Interface Service: Unregistered");
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void Kernel::ConfigDebugInterfaceService::begin(void)
{
  clearRxSerialBuffer();
  clearRxTcpBuffer();

  _responseMemoryPointer = (char*)ps_malloc(CONFIG_DEBUG_INTERFACE_RESPONSE_BUFFER_SIZE);

  _tcpClient = WiFiClient();

  _sendDisconnectMessageOnceTrigger = true;

  _tcpSocket = WiFiServer(CONFIG_DEBUG_INTERFACE_TCP_PORT,1);
  _tcpSocket.begin();
  _tcpSocket.setNoDelay(true);

  Kernel::WifiServiceClass::getInstance()->addMdnsService("debug","tcp",CONFIG_DEBUG_INTERFACE_TCP_PORT,"Info","TCP debug interface, command mirror of serial");    // Add ftp to mDNS
  CONFIG_DEBUG_INTERFACE_LOG("Config Debug Interface Service: TCP socket is ready, port %u", CONFIG_DEBUG_INTERFACE_TCP_PORT);
  CONFIG_DEBUG_INTERFACE_LOG("Config Debug Interface Service: Allways send ""\\n"" at the end of an message");

  CONFIG_DEBUG_INTERFACE_LOG("Config Debug Interface Service: Serial is ready");
  CONFIG_DEBUG_INTERFACE_LOG("Config Debug Interface Service: Allways send ""\\n"" at the end of an message");
  CONFIG_DEBUG_INTERFACE_LOG("Config Debug Interface Service: Begin completed");
}


void Kernel::ConfigDebugInterfaceService::clearRxSerialBuffer()
{
 memset(&_rxBufferSerial[0],0,sizeof(_rxBufferSerial));                                   // Memset buffer
 _rxBufferSerialIndex = 0;                                                                // Clear buffer index counter
}


void Kernel::ConfigDebugInterfaceService::clearRxTcpBuffer()
{
 memset(&_rxBufferTcp[0],0,sizeof(_rxBufferTcp));                                         // Memset buffer
 _rxBufferTcpIndex = 0;                                                                   // Clear buffer index counter
}


void Kernel::ConfigDebugInterfaceService::loop(void)
{
  _instance->handleSerialRequestIfAvailable();

  _instance->handleTcpRequestIfAvailable();
}


void Kernel::ConfigDebugInterfaceService::handleSerialRequestIfAvailable(void)
{
  if(HalTWatch::getInstance()->serialHal->available() > 0)
  {
    _rxBufferSerial[_rxBufferSerialIndex] = HalTWatch::getInstance()->serialHal->read();       // Save byte in buffer

    if(_rxBufferSerial[_rxBufferSerialIndex] == '\n')                                          // If new line, execute command
    {
      _rxBufferSerial[_rxBufferSerialIndex] = 0;                                                // Exchange \n with 0 to terminate string here
      memset(_responseMemoryPointer,0,CONFIG_DEBUG_INTERFACE_RESPONSE_BUFFER_SIZE);             // Clear result buffer before
      exceuteCommand(_rxBufferSerial,_responseMemoryPointer, CONFIG_DEBUG_INTERFACE_RESPONSE_BUFFER_SIZE-1); // Return printed command in result buffer
      HalTWatch::getInstance()->serialHal->print(_responseMemoryPointer);                       // Print result buffer
      HalTWatch::getInstance()->serialHal->flush();                                             // Flush at the end
      clearRxSerialBuffer();
    }
    else
    {
      _rxBufferSerialIndex++;                                                                    // Increment index afterwards
      if(_rxBufferSerialIndex >= CONFIG_DEBUG_INTERFACE_RX_BUFFER_SIZE)                          // If greater than maximum clear buffer, prevent overflow
      {
        clearRxSerialBuffer();                                                                   // Clear buffer
      }
    }
  }

}


void Kernel::ConfigDebugInterfaceService::handleTcpRequestIfAvailable(void)
{
  // If a tcp socket detects a client, stop old tcp client and handle the new client over
  if (_tcpSocket.hasClient())
  {
	  _tcpClient.stop();
	  _tcpClient = _tcpSocket.available();
    CONFIG_DEBUG_INTERFACE_LOG("Config Debug Interface Service: Client %s connected to tcp socket",_tcpClient.remoteIP().toString().c_str());    
  }

  if(!_tcpClient.connected())
  {
    // Send dissconnect message once
    if(_sendDisconnectMessageOnceTrigger)
    {
      _sendDisconnectMessageOnceTrigger = false;
      clearRxTcpBuffer();                              // If client disconnects, clear read buffer
      CONFIG_DEBUG_INTERFACE_LOG("Config Debug Interface Service: Client disconnected");
    }
    return;
  }

  _sendDisconnectMessageOnceTrigger = true;                                                                   // reset disconnect trigger flag, if client has connected
  if(_tcpClient.available() > 0)
  {
    _rxBufferTcp[_rxBufferTcpIndex] = _tcpClient.read();                                       // Save byte in buffer

    if(_rxBufferTcp[_rxBufferTcpIndex] == '\n')                                                // If new line, execute command
    {
      _rxBufferTcp[_rxBufferTcpIndex] = 0;                                                     // Exchange \n with 0 to terminate string here
      memset(_responseMemoryPointer,0,CONFIG_DEBUG_INTERFACE_RESPONSE_BUFFER_SIZE);            // Clear result buffer before    
      exceuteCommand(_rxBufferTcp,_responseMemoryPointer, CONFIG_DEBUG_INTERFACE_RESPONSE_BUFFER_SIZE-1);   // Return printed command in result buffer
      _tcpClient.print(_responseMemoryPointer);                                                // Print result buffer
      clearRxTcpBuffer();
    }
    else
    {
      _rxBufferTcpIndex++;                                                                     // Increment index afterwards
      if(_rxBufferTcpIndex >= CONFIG_DEBUG_INTERFACE_RX_BUFFER_SIZE)                           // If greater than maximum clear buffer, prevent overflow
      {
        clearRxTcpBuffer();                                                                    // Clear buffer
      }
    }
  }
}


void Kernel::ConfigDebugInterfaceService::exceuteCommand(char *request, char *response, uint32_t sizeOfResponse)
{
  uint32_t byteCounterResponse=0;                                                                         // Counts the bytes of inside the response array

  memset(_currentCommand, 0, sizeof(_currentCommand));                                                    // clear command list
  memset(_currentParameter, 0, sizeof(_currentParameter));                                                // clear parameter list
 
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "\n\nReceived Serial command: %s\n\n",request); // Mirror command output

  sscanf(request,"%s %s",_currentCommand, _currentParameter);
  CONFIG_DEBUG_INTERFACE_LOG("Config Debug Interface Service: Command: %s", _currentCommand); 

  char *para = strstr(request," ");                                                                       // Find start of parameter
  if (para != 0 && (strlen(para)>1))                                                                      // parameters found and at lest " 1"
  {
    strcpy(_currentParameter,++para);                                                                     // Copy parameter in a seperate variable
    CONFIG_DEBUG_INTERFACE_LOG("Config Debug Interface Service: Parameter: %s", _currentParameter); 
  }

  // Use of strcmp is safe, string sanaty is managed above
  if(!strcmp(_currentCommand,"dateTime"))                 // Check for "dateTime"
    { handleDateTimeCommand(response, byteCounterResponse, sizeOfResponse, _currentParameter); }
  else if(!strcmp(_currentCommand,"utcDateTime"))         // Check for "utcDateTime [1-31].[1-12].[2000-2099] [0-23]:[0-59]:[0-59]"
    { handleUtcDateTimeCommand(response, byteCounterResponse, sizeOfResponse, _currentParameter); }
  else if (!strcmp(_currentCommand,"info"))               // Info over system
    { handleInfoCommand(response, byteCounterResponse, sizeOfResponse, _currentParameter); }
  else if (!strcmp(_currentCommand,"wifi"))               // wifi
    { handleWifiCommand(response, byteCounterResponse, sizeOfResponse, _currentParameter); }
  else if (!strcmp(_currentCommand,"cycleTimeMonitor"))   // cycleTimeMonitor [1-0xffffffff] seconds
    { handleCycleTimeMonitorCommand(response, byteCounterResponse, sizeOfResponse, _currentParameter); }
  else if (!strcmp(_currentCommand,"wallpaper"))          // wallpaper file.bin / file.png
    { handleWallpaperCommand(response, byteCounterResponse, sizeOfResponse, _currentParameter); }
  else if (!strcmp(_currentCommand,"screenshot"))         // screenshot file.png
    { handleTakeScreenshotCommand(response, byteCounterResponse, sizeOfResponse, _currentParameter); }
  else if (!strcmp(_currentCommand,"shutdown"))           // shutdown
    { Kernel::getInstance()->shutdown(); }
  else if (!strcmp(_currentCommand,"reboot"))             // reboot
    { Kernel::getInstance()->restart(); }
  else if (!strcmp(_currentCommand,"baud"))               // baud
  {
    byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Current baud is: %u\n", 
        HalTWatch::getInstance()->serialHal->baudRate());
  }
  else if (!strcmp(_currentCommand,"triggerTimeSync"))    // triggerTimeSync
  {
    Kernel::TimeSyncServiceClass::getInstance()->triggerTimeSync();                                                           // Trigger sync
    byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Manually triggering the TimeSync");
  }
  else if (!strcmp(_currentCommand,"enableCharging"))     // enableCharging 1
  {
    handleEnableChargingCommand(response, byteCounterResponse, sizeOfResponse, _currentParameter);
  }
  else if (!strcmp(_currentCommand,"setCpuFreq"))         // setCpuFreq 80
  {
    handleSetCpuFreqCommand(response, byteCounterResponse, sizeOfResponse, _currentParameter);
  }
  else if (!strcmp(_currentCommand,"apps"))               // apps
    { handleAppsCommand(response, byteCounterResponse, sizeOfResponse, _currentParameter); }
  else if (!strcmp(_currentCommand,"services"))           // services
    { handleServicesCommand(response, byteCounterResponse, sizeOfResponse, _currentParameter); }
  else if (!strcmp(_currentCommand,"triggerGpsUpdate"))   // triggerGpsUpdate
  {
    Kernel::GpsSatelliteUpdaterServiceClass::getInstance()->triggerUpdate();
  }
  else if (!strcmp(_currentCommand,"stepcounter"))        // stepcounter [1-0xffffffff]
    { handleStepcounterCommand(response, byteCounterResponse, sizeOfResponse, _currentParameter); }
  else if (!strcmp(_currentCommand,"uptime"))             // uptime
  {
    byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "System uptime: %s\n",
      Kernel::UptimeCounterServiceClass::getInstance()->getUptimeAsString().c_str());
  }
  else if (!strcmp(_currentCommand,"vibrate"))            // vibrate [0-123]
    { handleVibrateCommand(response, byteCounterResponse, sizeOfResponse, _currentParameter); }
  else if (!strcmp(_currentCommand,"notification"))       // notification [test notification]
    { handleNotificationCommand(response, byteCounterResponse, sizeOfResponse, _currentParameter); } 
  else if (!strcmp(_currentCommand,"ssdp"))               // ssdp [0-0xffffffff]
    { handleSsdpCommand(response, byteCounterResponse, sizeOfResponse, _currentParameter); }
  else if (!strcmp(_currentCommand,"powerManager"))       // powerManager wifi on
    { handlePowerManagerCommand(response, byteCounterResponse, sizeOfResponse, _currentParameter); }
  else if (!strcmp(_currentCommand,"assert"))             // assert
    { handleAssertCommand(response, byteCounterResponse, sizeOfResponse, _currentParameter); } 
  else                                            // dislpay help
    { printHelp(response, byteCounterResponse, sizeOfResponse); }

  // Print some empty lines
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "\n\n");
}


void Kernel::ConfigDebugInterfaceService::handleDateTimeCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter)
{
  const char *days[]={"Su","Mo","Tu","We","Th","Fr","Sa"};

  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "%s, %02u.%02u.%04u %02u:%02u:%02u\n",
  days[HalTWatch::getInstance()->currentRtcTimestamp.dayOfTheWeek()],
  HalTWatch::getInstance()->currentRtcTimestamp.day(),HalTWatch::getInstance()->currentRtcTimestamp.month(),HalTWatch::getInstance()->currentRtcTimestamp.year(),
  HalTWatch::getInstance()->currentRtcTimestamp.hour(),HalTWatch::getInstance()->currentRtcTimestamp.minute(),HalTWatch::getInstance()->currentRtcTimestamp.second());  
}


void Kernel::ConfigDebugInterfaceService::handleUtcDateTimeCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter)
{
  uint32_t d,m,y,hh,mm,ss;
  int32_t res = sscanf(parameter, "%u.%u.%u %u:%u:%u", &d, &m, &y, &hh, &mm, &ss);            // Scan all parameters, return sucessfully found

  if(d > 31 || d < 1){res = 0;}                                                               // Sanity check for all values
  if(m > 12 || m < 1){res = 0;}
  if(y > 2099 || y < 2000){res = 0;}
  if(hh > 23){res = 0;}
  if(mm > 59){res = 0;}
  if(ss > 59){res = 0;}                                                                       //

  if(res == 6)                                                                                // If all values found
  {
    DateTime dt_new(y,m,d,hh,mm,ss);
    Kernel::TimeSyncServiceClass::getInstance()->adjustRtcFromUtcToLocal(dt_new);
    HalTWatch::getInstance()->adjustRtc(dt_new);                                                     // Update clock
    byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Entered parameter correct. New date set\n");
    return;
  }
  
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Entered parameter not complete\n");
}


void Kernel::ConfigDebugInterfaceService::handleInfoCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter)
{
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Firmware Version: %s\n", Kernel::VersionInfoServiceClass::getInstance()->firmwareVersion.c_str());
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Hardware Version: %s\n", Kernel::VersionInfoServiceClass::getInstance()->hardwareVersion.c_str());
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "%s", Kernel::VersionInfoServiceClass::getInstance()->hardwareInformation.c_str());
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "%s", Kernel::VersionInfoServiceClass::getInstance()->libraryVersions.c_str());
}


void Kernel::ConfigDebugInterfaceService::handleWifiCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter)
{
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Connected: %s\n",HalTWatch::getInstance()->wifi->isConnected()?"true":"false");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Tx power: %2.1f dBm\n",HalTWatch::getInstance()->wifi->getTxPower()/4.0);
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Channel: %i\n",HalTWatch::getInstance()->wifi->channel());
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "BSSID MAC: %s\n",HalTWatch::getInstance()->wifi->BSSIDstr().c_str());
  
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "SSID: %s\n",HalTWatch::getInstance()->wifi->SSID().c_str());
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "RSSI: %i dbm\n",HalTWatch::getInstance()->wifi->RSSI());
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Hostname: %s\n",HalTWatch::getInstance()->wifi->getHostname());
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "mDNS: %s.local\n",HalTWatch::getInstance()->wifi->getHostname());

  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "MAC: %s\n",HalTWatch::getInstance()->wifi->macAddress().c_str());
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "IPv4: %s\n",HalTWatch::getInstance()->wifi->localIP().toString().c_str());
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "IPv6: %s\n",HalTWatch::getInstance()->wifi->localIPv6().toString().c_str());
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Subnetmask: %s\n",HalTWatch::getInstance()->wifi->subnetMask().toString().c_str());
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Gateway: %s\n",HalTWatch::getInstance()->wifi->gatewayIP().toString().c_str());
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "DNS1: %s\n",HalTWatch::getInstance()->wifi->dnsIP(0).toString().c_str());
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "DNS2: %s\n",HalTWatch::getInstance()->wifi->dnsIP(1).toString().c_str());
}


void Kernel::ConfigDebugInterfaceService::handleCycleTimeMonitorCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter)
{
  uint32_t cycletime;
  int32_t res = sscanf(parameter,"%u",&cycletime);                                            // Scan all parameters, return sucessfully found

  if(cycletime == 0 || cycletime > 0xffffffff)
    { return; }

  if(res == 1)
  {
    Kernel::CycleTimeMonitorServiceClass::getInstance()->SetCycleMonitorTimeInSeconds(cycletime);    // Set new cycletime
    byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Entered parameter correct. New cylce time is: %u s\n", cycletime);
    return;
  }
  
  cylceStatisticsStruct cycleStatisticsTmp = Kernel::CycleTimeMonitorServiceClass::getInstance()->getLastCycleStatistics();                                    // Get latest cycle time monitor stats
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Monitor time: %u s\nAverage: %2.2f ms\nMin: %u ms\nMax: %u ms\nloopCounter per second: %u",
  cycleStatisticsTmp.monitorTimeInSeconds,
  cycleStatisticsTmp.cycleAverageInMs,
  cycleStatisticsTmp.lastCycleInMsMin,
  cycleStatisticsTmp.lastCycleInMsMax,
  cycleStatisticsTmp.loopCounter/cycleStatisticsTmp.monitorTimeInSeconds);
}


void Kernel::ConfigDebugInterfaceService::handleWallpaperCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter)
{
  char filename[13];
  memset(filename,0,sizeof(filename));                                                                          // Clear buffer
  int16_t res = sscanf(parameter,"%s", filename);                                                               // Scan all parameters, return sucessfully found
  
  if(res == 1)                                                                                                  // If filename handled, try to load it
  {
    if(strstr(filename,".") == 0)                                                                               // if not a file, reset result
    {
      byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Entered parameter not a file\n");
      return;
    }
    
    String pathToFile(GUI_SERVICE_WALLPAPER_PATH);                                                              // Set basepath
    pathToFile.concat("/");
    pathToFile.concat(filename);                                                                                // Add filename to it
    byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Entered parameter is a file, try setting wallpaper to \"%s\"\n", filename);
    byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Changing wallpaper %s\n", Kernel::GuiServiceClass::WallpaperLoaderClass::getInstance()->load(pathToFile.c_str())?"successful":"failed");
    return;
  }

  // By default list wallpapers
  File32 tmpFile, directory = HalTWatch::getInstance()->sdCard.open(GUI_SERVICE_WALLPAPER_PATH, FILE_READ);                                  // Open path

  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Files in \"%s\"\n", GUI_SERVICE_WALLPAPER_PATH);
  directory.rewindDirectory();
  
  do
  {
    tmpFile = directory.openNextFile();
    if(tmpFile.isFile())
    {
      char fileName[255] = {0};
      tmpFile.getName(fileName, sizeof(filename)-1);
      if(strcmp(fileName,"")==0)
        { continue;}
      byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "\"%s\"\n", fileName);
    }
  }while(tmpFile);
}


void Kernel::ConfigDebugInterfaceService::handleTakeScreenshotCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter)
{
  char filename[13];
  memset(filename,0,sizeof(filename));                                                                          // Clear buffer
  int16_t res = sscanf(parameter,"%s", filename);                                                               // Scan all parameters, return sucessfully found

  if(!((strstr(filename,".png") != nullptr) || (strstr(filename,".PNG") != nullptr)))
  { 
    byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Entered parameter not a PNG file\n");
    return;
  }

  if(res == 1)                                                                                                  // If filename handled, try to load it
  {
    if(Kernel::ScreenRendering::getInstance()->takeScreenshot(filename))
    {
      byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Screenshot taken \"%s\"\n", filename);
      return;
    }
    byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Could not take screenshot \"%s\"\n", filename);
  }
}


void Kernel::ConfigDebugInterfaceService::handleEnableChargingCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter)
{
  uint32_t enable=0;
  int32_t res = sscanf(parameter, "%u", &enable);                                                                   // Scan all parameters, return sucessfully found

  // If enable greater 1 set result to 0
  if(enable > 1 || res == 0)
  { 
    byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Is chargeing enabled %s\n",HalTWatch::getInstance()->power.isChargeingEnable()?"true":"false");
    return;
  }

  HalTWatch::getInstance()->power.enableChargeing(enable==1?true:false);
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Set charging to %s\n",enable==1?"true":"false");
}


void Kernel::ConfigDebugInterfaceService::handleSetCpuFreqCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter)
{
  uint32_t frequency=0;
  int16_t res = sscanf(parameter, "%u", &frequency);

  // Frequency has to be at leas 80 and max 240MHz
  if(frequency>240 || frequency<80)
    { return; }

  if(res != 1)
    { byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Actual CPU frequncy is %u\n",getCpuFrequencyMhz()); }
  
  setCpuFrequencyMhz(frequency);
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Set CPU frequency to %u\n",frequency);
}


void Kernel::ConfigDebugInterfaceService::handleAppsCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter)
{
  uint32_t appCount = Kernel::AppHandlerClass::getInstance()->getAppListCount();
  const Kernel::AppHandlerClass::appListStruct *apps = Kernel::AppHandlerClass::getInstance()->getAppList();

  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "List of installed apps:\n");
  // Print all installed apps
  for(uint32_t g=0;g<appCount;g++)
  {
    if(apps[g].isUsed)
    {
      byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Apphandler: id: %u, \"%s\"\n", g, apps[g].description);
    }
  }
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "-------------End------------\n");
}


void Kernel::ConfigDebugInterfaceService::handleServicesCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter)
{
  uint32_t serviceCount = Kernel::ServicehandlerClass::getInstance()->getServiceListCount();
  const Kernel::ServicehandlerClass::serviceListStruct *services = Kernel::ServicehandlerClass::getInstance()->getServiceList();

  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "List of registered services:\n");
  // Print all registered services
  for(uint32_t g=0;g<serviceCount;g++)
  {
    if(services[g].isUsed)
    {
      byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "service: id: %u, \"%s\"\n", g, services[g].description);
    }
  }
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "-------------End------------\n");
}


void Kernel::ConfigDebugInterfaceService::handleStepcounterCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter)
{
  uint32_t stepcounterValue=0;
  int16_t res = sscanf(parameter,"%u",&stepcounterValue);                                                                   // Scan all parameters, return sucessfully found

  // If enable greater 1 set result to 0
  if(res == 1)
  {
    Kernel::StepCounterServiceClass::getInstance()->setCurrentDayStepCounter(stepcounterValue);
    byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Set stepcounter manually to %u\n",stepcounterValue);
  }
  else
  {
    byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Actual stepcounter is %u\n",
      Kernel::StepCounterServiceClass::getInstance()->getCurrentDayStepCounter());
  }
}


void Kernel::ConfigDebugInterfaceService::handleVibrateCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter)
{
  uint32_t vibrationPattern=0;
  int16_t res = sscanf(parameter,"%u",&vibrationPattern);                               // Scan all parameters, return sucessfully found

  // If enable greater 1 set result to 0
  if(res == 1)
  {
    HalTWatch::getInstance()->vibrate(vibrationPattern);
    byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Vibrate with pattern: %u\n",vibrationPattern);
  }
}


void Kernel::ConfigDebugInterfaceService::handleNotificationCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter)
{
  if(strlen(parameter) == 0)
  {
    byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "No text passed\n");
    return;
  }

  Kernel::SystemNotificationServiceClass::systemNotification_t testMessage;
  LV_IMG_DECLARE(ui_img_debug_png);
  testMessage.image = (lv_img_dsc_t*)&ui_img_debug_png;
  strncpy(testMessage.text, parameter, sizeof(testMessage.text)-1);

  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Send system text: %s\n", _currentParameter);
  Kernel::SystemNotificationServiceClass::getInstance()->publish(testMessage, sizeof(testMessage));
}


void Kernel::ConfigDebugInterfaceService::handleSsdpCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter)
{
  uint32_t scanTimeInMs = 0;
  int16_t res = sscanf(parameter,"%u",&scanTimeInMs);                               // Scan all parameters, return sucessfully found

  // If enable greater 1 set result to 0
  if(res == 1)
  {
    SsdpClient ssdpClient("Config debug SSDP Client");
    ssdpClient.begin();
    ssdpClient.setScanTime(scanTimeInMs);
    if(ssdpClient.startDiscovery())
    {
      while(!ssdpClient.areDiscoveryResultsReady() && ssdpClient.isDiscoveryRunning())
      {
          byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Waiting for scan results\n");
          delay(250);
      }

      byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Found devices via SSDP:\n");
      for(uint32_t device=0; ssdpClient.foundDevices[device].Server != nullptr; device++)
      {
          byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "\nDevice nr. %u\n", device);
          byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "FriendlyName: %s\n", ssdpClient.foundDevices[device].FriendlyName);
          byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "BaseAddress: %s\n", ssdpClient.foundDevices[device].BaseAddress);
          byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Server: %s\n", ssdpClient.foundDevices[device].Server);
          byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Location: %s\n", ssdpClient.foundDevices[device].Location);
          byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "St: %s\n", ssdpClient.foundDevices[device].St);
          byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Usn: %s\n", ssdpClient.foundDevices[device].Usn);
      }
    }
  }
}


void Kernel::ConfigDebugInterfaceService::handlePowerManagerCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter)
{
  char module[20] = {0};
  uint32_t state = false;
  int16_t res = sscanf(parameter,"%u %s", &state, module);

  if(res != 2)
  {
    byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Not all parameters have been passed\n");
    return;
  }

  if(!strncmp(&module[0], "wifi", sizeof(module)-1))
  {
    if(state)
    {
      Kernel::PowerManagerClass::getInstance()->subscribe(POWER_MANAGER_ESP_WIFI);
      Kernel::PowerManagerClass::getInstance()->activate(POWER_MANAGER_ESP_WIFI);
    }
    else
    {
      Kernel::PowerManagerClass::getInstance()->deactivate(POWER_MANAGER_ESP_WIFI);
      Kernel::PowerManagerClass::getInstance()->unsubscribe(POWER_MANAGER_ESP_WIFI);
    }
  }
  else if(!strncmp(&module[0], "alwaysOn", sizeof(module)-1))
  {
    if(state)
    {
      Kernel::PowerManagerClass::getInstance()->subscribe(POWER_MANAGER_ESP_ACTIVE);
      Kernel::PowerManagerClass::getInstance()->activate(POWER_MANAGER_ESP_ACTIVE);
    }
    else
    {
      Kernel::PowerManagerClass::getInstance()->deactivate(POWER_MANAGER_ESP_ACTIVE);
      Kernel::PowerManagerClass::getInstance()->unsubscribe(POWER_MANAGER_ESP_ACTIVE);
    }
  }
  else if(!strncmp(&module[0], "location", sizeof(module)-1))
  {
    if(state)
    {
      Kernel::PowerManagerClass::getInstance()->subscribe(POWER_MANAGER_PER_GPS);
      Kernel::PowerManagerClass::getInstance()->activate(POWER_MANAGER_PER_GPS);
    }
    else
    {
      Kernel::PowerManagerClass::getInstance()->deactivate(POWER_MANAGER_PER_GPS);
      Kernel::PowerManagerClass::getInstance()->unsubscribe(POWER_MANAGER_PER_GPS);
    }
  }
  else
  {
    byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Module \"%s\" not found\n", &module[0]);
    byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Available modules:\n");
    byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, " wifi\n");
    byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, " alwaysOn\n");
    byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, " location\n");
  }
}


void Kernel::ConfigDebugInterfaceService::handleAssertCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter)
{
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Assert called!\n");
  assert(0);
}



void Kernel::ConfigDebugInterfaceService::printHelp(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse)
{
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "Entered command unknown, list of available commands:\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- baud                                                        // Return the baud of the debug serial\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- info                                                        // Read system information\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- shutdown                                                    // Shutdown system\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- reboot                                                      // Reboot system\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- assert                                                      // Cause exception by assert\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- uptime                                                      // Uptime of the system\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "\n");

  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- powerManager [1/0] [wifi/alwaysOn/location]                 // Force de-/activate components via powerManager\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- setCpuFreq [240/160/80]                                     // Set CPU frequency in MHz\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- enableCharging [1/0]                                        // Enable charging on or off\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- screenshot [file.png]                                       // Take screenshot and save in screenshots folder\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- wallpaper [file.png / file.bin]                             // Set an wallpaper using path, or get list of wallpaper\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- dateTime                                                    // Read local time from RTC\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- utcDateTime [1-31].[1-12].[2000-2099] [0-23]:[0-59]:[0-59]  // Set RTC using UTC time\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- wifi                                                        // Read current WIFI information\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- cycleTimeMonitor [1-0xffffffff]                             // Read or set cycle time monitor in seconds\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- triggerTimeSync                                             // Trigger time sync via GPS or NTP\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- apps                                                        // List of registered apps\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- services                                                    // List of registered services\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- triggerGpsUpdate                                            // Trigger manual gps satellite data update\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- stepcounter [1-0xffffffff]                                  // Set or get current step counter value\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- vibrate [0-123]                                             // Trigger specific vibration pattern\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- notification [test event]                                   // Generates a new notification\n");
  byteCounterResponse += snprintf(&response[byteCounterResponse], sizeOfResponse, "- ssdp [time in ms]                                           // Scans for SSDP devices (upnp)\n");
}


