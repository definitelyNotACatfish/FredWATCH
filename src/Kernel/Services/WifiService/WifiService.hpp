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

#ifndef WIFI_SERVICE_H_
#define WIFI_SERVICE_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"
#include "Kernel/Services/ServiceBaseClass.hpp"
#include "HAL/HalTWatch.hpp"
#include <esp_wpa2.h>

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define WIFI_SERVICE_DEBUG                                                    // If uncommented, debug is used

#define WIFI_SERVICE_CONNECT_TIMEOUT      3000                                // Wifi switching interval in ms, between 2 wifis when trying to connect to one
#define WIFI_SERVICE_DEFAULT_WIFI         0                                   // Default wifi settings to load from wifi.jsn
#define WIFI_SERVICE_MAX_MDNS_SERVICES    20                                  // Max number of MDNS services
#define WIFI_JSON                         (char*)"/system/services/wifi/wifi.jsn"  // Path to wifi settings
#define WIFI_JSON_SIZE                    10000                               // Max json size
#define WIFI_MAX_WIFIS_LOADED             20                                  // Store maximum amount of wifis

#ifdef WIFI_SERVICE_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define WIFI_SERVICE_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define WIFI_SERVICE_FLUSH() LOG_FLUSH()
#else
    #define WIFI_SERVICE_LOG(fmt,...)
    #define WIFI_SERVICE_FLUSH()
#endif

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class Kernel::WifiServiceClass : private Kernel::ServiceBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class Kernel::WifiServiceClass *_instance;             // Instance of class
    WifiServiceClass();

    // Loop has to be static, that the Serive_handler can call it directly. Handing over an _instanced loop is not allowed
    static void loop(void);                                       // loopCounter the service
    
    static uint32_t _statemachine;                                // statemachine in loop()
    enum _states {off=0,idle,connectWifi,reconnectToAnyWifi,waitingWifiConnect,reconnectScanWaiting,reconnectScanFinish,reconnectTryHidden,updateConfig};      // Statemachine enums for loop()
    static uint32_t _activeWifiId;                                // Currently active Wifi used 

    // WIFI service takes care of setting the mdns each WIFI reconnect
    struct mdns                                                    // struct to store all mdns services
    {
        bool in_use;                                               // Slot is in use
        char name[32];                                             // Name of service
        char protocol[5];                                          // Name of protocol
        char keyDescriptor[32];                                    // Name of service
        char valueDescriptor[64];                                  // Name of service
        uint16_t port;                                             // Port
    };
    static mdns _mDNS_Services[WIFI_SERVICE_MAX_MDNS_SERVICES];    // Must be static, instancing does not work somehow
    
    struct wifisStruct                                            // Struct stores all wifis to connect to
    {
        uint32_t lastConnected;                                   // Last connected wifi
        String hostname;                                          // Hostname of the watch
        String countryCode;                                       // Countrycode for wifi configuration
        uint32_t storedWifiCount;                                 // Number of stored wifis
        struct wifiSetting                                        // WIFI settings for one WIFI
        {
            bool used;                                            // Indicates if entry is used
            String name;                                          // Name of it
            String password;                                      // Password
            bool ipv6Enabled;                                     // Should be ipv6 enabled
            struct ipv4Settings                                   // ipv4 settings
            { 
                bool dhcp;                                        // Enable dhcp
                String ip;                                        // IP
                String subnetmask;
                String gateway;
                String dns1;
                String dns2;
            }ipv4;
            bool enterprise;                                      // Is the network an enterprise network
            String enterpriseId;                                  // ID used to log into the network
            String enterpriseUser;                                // Username to log into the network
            bool hidden;                                          // Is the network hidden by default (Only affects the scan time algorithm)
        }wifis[WIFI_MAX_WIFIS_LOADED];                            // Maximum available networks
    }_wifiConfig;

    void connect(void);                                                                         // Connect to last known wifi WIFI
    bool compareWifiConfigWithScanResult(uint32_t scanResultCount, uint32_t *foundWifi);        // Compare configWifi with scan result and try to connect to a non hidden network. foundWifi is a pointer to return the found wifi by id; true=found, false = not
    bool connectFromConfig(int32_t wifiId);                                                     // Connect to a wifi stored in wifiConfig using an id. If wifiId = -1 connect to last connected one, return true = hardware setup ok, false = error in hardware
    bool returnNextHiddenWifi(uint32_t *foundWifi, bool resetCounter);                          // return next hidden network from wifiConfig. foundWifi is a pointer to return the found wifi by id; true=found, false=no next found
    bool loadJsonIntoMemory();                                                                  // Loads JSON with WIFIs into memory table; return true if ok, false if failed
    void startMdns(void);

    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:

    static class Kernel::WifiServiceClass *getInstance()                              // Get the current _instance
    {
        if (!_instance)
            _instance = new Kernel::WifiServiceClass();
        return _instance;
    }
    WifiServiceClass(WifiServiceClass const&) = delete;                               // We don't want Constructor outside
    void operator=(WifiServiceClass const&)  = delete;                                // We don't want new accessible
    ~WifiServiceClass();                                                              // Deconstructor

    void begin();                                                                     // Dummy method, with does acutally nothing, if the class has not been created a _instance will be created with it while calling the method
    bool setMode(wifi_mode_t mode);                                                   // Sets the mode of the wifi module; returns ture if success, false if not
    
    int32_t addMdnsService(const char *name, const char *protocol, uint16_t port, const char *keyDescriptor, const char *valueDescriptor);    // Add an mDNS service to the mdns loop; -1 == error, >-1 == position of service in table
    void deleteMdnsService(uint32_t position);                                        // Delete mDNS service from table using the position id

    String Hostname(){return _wifiConfig.hostname;}
};




#endif // WIFI_SERVICE_H_ //


