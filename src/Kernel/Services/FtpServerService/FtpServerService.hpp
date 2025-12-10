//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of Wifi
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

#ifndef FTP_SERVER_SERVICE_H_
#define FTP_SERVER_SERVICE_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"
#include "Kernel/Services/ServiceBaseClass.hpp"
#include "Kernel/services/FtpServerService/ESP32FtpServer.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define FTP_SERVER_SERVICE_DEBUG                                                    // If uncommented, debug is used

#define FTP_SERVER_SERVICE_JSON         (char*)"/system/services/ftp/ftp.jsn"       // Path to FTP server settings
#define FTP_SERVER_SERVICE_JSON_SIZE    1000                                        // JSON size
#define FTP_SERVER_SERVICE_USERNAME "ftp"                                           // Default _username           
#define FTP_SERVER_SERVICE_PASSWORD "ftp"                                           // Default _password

#ifdef FTP_SERVER_SERVICE_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define FTP_SERVER_SERVICE_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define FTP_SERVER_SERVICE_FLUSH() LOG_FLUSH()
#else
    #define FTP_SERVER_SERVICE_LOG(fmt,...)
    #define FTP_SERVER_SERVICE_FLUSH()
#endif

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class Kernel::FtpServerServiceClass : private Kernel::ServiceBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class Kernel::FtpServerServiceClass *_instance;                       // Instance of class
    FtpServerServiceClass();
    static FtpServer _ftpServer;                                                 // FTP Server for debugging

    static void loop(void);                                                      // loopCounter the service
        
    uint32_t _mdnsServiceNumber;                                                 // Number of MDNS service
    String _username;                                                            // _username of ftp client
    String _password;                                                            // _password of ftp client



    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    FtpServerServiceClass(FtpServerServiceClass const&) = delete;         // We don't want Constructor outside
    void operator=(FtpServerServiceClass const&)  = delete;                  // We don't want new accessible
    static class Kernel::FtpServerServiceClass *getInstance()                // Get the current _instance
    {
        if (!_instance)
            _instance = new Kernel::FtpServerServiceClass();
        return _instance;
    }
    ~FtpServerServiceClass();                                                    // Deconstructor
    
    void begin();                                                                // Begin FTP server
    void restart(void);                                                          // Restart ftp server
    String getUsername(void){return _username;}                                  // Return current _username
    String getPassword(void){return _password;}                                  // Return current _password
    uint32_t getControlPort(void){return FTP_CTRL_PORT;}                         // Return ftp control port
};




#endif // FTP_SERVER_SERVICE_H_ //


