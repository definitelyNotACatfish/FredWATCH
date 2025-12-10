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


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "SsdpClientAsync.hpp"
#include "ctype.h"


//==============================================================================
// Global variables
//------------------------------------------------------------------------------



//==============================================================================
// Methods
//------------------------------------------------------------------------------
SsdpClient::SsdpClient(String workerTaskDescription)
{    
    _workerTaskDescription = workerTaskDescription;
    _initialized = false;
    _rawDiscoveryResultData = nullptr;
    _upnpDeviceData = nullptr;
    foundDevices = nullptr;
}


SsdpClient::~SsdpClient()
{
    if(_rawDiscoveryResultData != nullptr) { free(_rawDiscoveryResultData); }
    if(foundDevices != nullptr) { free(foundDevices); }
    if(_upnpDeviceData != nullptr){ free(_upnpDeviceData); }
}


bool SsdpClient::begin(void)
{
    if(!WiFi.isConnected())
    {   SSDP_CLIENT_LOG("SSDP Client: Can not init, wifi not connected");
        return false; }

    if(!_initialized)
    {
        _initialized = true;
        _discoverStarted = false;
        _discoverResultsReady = false;
        _scanTimeInMs = 1000;
        _udpClient.beginMulticast(IPAddress(239,255,255,250), 1900);

        _upnpDeviceData = (char*)SSDP_CLIENT_DEFAULT_MEM_ALLOCATOR(SSDP_CLIENT_UPNP_XML_BUFFER_SIZE);
        _rawDiscoveryResultData = (char*) SSDP_CLIENT_DEFAULT_MEM_ALLOCATOR(SSDP_CLIENT_MULTICAST_RX_DATA_BUFFER_SIZE);
        foundDevices = (struct FoundDeviceStruct*) SSDP_CLIENT_DEFAULT_MEM_ALLOCATOR(SSDP_CLIENT_MAX_FOUND_DEVICES * sizeof(FoundDeviceStruct));
        
        if(_rawDiscoveryResultData == nullptr || _upnpDeviceData == nullptr || foundDevices == nullptr)
        {
            SSDP_CLIENT_LOG("SSDP Client: Can not init, not enough RAM");
            return false;
        }

        SSDP_CLIENT_LOG("SSDP Client: Allocated %u bytes of rx memory", SSDP_CLIENT_MULTICAST_RX_DATA_BUFFER_SIZE);
    }

    return true;
}


bool SsdpClient::startDiscovery(void)
{
    if(!_initialized)
    {   SSDP_CLIENT_LOG("SSDP Client: Not initialized");
        return false; }

    if(!WiFi.isConnected())
    {   SSDP_CLIENT_LOG("SSDP Client: Wifi not connected");
        return false; }

    if(_discoverStarted)
    {   SSDP_CLIENT_LOG("SSDP Client: Scan already running");
        return true; }

    _discoverStarted = true;
    _discoverResultsReady = false;

    bool result = false;
    result = _udpClient.beginMulticastPacket();
    result = _udpClient.write((const uint8_t *)SSDP_CLIENT_DISCOVER_MESSAGE, strlen(SSDP_CLIENT_DISCOVER_MESSAGE));
    result = _udpClient.endPacket();
    
    if(!result)
    {
        _discoverStarted = false;
        _discoverResultsReady = false;
        SSDP_CLIENT_LOG("SSDP Client: Triggering scan failed");
        return false;
    }

    SSDP_CLIENT_LOG("SSDP Client: Triggering scan with scan time %u ms", _scanTimeInMs);    
    
    return pdPASS == xTaskCreatePinnedToCore(this->rxDataReceiveTask, 
                                            _workerTaskDescription.c_str(),
                                            3072,
                                            this,
                                            1, 
                                            &_rxDataReceiveTaskhandle,
                                            tskNO_AFFINITY);
}

  
void SsdpClient::rxDataReceiveTask(void * parameter)
{
    SsdpClient *lThis = (SsdpClient*) parameter;

    // Indirect memset needs the define, because sizeof() returns only 4 bytes of the pointer size
    memset(lThis->_rawDiscoveryResultData, 0, SSDP_CLIENT_MULTICAST_RX_DATA_BUFFER_SIZE);
    memset(lThis->_rawFoundDevicesData, 0, sizeof(_rawFoundDevicesData));
    memset(lThis->foundDevices, 0, SSDP_CLIENT_MAX_FOUND_DEVICES * sizeof(FoundDeviceStruct));
    memset(lThis->_upnpDeviceData, 0, SSDP_CLIENT_UPNP_XML_BUFFER_SIZE);

    lThis->awaitUdpData();    
    lThis->parseRawDiscoveryData();
    lThis->getUpnpDataFromEachFoundDevices();
    
    lThis->_discoverResultsReady = true;
    lThis->_discoverStarted = false;    
    vTaskDelete(NULL);
    SSDP_CLIENT_LOG("SSDP Client: Scan results are ready");
}


