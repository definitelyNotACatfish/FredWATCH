//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of VersionInfoServiceClass
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 02.09.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "VersionInfoService.hpp"


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::VersionInfoServiceClass *Kernel::VersionInfoServiceClass::_instance = 0;

//==============================================================================
// Constructor
//------------------------------------------------------------------------------
Kernel::VersionInfoServiceClass::VersionInfoServiceClass()
{
  registerService(Kernel::VersionInfoServiceClass::loop,(char*)"Version info service");
}

Kernel::VersionInfoServiceClass::~VersionInfoServiceClass()
{
  unregisterService();
  VERSION_INFO_SERVICE_LOG("Version info service: Unregistered");
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void Kernel::VersionInfoServiceClass::begin(void)
{
  updateHardwareInformation();
  updateFirmwareVersion();
  updateHardwareVersion();
  updateLibraryInformations();
}

void Kernel::VersionInfoServiceClass::updateHardwareInformation(void)
{
  addTostring(&hardwareInformation, "%s, chip revision %u\n", 
    HalTWatch::getInstance()->esp->getChipModel(), HalTWatch::getInstance()->esp->getChipRevision());
  
  addTostring(&hardwareInformation, "Total flashsize: %u\n", HalTWatch::getInstance()->esp->getFlashChipSize());
  addTostring(&hardwareInformation, "Total heap: %d\n", HalTWatch::getInstance()->esp->getHeapSize());
  addTostring(&hardwareInformation, "Free heap: %d\n", HalTWatch::getInstance()->esp->getFreeHeap());
  addTostring(&hardwareInformation, "Total PSRAM: %d\n", HalTWatch::getInstance()->esp->getPsramSize());
  addTostring(&hardwareInformation, "Free PSRAM: %d\n", HalTWatch::getInstance()->esp->getFreePsram());
  addTostring(&hardwareInformation, "Used PSRAM: %d\n", 
    HalTWatch::getInstance()->esp->getPsramSize() - HalTWatch::getInstance()->esp->getFreePsram());
  
  addTostring(&hardwareInformation, "CPU frequency: %u MHz\n", getCpuFrequencyMhz());
  addTostring(&hardwareInformation, "ABP frequency: %u MHz\n", getApbFrequency()/1000000);
  addTostring(&hardwareInformation, "XTAL frequency: %u MHz\n", getXtalFrequencyMhz());
}


void Kernel::VersionInfoServiceClass::updateFirmwareVersion(void)
{
  firmwareVersion = "V0.1.0_B" + String(BUILD_NUMBER);
}


void Kernel::VersionInfoServiceClass::updateHardwareVersion(void)
{
  hardwareVersion = "V1.0.0";
}


void Kernel::VersionInfoServiceClass::updateLibraryInformations(void)
{
  addTostring(&libraryVersions, "LVGL version %s V%u.%u.%u\n", 
    LVGL_VERSION_INFO, LVGL_VERSION_MAJOR, LVGL_VERSION_MINOR, LVGL_VERSION_PATCH);
}


void Kernel::VersionInfoServiceClass::addTostring(String *dest, const char *format, ...)
{
  char formattedString[1024] = "";
  va_list argptr;
  va_start(argptr, format);
  vsnprintf(formattedString, sizeof(formattedString)-1, format, argptr);
  va_end(argptr);

  dest->concat(&formattedString[0]);
}


void Kernel::VersionInfoServiceClass::loop(void)
{

}
