// This code origins from  https://github.com/hackffm/ESP32_VNCServer
// I cleaned up their spaghetti code and connected it to lvgl via mirror buffer
// See also https://datatracker.ietf.org/doc/html/rfc6143

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "VncServerAsync.hpp"
#include "esp_task_wdt.h"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Constructor
//------------------------------------------------------------------------------
VncServerAsync::VncServerAsync(uint16_t port) 
  : _rawTcpServer(port)
  , _port(port)
{
}

VncServerAsync::~VncServerAsync()
{
  end();
}


//==============================================================================
// Functions
//------------------------------------------------------------------------------
void VncServerAsync::begin(String serverName, uint16_t height, uint16_t width)
{  
  _serverName = serverName;
  _windowHeight = height;
  _windowWidth = width;
  _clientConnected = false;
  _vncServerStatemachine = idle;

  _vncBuffer = (uint8_t*) VNC_SERVER_DEFAULT_MEM_ALLOCATOR(height * width * 4 + 16);
  
  _rawTcpServer = WiFiServer(_port);
  _rawTcpServer.setNoDelay(true);
  _rawTcpServer.begin();
  xTaskCreatePinnedToCore(this->loop, "VNC Server", 4096, this, 3, &_loopTaskhandle, tskNO_AFFINITY);
  VNC_SERVER_ASYNC_LOG("VNC Server: begin on port %u, h %u px, w %u px", _port, _windowHeight, _windowWidth);
}


void VncServerAsync::end(void)
{
  _rawTcpServer.end();

  if(_vncBuffer)
    { free(_vncBuffer); }
}


void VncServerAsync::loop(void * parameter)
{
  VncServerAsync *lThis = (VncServerAsync*) parameter;

  while(true)
  {
    #ifdef VNC_SERVER_ASYNC_DEBUG_EXTENDED
      static uint32_t counter=0;
      if(counter++ >= 4000)
      {
        counter=0;
        VNC_SERVER_ASYNC_LOG("VNC Server: Stack has %u bytes left", uxTaskGetStackHighWaterMark(NULL));
        VNC_SERVER_ASYNC_FLUSH();
      }
    #endif

    switch (lThis->_vncServerStatemachine)
    {
      default:
      case idle:
        lThis->handleIdle();
        break;

      case clientHasConnected:
        lThis->handleClientConnected();
        break;

      case startInit:
        lThis->handleStartInit();
        break;

      case handlingRequests:
        lThis->_clientConnected = true;
        lThis->handleClientRequests();        
        break;

      case sessionFailed:
        lThis->_clientConnected = false;
        lThis->_connectedClient.stop();
        lThis->_vncServerStatemachine = idle;
        break;
    }

    vTaskDelay(1 / portTICK_PERIOD_MS);
  }

  vTaskDelete(NULL);
}


void VncServerAsync::handleIdle(void)
{
  // Mandatory to avoid taking up to much time and the system / other tasks may panic
  if(!WiFi.isConnected())
    { return; }

  _connectedClient = _rawTcpServer.available();
  if (_connectedClient.connected()) 
  {
    _connectedClient.print("RFB 003.008\n");
    _vncServerStatemachine = clientHasConnected;
    VNC_SERVER_ASYNC_LOG("VNC Server: Client connected");
  }
}


uint32_t VncServerAsync::FrameBufferUpdate(uint32_t x, uint32_t y, uint32_t w, uint32_t h)
{
  uint32_t endY = h - y;
  uint32_t endX = w - x;

  _vncBuffer[0] = 0; // message type
  _vncBuffer[1] = 0; // padding
  _vncBuffer[2] = 0;  _vncBuffer[3] = 1; // 1 rectangle

  _vncBuffer[4] = (x >> 8) & 0xff; _vncBuffer[5] = x & 0xff;
  _vncBuffer[6] = (y >> 8) & 0xff; _vncBuffer[7] = y & 0xff;

  _vncBuffer[8] = (w >> 8) & 0xff; _vncBuffer[9] = w & 0xff;
  _vncBuffer[10] = (h >> 8) & 0xff; _vncBuffer[11] = h & 0xff;

  // raw encoding
  _vncBuffer[12] = _vncBuffer[13] = _vncBuffer[14] = _vncBuffer[15] = 0; 

  switch (_pixelformat.bitsperpixel)
  {
    case 8:
      return generate8BitPerPixelFrame(x, y, endX, endY);
    
    case 16:
      return generate16BitPerPixelFrame(x, y, endX, endY);

    case 32:
      return generate32BitPerPixelFrame(x, y, endX, endY);

    default:
      VNC_SERVER_ASYNC_LOG("VNC Server: _pixelformat.bitsperpixel=%u not supported", _pixelformat.bitsperpixel);
      return 0;
  }
}


