//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "VncServerAsyncService.hpp"
#include "HelperLibraries/VncServerAsync/VncServerAsync.hpp"
#include "Kernel/Services/WifiService/WifiService.hpp"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::VncServerAsyncServiceClass *Kernel::VncServerAsyncServiceClass::_instance = 0;

lv_indev_drv_t _lvVirtualMouse;
VncServerAsync vncServer(VNC_SERVER_PORT);


//==============================================================================
// Constructor
//------------------------------------------------------------------------------
Kernel::VncServerAsyncServiceClass::VncServerAsyncServiceClass()
{
  registerService((void (*)())loop,(char*)"VNC Server");
}

Kernel::VncServerAsyncServiceClass::~VncServerAsyncServiceClass()
{
  Kernel::WifiServiceClass::getInstance()->deleteMdnsService(_mdnsEntryNumber);
  unregisterService();
  VNC_SERVER_SERVICE_LOG("VNC Server: Unregistered");
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void Kernel::VncServerAsyncServiceClass::begin(void)
{  
  vncServer.begin(Kernel::WifiServiceClass::getInstance()->Hostname(), 
                    VNC_SERVER_SCREEN_HEIGHT_IN_PX, 
                    VNC_SERVER_SCREEN_WIDTH_IN_PX);
  
  _mdnsEntryNumber = Kernel::WifiServiceClass::getInstance()->addMdnsService("vnc-server", "tcp", VNC_SERVER_PORT, "Info", "VNC Server for ESP32");

  lv_indev_drv_init(&_lvVirtualMouse);
  _lvVirtualMouse.type = LV_INDEV_TYPE_POINTER;
  _lvVirtualMouse.read_cb = wrapVncServerMouseInput;
  _registeredMouseDriver = lv_indev_drv_register(&_lvVirtualMouse);
  _toggleMousePointerEnabled = false;

  LV_IMG_DECLARE(mouseCursor);
  lv_obj_t *cursor_img = lv_img_create(lv_scr_act());
  lv_img_set_src(cursor_img, &mouseCursor);
  lv_indev_set_cursor(_instance->_registeredMouseDriver, cursor_img);
  lv_obj_add_flag(_instance->_registeredMouseDriver->cursor, LV_OBJ_FLAG_HIDDEN);
    
  VNC_SERVER_SERVICE_LOG("VNC Server Service: begin on port %u", VNC_SERVER_PORT);
}


void Kernel::VncServerAsyncServiceClass::loop(void)
{
  if(vncServer.clientConnected() && !_instance->_toggleMousePointerEnabled)
  {
    lv_indev_enable(_instance->_registeredMouseDriver, true);
    lv_obj_clear_flag(_instance->_registeredMouseDriver->cursor, LV_OBJ_FLAG_HIDDEN);
    _instance->_toggleMousePointerEnabled = true;
  }
  
  if(!vncServer.clientConnected() && _instance->_toggleMousePointerEnabled)
  {
    lv_indev_enable(_instance->_registeredMouseDriver, false);
    lv_obj_add_flag(_instance->_registeredMouseDriver->cursor, LV_OBJ_FLAG_HIDDEN);
    _instance->_toggleMousePointerEnabled = false;
  }
}


void Kernel::VncServerAsyncServiceClass::wrapVncServerMouseInput(lv_indev_drv_t * indev_driver, lv_indev_data_t * data)
{
  if(!(vncServer.pointerEvent.buttonmask & 0x01))
  {
    data->state = LV_INDEV_STATE_REL;
    return;
  }

  data->state = LV_INDEV_STATE_PR;
  data->point.x = vncServer.pointerEvent.x;
  data->point.y = vncServer.pointerEvent.y;
}