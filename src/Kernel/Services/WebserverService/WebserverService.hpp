// $Author: FKSN $
// $Change: $
// $DateTime: 26.10.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------

#ifndef WEBSERVER_SERVICE_H_
#define WEBSERVER_SERVICE_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"
#include "Kernel/Services/ServiceBaseClass.hpp"
#include "HAL/HalTWatch.hpp"
#include "certs.hpp"
#include "HelperLibraries/esp32_https_server-master/src/HTTPSServer.hpp"
#include "HelperLibraries/esp32_https_server-master/src/HTTPServer.hpp"
#include "HelperLibraries/esp32_https_server-master/src/HTTPRequest.hpp"
#include "HelperLibraries/esp32_https_server-master/src/HTTPResponse.hpp"

using namespace httpsserver;

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define ENABLE_WEBSERVER_SERVICE_DEBUG                                            // If uncommented, debug is used

#ifdef ENABLE_WEBSERVER_SERVICE_DEBUG                                             // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define WEBSERVER_SERVICE_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define WEBSERVER_SERVICE_FLUSH() LOG_FLUSH()
#else
    #define WEBSERVER_SERVICE_LOG(fmt,...)
    #define WEBSERVER_SERVICE_FLUSH()
#endif

#define WEBSERVER_HTTP_PORT             80
#define WEBSERVER_HTTPS_PORT            443
#define WEBSERVER_BASE_URI              "/"     // "/subdir/"
#define WEBSERVER_INDEX_PAGE            "index.htm"
#define WEBSERVER_NOT_FOUND_PAGE        "404.htm"
#define WEBSERVER_BASE_SD_PATH          "/system/services/websrver/"

// Time to serve complete file: 100000 bytes = 5.3s, 25000 = 4.6s, 12500 = 4.41s, 6250 = 4.36s, 3125 = 4.31s, 1500 = 4.67s
#define WEBSERVER_HTTP_RESPONSE_BUFFER_SIZE 3125

//==============================================================================
// Functions
//------------------------------------------------------------------------------
class Kernel::WebserverServiceClass : private Kernel::ServiceBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class Kernel::WebserverServiceClass *_instance;                     // Instance of class
    WebserverServiceClass();                                     			   // Constructor

    static void loop(void);                                                    // loop the service
        
    int32_t _mdnsHttpEntryNumber;
    int32_t _mdnsHttpsEntryNumber;

    HTTPSServer _secureServer;
    HTTPServer _insecureServer;
    
    uint8_t* httpResponseData;
    bool handlePageRedirect(String url, HTTPResponse *res);
    bool tryServeFile(String filePath, HTTPResponse *res);
    bool tryServe404(HTTPResponse *res);
    static String resolveMimeType(String file);
    static String getRelativeRequestUrl(String url);

    static void handleFileRequest(HTTPRequest * req, HTTPResponse * res);
    

    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    WebserverServiceClass(WebserverServiceClass const&) = delete;         // We don't want Constructor outside
    void operator=(WebserverServiceClass const&) = delete;                // We don't want new accessible
    static class Kernel::WebserverServiceClass *getInstance()             // Get the current _instance
    {
        if (!_instance)
            _instance = new Kernel::WebserverServiceClass();
        return _instance;
    }

    ~WebserverServiceClass();                                           // Deconstructor

    void begin();                                                       // Begin
};




#endif // WEBSERVER_SERVICE_H_ //