uint32_t VncServerAsync::generate8BitPerPixelFrame(uint16_t x, uint16_t y, uint16_t endX, uint16_t endY)
{
  uint32_t bufferOffset = 16;
  lv_color_t tmp;
  uint32_t positionInScreenMirrorData = 0;

  for(uint32_t iy = y; iy < endY; iy++) 
  {
    positionInScreenMirrorData = ((iy + y) * _windowWidth + x);
    for(uint32_t ix = x; ix < endX; ix++, positionInScreenMirrorData++, bufferOffset++)
    {
      tmp = LvglInitClass::getInstance()->screenMirrorData[positionInScreenMirrorData];

      // Normalize RGB565 to RGB888
      uint8_t red = tmp.ch.red << 3;
      uint8_t green = ((tmp.ch.green_h<<3)|tmp.ch.green_l) << 2;
      uint8_t blue = tmp.ch.blue << 3;

      _vncBuffer[bufferOffset] = (((red >> (8 - countSetBits(_pixelformat.redmax, 8))) & _pixelformat.redmax) << _pixelformat.redshift) 
                                | (((green >> (8 - countSetBits(_pixelformat.greenmax, 8))) & _pixelformat.greenmax) << _pixelformat.greenshift)
                                | (((blue >> (8 - countSetBits(_pixelformat.bluemax, 8))) & _pixelformat.bluemax) << _pixelformat.blueshift);
    }
  }

  return bufferOffset;
}


uint32_t VncServerAsync::countSetBits(uint32_t value, uint32_t length)
{
  uint32_t result = 0;
  for(uint32_t t=0; t < length; t++)
  {
    if(value & 0x01)
      { result++; }
    value >>= 1;
  }
  return result;
}


uint32_t VncServerAsync::generate16BitPerPixelFrame(uint16_t x, uint16_t y, uint16_t endX, uint16_t endY)
{
  uint32_t bufferOffset = 16;
  lv_color_t tmp;
  uint32_t positionInScreenMirrorData = 0;

  for(uint32_t iy = y; iy < endY; iy++) 
  {
    positionInScreenMirrorData = ((iy + y) * _windowWidth + x);
    for(uint32_t ix = x; ix < endX; ix++, positionInScreenMirrorData++, bufferOffset+=2)
    {
      // Build RGB565 (System is LSB first!)
      tmp = LvglInitClass::getInstance()->screenMirrorData[positionInScreenMirrorData];

      if(_pixelformat.bigendianflag)
      {
        _vncBuffer[bufferOffset] = tmp.full & 0xff;
        _vncBuffer[bufferOffset+1] = (tmp.full >> 8) & 0xff;
      } 
      else
      {
        _vncBuffer[bufferOffset] = (tmp.full >> 8) & 0xff;
        _vncBuffer[bufferOffset+1] = tmp.full & 0xff;
      }
    }
  }

  return bufferOffset;
}


