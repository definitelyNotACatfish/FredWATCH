// $Author: FKSN $
// $Change: $
// $DateTime: 26.10.2023 $
//
// Creator: 
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "WebserverService.hpp"
#include "Kernel/Services/WifiService/WifiService.hpp"
#include "HelperLibraries/esp32_https_server-master/src/HTTPNode.hpp"
#include "HelperLibraries/esp32_https_server-master/src/SSLCert.hpp"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::WebserverServiceClass *Kernel::WebserverServiceClass::_instance = 0;              // Instance to 0;
SSLCert cert = SSLCert((uint8_t*)certificate, sizeof(certificate), (uint8_t*)privateKey, sizeof(privateKey));

//==============================================================================
// Constructor
//------------------------------------------------------------------------------
Kernel::WebserverServiceClass::WebserverServiceClass()
  : _secureServer(&cert, WEBSERVER_HTTPS_PORT, 4, 0)
  , _insecureServer(WEBSERVER_HTTP_PORT, 8, 0)
{
  registerService(Kernel::WebserverServiceClass::loop,(char*)"Webserver Service");
}

#warning https doesn't work in edge with ip, mbed throws error and hands up. Firefox seems to work now.


Kernel::WebserverServiceClass::~WebserverServiceClass()
{
  _secureServer.stop();
  _insecureServer.stop();

  if(httpResponseData)
    {free(httpResponseData);}

  Kernel::WifiServiceClass::getInstance()->deleteMdnsService(_mdnsHttpEntryNumber);
  Kernel::WifiServiceClass::getInstance()->deleteMdnsService(_mdnsHttpsEntryNumber);
  
  unregisterService();
  WEBSERVER_SERVICE_LOG("Webserver Service: Unregistered");
}


//==============================================================================
// Functions
//------------------------------------------------------------------------------
String Kernel::WebserverServiceClass::resolveMimeType(String file)
{
  if(file.endsWith(".js"))
    { return "text/javascript"; }
  else if(file.endsWith(".htm"))
    { return "text/html"; }
  else if(file.endsWith(".css"))
    { return "text/css"; }
  else if(file.endsWith(".css"))
    { return "text/css"; }
  else if(file.endsWith(".jpeg") || file.endsWith(".jpg"))
    { return "image/jpeg"; }
  else if(file.endsWith(".png"))
    { return "image/png"; }
  else if(file.endsWith(".jsn"))
    { return "application/json"; }
  else if(file.endsWith(".txt"))
    { return "text/plain"; }
  else if(file.endsWith(".ico"))
    { return "image/x-icon"; }
  else if(file.endsWith(".gif"))
    { return "image/gif"; }
  else
    { return "text/plain"; }
}


String Kernel::WebserverServiceClass::getRelativeRequestUrl(String url)
{
  String returnUrl = url;

  // Delete base URI from request url
  uint32_t baseUrlPosInRequest = returnUrl.indexOf(WEBSERVER_BASE_URI);
  returnUrl.remove(baseUrlPosInRequest, strlen(WEBSERVER_BASE_URI));
  if(returnUrl[0] != '/')
    { returnUrl = "/" + returnUrl; }

  return returnUrl;
}


bool Kernel::WebserverServiceClass::handlePageRedirect(String url, HTTPResponse *res)
{
  // Redirect base address or empty request to index page
  if(url.equals(WEBSERVER_BASE_URI) || (url.equals("/") && url.length() == 1))
  {
    res->setStatusCode(301);
    res->setHeader("Location", WEBSERVER_BASE_URI WEBSERVER_INDEX_PAGE);
    res->print("Redirecting...");
    WEBSERVER_SERVICE_LOG("Webserver Service: Redirecting request to index page");
    return true;
  }
  return false;
}


