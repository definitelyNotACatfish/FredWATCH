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

#ifndef BLUETOOTH_SERVICE_H_
#define BLUETOOTH_SERVICE_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Kernel/Kernel.hpp"
#include "Kernel/Services/ServiceBaseClass.hpp"
#include "HAL/HalTWatch.hpp"

//==============================================================================
// Define
//------------------------------------------------------------------------------
#define BLUETOOTH_SERVICE_DEBUG                                                    // If uncommented, debug is used

#ifdef BLUETOOTH_SERVICE_DEBUG                                                     // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define BLUETOOTH_SERVICE_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define BLUETOOTH_SERVICE_FLUSH() LOG_FLUSH()
#else
    #define BLUETOOTH_SERVICE_LOG(fmt,...)
    #define BLUETOOTH_SERVICE_FLUSH()
#endif

#define BLUETOOTH_JSON        (char*)"/system/services/bluetoth/bluetoth.jsn"             // Path to bluetooth setings
#define BLUETOOTH_JSON_SIZE   1000                                                        // JSON Size

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class Kernel::BluetoothServiceClass : private Kernel::ServiceBaseClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static class Kernel::BluetoothServiceClass *_instance;                     // Instance of class
    BluetoothServiceClass();                                     				// Constructor

    static void loop(void);                                                    // loopCounter the service
        
    bool _connectable = false;
    bool _discoverable = false;
    String _name;

    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    BluetoothServiceClass(BluetoothServiceClass const&) = delete;       // We don't want Constructor outside
    void operator=(BluetoothServiceClass const&) = delete;                // We don't want new accessible
    static class Kernel::BluetoothServiceClass *getInstance()             // Get the current _instance
    {
        if (!_instance)
            _instance = new Kernel::BluetoothServiceClass();
        return _instance;
    }

    ~BluetoothServiceClass();                                           // Deconstructor

    bool activate(void);                                                // Start Bluetooth
    bool deactivate(void);                                              // Stop Bluetooth
    bool getConnectedRemoteName(String &name);                          // Returns name of connected remote device. True if it worked
    void begin();                                                       // Begin
};




#endif // BLUETOOTH_SERVICE_H_ //