void SsdpClient::awaitUdpData(void)
{
    uint32_t scanTimeInMs = _scanTimeInMs;
    while(scanTimeInMs > 0)
    {
        #ifdef SSDP_CLIENT_ENABLE_DEBUG_OUTPUT
            static uint32_t counter=0;
            if(counter++ >= 250)
            {
                counter=0;
                SSDP_CLIENT_LOG("SSDP Client: stack has %u bytes left", uxTaskGetStackHighWaterMark(NULL));
            }
        #endif

        //processing incoming packet, must be called before reading the buffer
        _udpClient.parsePacket();
            
        if(_udpClient.available() > 0)
        {
            // readStringUntil removes the detected char
            String data = _udpClient.readStringUntil('\n') + '\n';
            strncat(_rawDiscoveryResultData, data.c_str(), 
                SSDP_CLIENT_MULTICAST_RX_DATA_BUFFER_SIZE - strlen(_rawDiscoveryResultData) - 1);
        }

        vTaskDelay(1 / portTICK_PERIOD_MS);
        scanTimeInMs--;
    }
}


void SsdpClient::parseRawDiscoveryData(void)
{
    parseRawDeviceFramesOutOfRawDiscoveryResultData();
    parseDeviceInformationFromRawFrame();
}


void SsdpClient::parseRawDeviceFramesOutOfRawDiscoveryResultData(void)
{
    uint32_t device = 0;
    _rawFoundDevicesData[device] = strtokWithNeedle(_rawDiscoveryResultData, (char*)"\r\n\r\n");
    if(!_rawFoundDevicesData[device])
        { return; }
    strcat(_rawFoundDevicesData[device], (char*)"\r\n");
    
    while(_rawFoundDevicesData[device] != nullptr)
    {
        device++;
        _rawFoundDevicesData[device] = strtokWithNeedle(nullptr, (char*)"\r\n\r\n");
        if(!_rawFoundDevicesData[device])
            { break; }
        strcat(_rawFoundDevicesData[device], (char*)"\r\n");
    }
}


void SsdpClient::parseDeviceInformationFromRawFrame(void)
{
    char *entry = nullptr;
    for(uint32_t device=0; _rawFoundDevicesData[device] != nullptr; device++)
    {
        resetFoundDeviceEntry(device);

        SSDP_CLIENT_LOG("try to split \"%s\"", _rawFoundDevicesData[device]);
        entry = strtokWithNeedle(_rawFoundDevicesData[device], (char*)"\r\n");
        if(!entry)
        {
            SSDP_CLIENT_LOG("nothing found to split");
            return;
        }
        
        for(uint32_t part=0; entry != nullptr; part++)
        {
            SSDP_CLIENT_LOG("Found entry");
            tryAddSingleDataForFoundDevice(device, entry);
            entry = strtokWithNeedle(nullptr, (char*)"\r\n");
        }

        char locationCopy[255];
        strncpy(locationCopy, foundDevices[device].Location, sizeof(locationCopy)-1);
        strncpy(foundDevices[device].BaseAddress, parseBaseAddressFromUrl(locationCopy), sizeof(locationCopy)-1);
    }
}