uint32_t VncServerAsync::generate32BitPerPixelFrame(uint16_t x, uint16_t y, uint16_t endX, uint16_t endY)
{
  uint32_t bufferOffset = 16;
  lv_color_t tmp;
  uint32_t positionInScreenMirrorData = 0;

  for(uint32_t iy = y; iy < endY; iy++) 
  {
    positionInScreenMirrorData = ((iy + y) * _windowWidth + x);
    for(uint32_t ix = x; ix < endX; ix++, positionInScreenMirrorData++, bufferOffset+=4)
    {
      // Build RGB565 (System is LSB first!)
      tmp = LvglInitClass::getInstance()->screenMirrorData[positionInScreenMirrorData];

      if(_pixelformat.bigendianflag)
      {
        _vncBuffer[bufferOffset] = 0;
        _vncBuffer[bufferOffset+1] = tmp.ch.red<<3;   
        _vncBuffer[bufferOffset+2] = ((tmp.ch.green_h<<3)|tmp.ch.green_l)<<2;
        _vncBuffer[bufferOffset+3] = tmp.ch.blue<<3; 
      } 
      else 
      {
        _vncBuffer[bufferOffset] = tmp.ch.blue<<3;
        _vncBuffer[bufferOffset+1] = ((tmp.ch.green_h<<3)|tmp.ch.green_l)<<2;
        _vncBuffer[bufferOffset+2] = tmp.ch.red<<3;   
        _vncBuffer[bufferOffset+3] = 0;
      }
    }
  }

  return bufferOffset;
}


void VncServerAsync::handleClientConnected(void)
{
  if(!_connectedClient.connected())
  {
    _vncServerStatemachine = idle;
    VNC_SERVER_ASYNC_LOG("VNC Server: Client disconnected in handleClientConnected");
    return;
  }
  
  if(_connectedClient.connected() && _connectedClient.available())
  {
    // Read the first line of HTTP request
    String req = _connectedClient.readStringUntil('\r');
    if(!req.startsWith("RFB "))
    {
      _vncServerStatemachine = sessionFailed;
      VNC_SERVER_ASYNC_LOG("VNC Server: No RFB received");
      return;
    }
    _vncServerStatemachine = startInit;
  }
}


void VncServerAsync::handleStartInit(void)
{
  serverInitData serverInitDataConverter;
  char data[128];
  uint32_t len = 0;

  if(!_connectedClient.connected())
  {
    _vncServerStatemachine = sessionFailed;
    VNC_SERVER_ASYNC_LOG("VNC Server: Client disconnected in handleStartInit");
    return;
  }
  
  data[0] = 1; data[1] = 1;
  _connectedClient.write(data, 2); 
  uint32_t startInitTimeout = 0;
  while(_connectedClient.connected() && !_connectedClient.available())
  {
      vTaskDelay( 1 / portTICK_PERIOD_MS);
      if(startInitTimeout >= 7999)
      {
        _vncServerStatemachine = sessionFailed;
        VNC_SERVER_ASYNC_LOG("VNC Server: Client did not send data in time in handleStartInit");
        return;
      }
      startInitTimeout++;
  }
  
  len = _connectedClient.readBytes(data, 16);
  if((len != 1) || (data[0]!=1))
  { 
    _vncServerStatemachine = sessionFailed;
    VNC_SERVER_ASYNC_LOG("VNC Server: No valid init data from client received");
    return;
  }

  data[0] = 0; data[1] = 0; data[2] = 0; data[3] = 0;
  _connectedClient.write(data, 4);
  startInitTimeout = 0;
  while(_connectedClient.connected() && !_connectedClient.available())
  {
    vTaskDelay(1 / portTICK_PERIOD_MS);
    if(startInitTimeout >= 7999)
    {
      _vncServerStatemachine = sessionFailed;
      VNC_SERVER_ASYNC_LOG("VNC Server: Client did not send data in time in handleStartInit");
      return;
    }
    startInitTimeout++;
  }
  
  len = _connectedClient.readBytes(data, 128);
  if(len != 1)
  {
    _vncServerStatemachine = sessionFailed; 
    VNC_SERVER_ASYNC_LOG("VNC Server: No valid init data from client received 1");
    return;
  }

  serverInitDataConverter.serverInit = generateDefaultServerInitStructure();
  _connectedClient.write(&serverInitDataConverter.serverInitAsArray[0], 24 + SWAP32(serverInitDataConverter.serverInit.serverNameLength));
  _vncServerStatemachine = handlingRequests;
}


