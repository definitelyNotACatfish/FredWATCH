//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of BluetoothServiceClass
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


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "BluetoothService.hpp"
#include "ArduinoJson.h"
#include "HelperLibraries/JsonLoader/JsonLoader.hpp"
#include <esp_gap_bt_api.h>
#include <BLEDevice.h>


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::BluetoothServiceClass *Kernel::BluetoothServiceClass::_instance = 0;              // Instance to 0

// #define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
// #define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"
// BLEServer *pServer;
// BLEService *pService;
// BLECharacteristic *pCharacteristic;
// BLEAdvertising *pAdvertising;
// //Setup callbacks onConnect and onDisconnect
// class MyServerCallbacks: public BLEServerCallbacks {
//   void onConnect(BLEServer* pServer1) {
//     std::map<uint16_t, conn_status_t> connectedDevices = pServer1->getPeerDevices(true);
//     BLEClient *device = (BLEClient *)(connectedDevices[0].peer_device); 
//     BLEAddress addr = device->getPeerAddress();
    
//     BLUETOOTH_SERVICE_LOG("Bluetooth Service: client %s connected",addr.toString().c_str());
//   };
//   void onDisconnect(BLEServer* pServer1) {
//     BLEDevice::startAdvertising();
//     BLUETOOTH_SERVICE_LOG("Bluetooth Service: disconnected, start advertising");
//   }
// };

// bool nameReady = false;
// String _name = "";
// static void gapReadName(esp_bt_gap_cb_event_t event, esp_bt_gap_cb_param_t *param)
// {
//   switch(event)
//   {
//     //Once the broadcast information is found, ESP_BT_GAP_DISC_RES_EVT is triggered. Then the device is connected.
//     case ESP_BT_GAP_READ_REMOTE_NAME_EVT:
//       _name = (char*) param->read_rmt_name.rmt_name;
//       nameReady = true;

//     BLUETOOTH_SERVICE_LOG("Bluetooth Service: Name CB: %s", _name.c_str());
//     BLUETOOTH_SERVICE_FLUSH();

//     break;

//     default:
//     break;
//   }
// }


//==============================================================================
// Constructor
//------------------------------------------------------------------------------
Kernel::BluetoothServiceClass::BluetoothServiceClass()
{
  registerService(Kernel::BluetoothServiceClass::loop,(char*)"Basic Bluetooth handler");
}

Kernel::BluetoothServiceClass::~BluetoothServiceClass()
{
  unregisterService();
  BLUETOOTH_SERVICE_LOG("Bluetooth Service: Unregistered");
}

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void Kernel::BluetoothServiceClass::begin()
{
  DynamicJsonDocument config(BLUETOOTH_JSON_SIZE);
  JsonLoader bluetoothServiceJsonLoader;                                                    // Get _instance of json loader

  // Load JSON return false if error occured
  if(!bluetoothServiceJsonLoader.load(BLUETOOTH_JSON,config))
  {
    BLUETOOTH_SERVICE_LOG("Bluetooth Service: JSON loading failed");  
    return;
  }

  Kernel::BluetoothServiceClass::getInstance()->_name = config["device_name"]|HAL_WATCH_DEFAULT_NAME;       // Copy name from file or use default if not available
  Kernel::BluetoothServiceClass::getInstance()->_connectable = config["connectable"]|false;            // is connectable                                                                                       // is watch connectable
  Kernel::BluetoothServiceClass::getInstance()->_discoverable = config["discoverable"]|false;          // is watch discoverable

  // Deallocate json loader
  bluetoothServiceJsonLoader.unload();

  BLUETOOTH_SERVICE_LOG("Bluetooth Service: BLE name: %s connectable: %s, discoverable %s",
    Kernel::BluetoothServiceClass::getInstance()->_name.c_str(),
    Kernel::BluetoothServiceClass::getInstance()->_connectable?"true":"false",
    Kernel::BluetoothServiceClass::getInstance()->_discoverable?"true":"false");
}


