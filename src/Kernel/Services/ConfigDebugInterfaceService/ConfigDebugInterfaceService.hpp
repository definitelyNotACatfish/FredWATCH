// $Author: FKSN $
// $Change: $
// $DateTime: 01.10.2022 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef CONFIG_DEBUG_INTERFACE_H_
#define CONFIG_DEBUG_INTERFACE_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"
#include "Kernel/Services/ServiceBaseClass.hpp"
#include <WiFiServer.h>

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define CONFIG_DEBUG_INTERFACE_DEBUG                                                  // If uncommented, debug is used
#define CONFIG_DEBUG_INTERFACE_RX_BUFFER_SIZE  255                                      // RX Buffer size in bytes
#define CONFIG_DEBUG_INTERFACE_RESPONSE_BUFFER_SIZE 16384                               // Repsonse buffer in bytes
#define CONFIG_DEBUG_INTERFACE_TCP_PORT 5555                                            // TCP Port communication

#ifdef CONFIG_DEBUG_INTERFACE_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define CONFIG_DEBUG_INTERFACE_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define CONFIG_DEBUG_INTERFACE_FLUSH() LOG_FLUSH()
#else
    #define CONFIG_DEBUG_INTERFACE_LOG(fmt,...)
    #define CONFIG_DEBUG_INTERFACE_FLUSH()
#endif

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class Kernel::ConfigDebugInterfaceService : private Kernel::ServiceBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class Kernel::ConfigDebugInterfaceService *_instance;                      // Instance of class
    ConfigDebugInterfaceService();                            					      // Constructor

    static void loop(void);
    void handleSerialRequestIfAvailable(void);
    void handleTcpRequestIfAvailable(void);

    
    char _rxBufferSerial[CONFIG_DEBUG_INTERFACE_RX_BUFFER_SIZE];                      // Create rx buffer in bytes
    uint32_t _rxBufferSerialIndex;                                                    // RX buffer index
    void clearRxSerialBuffer();                                                       // Clear rx buffer

    bool _sendDisconnectMessageOnceTrigger;
    char _rxBufferTcp[CONFIG_DEBUG_INTERFACE_RX_BUFFER_SIZE];                         // Create rx buffer in bytes
    uint32_t _rxBufferTcpIndex;                                                       // RX buffer index
    void clearRxTcpBuffer();                                                          // Clear rx buffer
    WiFiServer _tcpSocket;                                                            // TCP socket to provide interface via ethernet
    WiFiClient _tcpClient;                                                            // TCP client handler
    
    char *_responseMemoryPointer;                                                     // Memory pointer for ps_malloc                                                   
    char _currentCommand[CONFIG_DEBUG_INTERFACE_RX_BUFFER_SIZE];                      // Seperate variable for command
    char _currentParameter[CONFIG_DEBUG_INTERFACE_RX_BUFFER_SIZE];                    // Seperate variable for parameter
  
    void exceuteCommand(char *request, char *response, uint32_t sifeOfResponse);      // Execute command and print it in response buffer
    
    void handleDateTimeCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter);
    void handleUtcDateTimeCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter);
    void handleInfoCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter);
    void handleWifiCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter);
    void handleCycleTimeMonitorCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter);
    void handleWallpaperCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter);
    void handleTakeScreenshotCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter);
    void handleEnableChargingCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter);
    void handleSetCpuFreqCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter);
    void handleAppsCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter);
    void handleServicesCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter);
    void handleStepcounterCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter);
    void handleVibrateCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter);
    void handleNotificationCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter);
    void handleSsdpCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter);
    void handlePowerManagerCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter);
    void handleAssertCommand(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse, char *parameter);
    void printHelp(char* response, uint32_t &byteCounterResponse, uint32_t &sizeOfResponse);

        
    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    ConfigDebugInterfaceService(ConfigDebugInterfaceService const&) = delete;                // We don't want Constructor outside
    void operator=(Kernel::ConfigDebugInterfaceService const&)  = delete;                    // We don't want new accessible
    static class Kernel::ConfigDebugInterfaceService *getInstance()                          // Get the current _instance
    {
        if (!_instance)
            _instance = new Kernel::ConfigDebugInterfaceService();
        return _instance;
    }

    ~ConfigDebugInterfaceService();                                                          // Deconstructor
    void begin();                                                                            // Dummy method, with does acutally nothing, if the class has not been created a _instance will be created with it while calling the method
};




#endif // CONFIG_DEBUG_INTERFACE_H_ //