VncServerAsync::serverInitStruct VncServerAsync::generateDefaultServerInitStructure(void)
{
  serverInitStruct serverInit;

   // Default is 16 bit RGB565
  _pixelformat.bigendianflag = 0;
  _pixelformat.truecolorflag = 1;
  _pixelformat.bitsperpixel = 16; 
  _pixelformat.depth = 16; 
  _pixelformat.redmax = 0b11111; 
  _pixelformat.greenmax = 0b111111;
  _pixelformat.bluemax = 0b11111;
  _pixelformat.redshift = 11;
  _pixelformat.greenshift = 5;
  _pixelformat.blueshift = 0;

  serverInit.frameBufferWidth = SWAP16(_windowWidth); 
  serverInit.frameBufferHeight = SWAP16(_windowHeight);
  serverInit.bigEndianFlag = _pixelformat.bigendianflag;
  serverInit.trueColorFlag = _pixelformat.truecolorflag;
  serverInit.bitsPerPixel = _pixelformat.bitsperpixel; 
  serverInit.depth = _pixelformat.depth; 
  serverInit.redMax = SWAP16(_pixelformat.redmax); 
  serverInit.greenMax = SWAP16(_pixelformat.greenmax);
  serverInit.blueMax = SWAP16(_pixelformat.bluemax); 
  serverInit.redShift = _pixelformat.redshift;
  serverInit.greenShift = _pixelformat.greenshift;
  serverInit.blueShift = _pixelformat.blueshift;
  serverInit.padding0 = serverInit.padding1 = serverInit.padding2 = 0;
  serverInit.serverNameLength = SWAP32(_serverName.length() > 31 ? 32 : _serverName.length()+1);  
  
  memset(&serverInit.serverName[0], 0, sizeof(serverInit.serverName));
  strncpy(&serverInit.serverName[0], _serverName.c_str(), sizeof(serverInit.serverName)-1);

  return serverInit;
}


void VncServerAsync::handleClientRequests(void)
{
  char clientRequestData[128];

  if(!_connectedClient.connected())
  {
    _vncServerStatemachine = sessionFailed;
    VNC_SERVER_ASYNC_LOG("VNC Server: Client disconnected in handleClientRequests");
    return;
  }

  if(!_connectedClient.available())
    { return; }
  
  clientRequestData[0] = _connectedClient.read();

  switch(clientRequestData[0])
  {
    case setPixelFormat:
      handleSetPixelFormatRequest(&clientRequestData[0]);
      break;

    case setEncodings:
      handleSetEncodingsRequest(&clientRequestData[0]);
      break;    

    case framebufferUpdateRequest:
      handleFrameBufferUpdateRequest(&clientRequestData[0]);
      break;  

    case keyEvent:
      handleKeyEventRequest(&clientRequestData[0]);
      break;   

    case pointerevent:
      handlePointerEventRequest(&clientRequestData[0]);
      break;   

    case clientCutText:
      handleClientCutTextRequest(&clientRequestData[0]);
      break;                                                            
  }
}


void VncServerAsync::handleFrameBufferUpdateRequest(char data[])
{
  uint32_t sendLen = 0;

  if(_connectedClient.readBytes(&data[1], 9) != 9)
  {
    VNC_SERVER_ASYNC_LOG("VNC Server: Invalid FramebufferUpdateRequest.");
    return;
  }

  _frameBufferUpdateRequest.incremental = data[1];
  _frameBufferUpdateRequest.x = ((uint16_t)data[2]<<8) | (uint16_t)data[3];
  _frameBufferUpdateRequest.y = ((uint16_t)data[4]<<8) | (uint16_t)data[5];
  _frameBufferUpdateRequest.width = ((uint16_t)data[6]<<8) | (uint16_t)data[7];
  _frameBufferUpdateRequest.height = ((uint16_t)data[8]<<8) | (uint16_t)data[9];

  VNC_SERVER_ASYNC_LOG_EXTENDED("VNC Server: Incremental: %u, X: %u, Y: %u, Width: %u, Height: %u", 
                          _frameBufferUpdateRequest.incremental, _frameBufferUpdateRequest.x, 
                          _frameBufferUpdateRequest.y, _frameBufferUpdateRequest.width, _frameBufferUpdateRequest.height);

  sendLen = FrameBufferUpdate(_frameBufferUpdateRequest.x, _frameBufferUpdateRequest.y, _frameBufferUpdateRequest.width, _frameBufferUpdateRequest.height);
  if(sendLen) 
    { _connectedClient.write(_vncBuffer, sendLen); }
}


