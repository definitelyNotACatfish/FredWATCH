//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of FTP_Server_Class
///
/// <please insert here the optional more detail description>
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
#include "FTPServerService.hpp"
#include "HelperLibraries/JsonLoader/JsonLoader.hpp"
#include "Kernel/Services/WifiService/WifiService.hpp"
#include "HAL/HalTWatch.hpp"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::FtpServerServiceClass *Kernel::FtpServerServiceClass::_instance = 0;                       // Instance to 0
FtpServer Kernel::FtpServerServiceClass::_ftpServer;                                               // FTP server class


//==============================================================================
// Constructor
//------------------------------------------------------------------------------
Kernel::FtpServerServiceClass::FtpServerServiceClass()
{
  registerService(Kernel::FtpServerServiceClass::loop,(char*)"FTP Server Service");
}

Kernel::FtpServerServiceClass::~FtpServerServiceClass()
{
  unregisterService();
  FTP_SERVER_SERVICE_LOG("FTP Server Service: Unregistered");
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void Kernel::FtpServerServiceClass::begin()
{
  JsonLoader ftpServerServiceJsLoader;                                                                  // JSON loader
  DynamicJsonDocument config(FTP_SERVER_SERVICE_JSON_SIZE);

  // Load JSON return if error occured
  if(!ftpServerServiceJsLoader.load(FTP_SERVER_SERVICE_JSON, config))
  {
    FTP_SERVER_SERVICE_LOG("FTP Service: Starting server failed, could not read JSON from card");
    return;
  }              

  _username = config["username"]|FTP_SERVER_SERVICE_USERNAME;                                                                       // Copy _username from file or use default if not available
  _password = config["password"]|FTP_SERVER_SERVICE_USERNAME;                                                                       // Copy _password from file or use default if not available

  _mdnsServiceNumber = Kernel::WifiServiceClass::getInstance()->addMdnsService("ftp","tcp",FTP_CTRL_PORT,"Info","FTP server");                          // Add ftp to mDNS
  _ftpServer.begin(_username,_password);

  // Deallocate json laoder
  ftpServerServiceJsLoader.unload();
  
  FTP_SERVER_SERVICE_LOG("FTP Service: Starting server");
}

void Kernel::FtpServerServiceClass::loop(void)
{
  // handle FTP server
  _ftpServer.handleFTP();
}

void Kernel::FtpServerServiceClass::restart(void)
{
  // Stop the server
  _ftpServer.stop();

  // delete the MDNS entry
  Kernel::WifiServiceClass::getInstance()->deleteMdnsService(_mdnsServiceNumber);
  
  // Begin again
  begin();
}