void Kernel::BluetoothServiceClass::loop(void)
{
}

//////////////////////////////////////////////
// Bluetooth
//////////////////////////////////////////////
bool Kernel::BluetoothServiceClass::activate(void)
{  
  BLEDevice::init(_name.c_str());                                                                                             // Init BLE with Hostname

  if(_connectable && _discoverable){esp_bt_gap_set_scan_mode(ESP_BT_CONNECTABLE,ESP_BT_GENERAL_DISCOVERABLE);}                // Make watch compleatly visible
  else if(_connectable && !_discoverable){esp_bt_gap_set_scan_mode(ESP_BT_CONNECTABLE,ESP_BT_NON_DISCOVERABLE);}              // Make watch only connectable
  else if(!_connectable && _discoverable){esp_bt_gap_set_scan_mode(ESP_BT_NON_CONNECTABLE,ESP_BT_GENERAL_DISCOVERABLE);}      // Make watch only discoverable
  else {esp_bt_gap_set_scan_mode(ESP_BT_NON_CONNECTABLE,ESP_BT_NON_DISCOVERABLE);}                                            // Watch is not visible at all

  // // Create ble server
  // pServer = BLEDevice::createServer();

  // // esp_bt_gap_register_callback(gapReadName);

  // pServer = BLEDevice::createServer();
  // pServer->setCallbacks(new MyServerCallbacks());

  // pService = pServer->createService(SERVICE_UUID);
  // pCharacteristic = pService->createCharacteristic(
  //                                        CHARACTERISTIC_UUID,
  //                                        BLECharacteristic::PROPERTY_READ |
  //                                        BLECharacteristic::PROPERTY_WRITE
  //                                      );

  // pCharacteristic->setValue("Hello World says Neil");
  // pService->start();
  // pAdvertising = pServer->getAdvertising();  // this still is working for backward compatibility
  // pAdvertising->addServiceUUID(SERVICE_UUID);
  // pAdvertising->setScanResponse(true);
  // pAdvertising->setMinPreferred(0x06);  // functions that help with iPhone connections issue
  // pAdvertising->setMinPreferred(0x12);
  // pServer->getAdvertising()->start();

  return true;
}

bool Kernel::BluetoothServiceClass::deactivate(void)
{   
  // No memory release here. Docu claims if I release, I can no longer enable Bluetooth after an deactivation during one boot-up cycle
  BLEDevice::deinit(false);                                                                                                              // Deinit, do release memory
  return true;
}

bool Kernel::BluetoothServiceClass::getConnectedRemoteName(String &name)
{
  name = "Not Implemented";
  return false;

  // //FIXME: Does not work currently, because I cant connect to ESP, also i need an _instance of BLEdevice as it seems

  // // Get list of current connected devices
  // std::map<uint16_t, conn_status_t> connectedDevices = pServer->getPeerDevices(true);

  // BLUETOOTH_SERVICE_LOG("Bluetooth Service: Number of connected devices %u", connectedDevices.size());

  // // If no devices connected
  // if(connectedDevices.size() == 0)
  // {
  //   name = "Not connected";
  //   return false;
  // }

  // BLUETOOTH_SERVICE_LOG("con: %s, mtu %u", connectedDevices[0].connected?"true":"false",connectedDevices[0].mtu);

  // BLEClient *device = (BLEClient *)(connectedDevices[0].peer_device); 
  // BLEAddress addr = device->getPeerAddress();

  // BLUETOOTH_SERVICE_LOG("Bluetooth Service: Address of first connected device: %s", addr.toString().c_str());

  // // Not getting right address stop here
  // return false;


  // nameReady = false;
  // if(ESP_OK != esp_bt_gap_read_remote_name((uint8_t *)addr.getNative()))
  // {
  //   name = "BLE Error";
  //   return false;
  // }
  // while(!nameReady){};

  // name = _name;

  return true;
}