void VncServerAsync::handleClientCutTextRequest(char data[])
{
  if(_connectedClient.readBytes(&data[1], 7) != 7)
  {
    VNC_SERVER_ASYNC_LOG("VNC Server: Invalid ClientCutText");
    return;
  }
}


void VncServerAsync::handlePointerEventRequest(char data[])
{
  if(_connectedClient.readBytes(&data[1], 5) != 5)
  {
    VNC_SERVER_ASYNC_LOG("VNC Server: Invalid _pointerevent");
    return;
  }
  
  pointerEvent.buttonmask = data[1];
  pointerEvent.x = ((uint16_t)data[2]<<8) | (uint16_t)data[3];
  pointerEvent.y = ((uint16_t)data[4]<<8) | (uint16_t)data[5];

  VNC_SERVER_ASYNC_LOG_EXTENDED("VNC Server: Input x %u y %u, button %u", pointerEvent.x, pointerEvent.y, pointerEvent.buttonmask);
}


void VncServerAsync::handleKeyEventRequest(char data[])
{
  if(_connectedClient.readBytes(&data[1], 7) != 7)
  {
    VNC_SERVER_ASYNC_LOG("VNC Server: Invalid _keyevent");
    return;
  }

  keyevent.downflag = data[1];
  keyevent.key = ((uint32_t)data[4]<<24) | ((uint32_t)data[5]<<16) | ((uint32_t)data[6]<<8) | ((uint32_t)data[7]);
  
  VNC_SERVER_ASYNC_LOG("VNC Server: Downflag: %u, Key: %04x", keyevent.downflag, keyevent.key);
}


void VncServerAsync::handleSetEncodingsRequest(char data[])
{
  uint32_t len = _connectedClient.readBytes(&data[1], 3);
  uint16_t count = data[2]<<8 | data[3];

  if(count == 0 || len != 3)
  {
    VNC_SERVER_ASYNC_LOG("VNC Server: Invalid SetEncodings");
    return;
  }
  
  for(int i=0; i < count; i++)
  {
    len = _connectedClient.readBytes(data, 4);
    // uint32_t data32 = ((uint32_t)data[0]<<24) | ((uint32_t)data[1]<<16) | ((uint32_t)data[2]<<8) | ((uint32_t)data[3]);               
    // Server allways use raw and every client must support raw, so no need to change currently
  }
}


void VncServerAsync::handleSetPixelFormatRequest(char data[])
{
  if(_connectedClient.readBytes(&data[1], 3+16) != 19)
  { 
    VNC_SERVER_ASYNC_LOG("VNC Server: Invalid SetPixelFormat");
    return;
  }

  _pixelformat.bitsperpixel = data[4];
  _pixelformat.depth = data[5];
  _pixelformat.bigendianflag = data[6];
  _pixelformat.truecolorflag = data[7];
  _pixelformat.redmax   = ((uint16_t)data[8]<<8) | (uint16_t)data[9];
  _pixelformat.greenmax = ((uint16_t)data[10]<<8) | (uint16_t)data[11];
  _pixelformat.bluemax  = ((uint16_t)data[12]<<8) | (uint16_t)data[13];
  _pixelformat.redshift = data[14];
  _pixelformat.greenshift = data[15];
  _pixelformat.blueshift = data[16];
  VNC_SERVER_ASYNC_LOG("VNC Server: SetPixelFormatRequest:\nBitPerPixel: %u, Depth: %u, BigEndian: %u, TrueColor: %u", 
                        _pixelformat.bitsperpixel, _pixelformat.depth, _pixelformat.bigendianflag, _pixelformat.truecolorflag);
  VNC_SERVER_ASYNC_LOG("RedMax: %u, GreenMax: %u, BlueMax: %u", 
                        _pixelformat.redmax, _pixelformat.greenmax, _pixelformat.bluemax); 
  VNC_SERVER_ASYNC_LOG("RedShift: %u, GreenShift: %u, BlueShift: %u", 
                        _pixelformat.redshift, _pixelformat.greenshift, _pixelformat.blueshift);
}