bool Kernel::WebserverServiceClass::tryServeFile(String filePath, HTTPResponse *res)
{
  File32 file = HalTWatch::getInstance()->sdCard.open(filePath, O_READ);
  if(!file)
    { return false; }

  res->setStatusCode(200);
  res->setHeader("Content-Type", resolveMimeType(filePath).c_str());
  res->setHeader("Cache-Control", "max-age");
  res->setHeader("Connection", "close");

  uint32_t fileSize = file.size();
  for(; fileSize > WEBSERVER_HTTP_RESPONSE_BUFFER_SIZE; fileSize -= WEBSERVER_HTTP_RESPONSE_BUFFER_SIZE)
  {
    uint32_t readByteCount = file.readBytes(&httpResponseData[0], WEBSERVER_HTTP_RESPONSE_BUFFER_SIZE);
    res->write(&httpResponseData[0], readByteCount);
  }
  file.readBytes(&httpResponseData[0], fileSize);
  res->write(&httpResponseData[0], fileSize);

  file.close();
  WEBSERVER_SERVICE_LOG("Webserver Service: File served");
  return true;
}


bool Kernel::WebserverServiceClass::tryServe404(HTTPResponse *res)
{
  res->setStatusCode(404);
  res->setHeader("Content-Type", "text/html");
  res->setHeader("Cache-Control", "max-age");

  File32 file404 = HalTWatch::getInstance()->sdCard.open(WEBSERVER_BASE_SD_PATH WEBSERVER_NOT_FOUND_PAGE, O_READ);
  if(!file404)
  {
    WEBSERVER_SERVICE_LOG("Webserver Service: 404 file not found");
    return false;
  }
  
  uint32_t fileSize = file404.size();
  for(; fileSize > WEBSERVER_HTTP_RESPONSE_BUFFER_SIZE; fileSize -= WEBSERVER_HTTP_RESPONSE_BUFFER_SIZE)
  {
    uint32_t readByteCount = file404.readBytes(&httpResponseData[0], WEBSERVER_HTTP_RESPONSE_BUFFER_SIZE);
    res->write(&httpResponseData[0], readByteCount);
  }
  file404.readBytes(&httpResponseData[0], fileSize);
  res->write(&httpResponseData[0], fileSize);

  file404.close();
  WEBSERVER_SERVICE_LOG("Webserver Service: 404 file served");
  return true;
}


void Kernel::WebserverServiceClass::handleFileRequest(HTTPRequest *req, HTTPResponse *res)
{
  String reqUrl = req->getRequestString().c_str();
  WEBSERVER_SERVICE_LOG("Webserver Service: Serving file %s", reqUrl.c_str());

  if(_instance->handlePageRedirect(reqUrl, res))
    { return; }

  if(_instance->tryServeFile(WEBSERVER_BASE_SD_PATH + getRelativeRequestUrl(reqUrl), res))
    { return; }

  if(_instance->tryServe404(res))
    { return; }
}


void Kernel::WebserverServiceClass::begin()
{
  httpResponseData = (uint8_t*) ps_malloc(WEBSERVER_HTTP_RESPONSE_BUFFER_SIZE);

  if(!httpResponseData)
  {
    WEBSERVER_SERVICE_LOG("Webserver Service: Failed allocating HTTP response buffer");
    return;
  }

  ResourceNode *nodeRoot = new ResourceNode("", "GET", &handleFileRequest);

  _secureServer.setDefaultNode(nodeRoot);
  _insecureServer.setDefaultNode(nodeRoot);

  _secureServer.start();
  _insecureServer.start();

  if (_secureServer.isRunning() && _insecureServer.isRunning())
  {
    WEBSERVER_SERVICE_LOG("Webserver Service: Started http on port %u and https on port %u", 
                                                        WEBSERVER_HTTP_PORT, WEBSERVER_HTTPS_PORT);
  }
    
  Kernel::WebserverServiceClass::getInstance()->_mdnsHttpEntryNumber 
      = Kernel::WifiServiceClass::getInstance()->addMdnsService("http", 
                                          "tcp", WEBSERVER_HTTP_PORT, "Info", "HTTP webserver for ESP32");
  
  Kernel::WebserverServiceClass::getInstance()->_mdnsHttpsEntryNumber 
      = Kernel::WifiServiceClass::getInstance()->addMdnsService("https", 
                                          "tcp", WEBSERVER_HTTPS_PORT, "Info", "HTTPS webserver for ESP32");
}


void Kernel::WebserverServiceClass::loop(void)
{
  _instance->_secureServer.loop();
  _instance->_insecureServer.loop();
}