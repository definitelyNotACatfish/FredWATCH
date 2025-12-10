//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of SsdpClient
///
///
//-----------------------------------------------------------------------------
// $Author: FKSN $
// $Change: $
// $DateTime: 29.09.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef SSDP_CLIENT_H_
#define SSDP_CLIENT_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "hal/HalTWatch.hpp"
#include "WiFiUdp.h"
#include "HTTPClient.h"

//==============================================================================
// Define
//------------------------------------------------------------------------------
// #define SSDP_CLIENT_ENABLE_DEBUG_OUTPUT
#define SSDP_CLIENT_DEFAULT_MEM_ALLOCATOR         ps_malloc
#define SSDP_CLIENT_MAX_FOUND_DEVICES             128
#define SSDP_CLIENT_MULTICAST_RX_DATA_BUFFER_SIZE 32786
#define SSDP_CLIENT_UPNP_XML_BUFFER_SIZE          16384

#ifdef SSDP_CLIENT_ENABLE_DEBUG_OUTPUT
    #define SSDP_CLIENT_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define SSDP_CLIENT_FLUSH() LOG_FLUSH()
#else
    #define SSDP_CLIENT_LOG(fmt,...)
    #define SSDP_CLIENT_FLUSH()
#endif

#define SSDP_CLIENT_DISCOVER_MESSAGE              "M-SEARCH * HTTP/1.1\r\nHost:239.255.255.250:1900\r\nST:upnp:rootdevice\r\nMan:\"ssdp:discover\"\r\nMX:3\r\n\r\n"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class SsdpClient 
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    String _workerTaskDescription;
    bool _initialized;
    WiFiUDP _udpClient;
    HTTPClient _upnpHttpClient;
    uint32_t _scanTimeInMs;

    bool _discoverStarted;
    bool _discoverResultsReady;
    char *_rawDiscoveryResultData;
    char *_rawFoundDevicesData[SSDP_CLIENT_MAX_FOUND_DEVICES];
    char *_upnpDeviceData;
    TaskHandle_t _rxDataReceiveTaskhandle;
    static void rxDataReceiveTask(void * parameter);

    void awaitUdpData(void);
    void parseRawDiscoveryData(void);
    void parseRawDeviceFramesOutOfRawDiscoveryResultData(void);
    void parseDeviceInformationFromRawFrame(void);
    void tryAddSingleDataForFoundDevice(uint32_t device, char *data);
    void getUpnpDataFromEachFoundDevices(void);
    bool resetFoundDeviceEntry(uint32_t device);
    char *parseBaseAddressFromUrl(char *url);

    char* strtokWithNeedle(char *buffer, char *needle);
    bool splitKeyValuePair(char* rawData, char** key, char** value);


    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    SsdpClient(String description);
    ~SsdpClient();
    bool begin(void);
    void setScanTime(uint32_t scanTimeInMs){_scanTimeInMs = scanTimeInMs;}
    bool startDiscovery(void);
    bool isDiscoveryRunning(){return _discoverStarted;}
    bool areDiscoveryResultsReady(){return _discoverResultsReady;}

    struct FoundDeviceStruct
    {
        char FriendlyName[255];
        char BaseAddress[255];
        char *Server;
        char *Location;
        char *St;
        char *Usn;
    }*foundDevices;
};



#endif