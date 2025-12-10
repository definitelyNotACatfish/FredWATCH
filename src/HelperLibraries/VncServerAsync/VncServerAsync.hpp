// This code origins from  https://github.com/hackffm/ESP32_VNCServer
// I cleaned up their spaghetti code and connected it to lvgl via mirror buffer
// See also https://datatracker.ietf.org/doc/html/rfc6143

#ifndef VNC_SERVER_ASYNC_H_
#define VNC_SERVER_ASYNC_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Arduino.h"
#include "WiFiClient.h"
#include "WiFiServer.h"
#include "hal/HalTWatch.hpp"


//==============================================================================
// Define
//------------------------------------------------------------------------------
#define VNC_SERVER_ASYNC_DEBUG                                                    // If uncommented, debug is used
// #define VNC_SERVER_ASYNC_DEBUG_EXTENDED                                           // If uncommented, extended debug is used

#define VNC_SERVER_DEFAULT_MEM_ALLOCATOR ps_malloc

#define SWAP16(x) ((((x) >> 8) & 0xff) | (((x) & 0xff) << 8))
#define SWAP32(val) ((((val) & 0xff000000) >> 24) | (((val) & 0x00ff0000) >>  8) | (((val) & 0x0000ff00) <<  8) | (((val) & 0x000000ff) << 24))

#ifdef VNC_SERVER_ASYNC_DEBUG
    #define VNC_SERVER_ASYNC_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define VNC_SERVER_ASYNC_FLUSH() LOG_FLUSH()
#else
    #define VNC_SERVER_ASYNC_LOG(fmt,...)
    #define VNC_SERVER_ASYNC_FLUSH()
#endif

#ifdef VNC_SERVER_ASYNC_DEBUG_EXTENDED
    #define VNC_SERVER_ASYNC_LOG_EXTENDED(fmt,...) (LOG(fmt,##__VA_ARGS__))
#else
    #define VNC_SERVER_ASYNC_LOG_EXTENDED(fmt,...)
#endif

//==============================================================================
// Variables
//------------------------------------------------------------------------------

//==============================================================================
// Class
//------------------------------------------------------------------------------
class VncServerAsync
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:

    struct serverInitStruct
    {
        uint16_t frameBufferWidth;
        uint16_t frameBufferHeight;
        uint8_t bitsPerPixel;
        uint8_t depth;
        uint8_t bigEndianFlag;
        uint8_t trueColorFlag;
        uint16_t redMax;
        uint16_t greenMax;
        uint16_t blueMax;
        uint8_t redShift;
        uint8_t greenShift;
        uint8_t blueShift;
        
        uint8_t padding0;
        uint8_t padding1;
        uint8_t padding2;

        uint32_t serverNameLength;
        char serverName[32];
    };

    union serverInitData
    {
        serverInitStruct serverInit;
        char serverInitAsArray[sizeof(serverInitStruct)];
    };

    struct pixel_format_s
    {
        uint8_t bitsperpixel;
        uint8_t depth;
        uint8_t bigendianflag;
        uint8_t truecolorflag;
        uint16_t redmax;
        uint16_t greenmax;
        uint16_t bluemax;
        uint8_t redshift;
        uint8_t greenshift;
        uint8_t blueshift;
    } _pixelformat;
    
    struct frame_buffer_update_request_s
    {
        uint8_t incremental;
        uint16_t x;
        uint16_t y;
        uint16_t width;
        uint16_t height;
    } _frameBufferUpdateRequest;
    
    struct key_event_s
    {
        uint8_t downflag;
        uint32_t key;
    };
    
    struct pointer_event_s 
    {
        uint8_t buttonmask;
        uint16_t x;
        uint16_t y;
    };

    enum _clientCommandsEnum {setPixelFormat=0, setEncodings=2, framebufferUpdateRequest=3, keyEvent=4, pointerevent=5, clientCutText=6};
    enum _vncServerStatemachineEnum {idle=0, clientHasConnected, startInit, handlingRequests, sessionFailed};
    uint8_t *_vncBuffer;
    uint32_t _vncServerStatemachine;
    WiFiServer _rawTcpServer;
    WiFiClient _connectedClient;
    uint16_t _windowHeight;
    uint16_t _windowWidth;
    String _serverName;
    uint16_t _port;
    bool _clientConnected;

    TaskHandle_t _loopTaskhandle;
    static void loop(void * parameter);


    void handleIdle(void);
    void handleClientConnected(void);
    void handleStartInit(void);
    serverInitStruct generateDefaultServerInitStructure(void);
    void handleClientRequests(void);

    void handleClientCutTextRequest(char data[]);
    void handlePointerEventRequest(char data[]);
    void handleKeyEventRequest(char data[]);
    void handleSetEncodingsRequest(char data[]);
    void handleSetPixelFormatRequest(char data[]);
    void handleFrameBufferUpdateRequest(char data[]);
    uint32_t FrameBufferUpdate(uint32_t x, uint32_t y, uint32_t w, uint32_t h);
    uint32_t generate8BitPerPixelFrame(uint16_t x, uint16_t y, uint16_t endX, uint16_t endY);
    uint32_t generate16BitPerPixelFrame(uint16_t x, uint16_t y, uint16_t endX, uint16_t endY);
    uint32_t generate32BitPerPixelFrame(uint16_t x, uint16_t y, uint16_t endX, uint16_t endY);
    
    uint32_t countSetBits(uint32_t value, uint32_t length);

    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    ~VncServerAsync();
    VncServerAsync(uint16_t port);

    struct pointer_event_s pointerEvent;
    struct key_event_s keyevent;
    void begin(String serverName, uint16_t height, uint16_t width);
    void end(void);
    bool clientConnected(){return _clientConnected;}
};


#endif // VNC_SERVER_ASYNC_H_ //