void SsdpClient::getUpnpDataFromEachFoundDevices(void)
{
    for(uint32_t foundDevice=0; _rawFoundDevicesData[foundDevice] != nullptr; foundDevice++)
    {
        SSDP_CLIENT_LOG("%s", foundDevices[foundDevice].Location);
        
        _upnpHttpClient.begin(foundDevices[foundDevice].Location);
        if(_upnpHttpClient.GET() == -1) { continue; }

        strncpy(_upnpDeviceData, _upnpHttpClient.getString().c_str(), SSDP_CLIENT_UPNP_XML_BUFFER_SIZE-1);
        
        char* friendlyNameStart = strstr(_upnpDeviceData, "<friendlyName>");
        if(friendlyNameStart == nullptr) { continue; }

        friendlyNameStart += strlen("<friendlyName>");
        char* friendlyNameEnd = strstr(_upnpDeviceData, "</friendlyName>");
        memcpy(foundDevices[foundDevice].FriendlyName, friendlyNameStart, friendlyNameEnd - friendlyNameStart);
    }
}


char* SsdpClient::strtokWithNeedle(char *buffer, char *needle)
{
    static char* nextBufferStartPosition = nullptr;
    char *devicePtr = nullptr;
    char *lastBufferStartPosition = nullptr;
    
    if(!buffer)
        { lastBufferStartPosition = nextBufferStartPosition; }
    
    devicePtr = strstr(buffer ? buffer : nextBufferStartPosition, needle);
    if(devicePtr == nullptr)
            { return nullptr; }

    *devicePtr = '\0';
    devicePtr += strlen(needle);
    nextBufferStartPosition = devicePtr;
    
    if(buffer)
        { return buffer; }
    return lastBufferStartPosition;
}


void SsdpClient::tryAddSingleDataForFoundDevice(uint32_t device, char *data)
{
    if(device >= SSDP_CLIENT_MAX_FOUND_DEVICES) { return; }
    char *key, *value;
    if(!splitKeyValuePair(data, &key, &value)) { return; }
    SSDP_CLIENT_LOG("SSDP Client: key:%s, value:%s", key, value);
    SSDP_CLIENT_FLUSH();

    key = strlwr(key);    
    if(!strcmp(key, "location")){foundDevices[device].Location = value;}
    else if(!strcmp(key, "server")) {foundDevices[device].Server = value;}
    else if(!strcmp(key, "usn")) {foundDevices[device].Usn = value;}
    else if(!strcmp(key, "st")) {foundDevices[device].St = value;}
    else { SSDP_CLIENT_LOG("SSDP Client: Could not resolve \"%s\"", key);}
}


bool SsdpClient::splitKeyValuePair(char* rawData, char** key, char** value)
{
    *key = rawData;
    char *keyEnd = strstr(rawData ,":");
    if(keyEnd == nullptr) { return false; }
    *keyEnd = '\0';

    *value = ++keyEnd;
    if(*(*value) == ' ') { *value = ++keyEnd; }
    return true;
}


bool SsdpClient::resetFoundDeviceEntry(uint32_t device)
{
    if(device >= SSDP_CLIENT_MAX_FOUND_DEVICES){ return false; }

    // trying to printf nullptrs causing undefined behaviour and reboot of esp32
    foundDevices[device].Server = (char*)"";
    foundDevices[device].Location = (char*)"";
    foundDevices[device].St = (char*)"";
    foundDevices[device].Usn = (char*)"";

    return true;
}


char *SsdpClient::parseBaseAddressFromUrl(char *url)
{
    char *baseAddressStart = strstr(url, "://");
    if(baseAddressStart != nullptr) { baseAddressStart+=3; }
    else {baseAddressStart = url; }
    
    char *foundSlashInBaseAddress = strstr(baseAddressStart,"/");
    char *foundColonInBaseAddress = strstr(baseAddressStart,":");
    
    if(foundSlashInBaseAddress != nullptr){ *foundSlashInBaseAddress = 0; }
    if(foundColonInBaseAddress != nullptr){ *foundColonInBaseAddress = 0; }
    return baseAddressStart;
}