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

#ifndef VERSION_INFO_SERVICE_H_
#define VERSION_INFO_SERVICE_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"
#include "Kernel/Services/ServiceBaseClass.hpp"
#include "HAL/HalTWatch.hpp"
#include "version.h"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define VERSION_INFO_SERVICE_ENABLE_DEBUG

#ifdef VERSION_INFO_SERVICE_ENABLE_DEBUG
    #define VERSION_INFO_SERVICE_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define VERSION_INFO_SERVICE_FLUSH() LOG_FLUSH()
#else
    #define VERSION_INFO_SERVICE_LOG(fmt,...)
    #define VERSION_INFO_SERVICE_FLUSH()
#endif


class Kernel::VersionInfoServiceClass : private Kernel::ServiceBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class Kernel::VersionInfoServiceClass *_instance;
    VersionInfoServiceClass();

    void addTostring(String *dest, const char *format, ...);
    void updateHardwareInformation(void);
    void updateFirmwareVersion(void);
    void updateHardwareVersion(void);
    void updateLibraryInformations(void);

    static void loop(void);


    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    VersionInfoServiceClass(VersionInfoServiceClass const&) = delete;
    void operator=(VersionInfoServiceClass const&)  = delete;
    static class Kernel::VersionInfoServiceClass *getInstance()
    {
        if (!_instance)
            _instance = new Kernel::VersionInfoServiceClass();
        return _instance;
    }

    ~VersionInfoServiceClass();

    void begin();
    String hardwareVersion;
    String hardwareInformation;
    String firmwareVersion;
    String libraryVersions;
};




#endif // VERSION_INFO_SERVICE_H_ //


