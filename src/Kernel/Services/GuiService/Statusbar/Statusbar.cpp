// $Author: FKSN $
// $Change: $
// $DateTime: Friday October 15th 2021 $
//
// Creator: 
// Compiler: PlatformIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "Statusbar.hpp"
#include "../ui.h"
#include "HAL/HalTWatch.hpp"
#include "Kernel/PowerManager/PowerManager.hpp"
#include "Kernel/Kernel.hpp"
#include "Kernel/Services/BluetoothService/BluetoothService.hpp"
#include "Kernel/Services/VersionInfoService/VersionInfoService.hpp"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::GuiServiceClass::StatusbarClass *Kernel::GuiServiceClass::StatusbarClass::_instance = 0;                                  // Initialize the _instance with 0, important, that the getInstance() can create one

Kernel::PowerManagerClass *gStatusbar_PM = Kernel::PowerManagerClass::getInstance();                // Global Class for the power Manager
HalTWatch *gStatusbar_T_Watch = HalTWatch::getInstance();                               // Global Class for the HAL of the watch
Kernel *gStatusbar_Kernel = Kernel::getInstance();                                          // Global Class pointer to Kernel _instance

//==============================================================================
// Functions
//------------------------------------------------------------------------------

bool Kernel::GuiServiceClass::StatusbarClass::begin(void)
{
    return true;
}

void Kernel::GuiServiceClass::StatusbarClass::loop(void)
{
    static uint32_t second_old = 0;
    static uint32_t minute_old = 0;
    static uint32_t day_old = 0;
    DateTime ts;
    
    ts = gStatusbar_T_Watch->currentRtcTimestamp;                                                                          // Get actual time stamp

    if(ts.second() != second_old)                                                        // If needed update right now
    {
        second_old = ts.second();

        manageMinimizedSystemIcons();                                                                        // Update system icons in minimized view            

        //GUI_STB_LOG("Statusbar(GUI): Updating Statusbar second cycle data");
    }

    if(ts.minute() != minute_old)                                                        // If needed update right now
    {
        minute_old = ts.minute();

        GUI_STB_LOG("Statusbar(GUI): Updating Statusbar minute cycle data");
    }

    if(ts.day() != day_old)                                                        // If needed update right now
    {
        day_old = ts.day();
        GUI_STB_LOG("Statusbar(GUI): Updating Statusbar day cycle data");
    }
}

void Kernel::GuiServiceClass::StatusbarClass::manageMinimizedSystemIcons(void)
{
    //FIXME: move minimized icons in gui and keep only the maximized in statusbar
    updateBatteryIcon();                                          // Update battery level
    updateWifiIcon();                                             // Update WIFI icon
    updateLocationIcon();                                         // Update location icon
    updateBluetoothIcon();                                        // Update bluetooth icon
}   


void Kernel::GuiServiceClass::StatusbarClass::updateBatteryIcon(void)
{
    // Read actual battery level
    uint32_t battery = gStatusbar_T_Watch->power.getBattPercentage();

    // If no battery inserted, show error
    if(!gStatusbar_T_Watch->power.isBatteryConnect())
    {
        lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_error_png);
        return;
    }

    // If battery is loaded, show loading icon
    if(gStatusbar_T_Watch->power.isChargeing())
    {
        lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_charging_png);
        //GUI_STB_LOG("Statusbar: Battery inpower %2.2fmW",gStatusbar_T_Watch->power.getBattInpower());
        return;
    }

    // If else cases to select right image
    if(battery == 0){lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_0_png);}
    else if(battery == 1){lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_1_png);}
    else if(battery == 2){lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_2_png);}
    else if(battery == 3){lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_3_png);}
    else if(battery == 4){lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_4_png);}
    else if(battery == 5){lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_5_png);}
    else if(battery == 6){lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_6_png);}
    else if(battery == 7){lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_7_png);}
    else if(battery == 8){lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_8_png);}
    else if(battery == 9){lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_9_png);}
    else if(battery <= 15){lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_10_png);}
    else if(battery <= 25){lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_20_png);}
    else if(battery <= 35){lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_30_png);}
    else if(battery <= 45){lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_40_png);}
    else if(battery <= 55){lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_50_png);}
    else if(battery <= 65){lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_60_png);}
    else if(battery <= 75){lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_70_png);}
    else if(battery <= 85){lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_80_png);}
    else if(battery <= 95){lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_90_png);}
    else {lv_img_set_src(ui_mainImgBatteryMin, &ui_img_icons_mainiconsminimized_battery_batt_100_png);}
}

void Kernel::GuiServiceClass::StatusbarClass::updateWifiIcon(void)
{
    static bool toggle = false;

    // Big ICON on maximation
    if(gStatusbar_T_Watch->wifi->isConnected())                                                                // Update RSSI if connected
    {
        lv_label_set_text_fmt(ui_sbLabelWifiMax,"%s",gStatusbar_T_Watch->wifi->SSID().c_str());                // Update string in maximized view
    }
    else
    {
        lv_label_set_text(ui_sbLabelWifiMax,"WIFI");                                                           // Update string in maximized view
    }

    // Small ICON on minimization
    if(gStatusbar_PM->isReady(POWER_MANAGER_ESP_WIFI))
    {
        if (toggle == false)
        {
            toggle = true;
        }

        // Check if connected and reply with correct image
        if(!gStatusbar_T_Watch->wifi->isConnected() && !gStatusbar_PM->isActive(POWER_MANAGER_ESP_WIFI))
        {
            // Standby
            lv_img_set_src(ui_mainImgWifiMin, &ui_img_icons_mainiconsminimized_wifi_wifi_error_png);
        }
        else if(!gStatusbar_T_Watch->wifi->isConnected() && gStatusbar_PM->isActive(POWER_MANAGER_ESP_WIFI))
        {
            // Searching
            lv_img_set_src(ui_mainImgWifiMin, &ui_img_icons_mainiconsminimized_wifi_wifi_searching_png);
        }
        else
        {
            // Found
            int32_t rssi = gStatusbar_T_Watch->wifi->RSSI();
            if(rssi > -60){lv_img_set_src(ui_mainImgWifiMin, &ui_img_icons_mainiconsminimized_wifi_wifi_4_png);}
            else if(rssi > -70){lv_img_set_src(ui_mainImgWifiMin, &ui_img_icons_mainiconsminimized_wifi_wifi_3_png);}
            else if(rssi > -80){lv_img_set_src(ui_mainImgWifiMin, &ui_img_icons_mainiconsminimized_wifi_wifi_2_png);}
            else if(rssi > -90){lv_img_set_src(ui_mainImgWifiMin, &ui_img_icons_mainiconsminimized_wifi_wifi_1_png);}
            else {lv_img_set_src(ui_mainImgWifiMin, &ui_img_icons_mainiconsminimized_wifi_wifi_error_png);}
        }
    }
    else
    {
        if (toggle)
        {
            // If wifi not active, show deactivated icon
            lv_img_set_src(ui_mainImgWifiMin, &ui_img_icons_mainiconsminimized_wifi_wifideactivated_png);
            toggle = false;
        }
    }
}

void Kernel::GuiServiceClass::StatusbarClass::updateLocationIcon(void)
{
    static bool toggle = false;

    // Big ICON on maximation
    if(gStatusbar_PM->isReady(POWER_MANAGER_PER_GPS) && !(gStatusbar_PM->isActive(POWER_MANAGER_PER_GPS)))        // If GPS in standby
    {
        lv_label_set_text(ui_sbLabelLocationMax,"Standby");                                                          // Update string to standby
    }
    if(gStatusbar_PM->isReady(POWER_MANAGER_PER_GPS) && (gStatusbar_PM->isActive(POWER_MANAGER_PER_GPS)))         // If GPS active
    {
        // If gps is fixed, load position else 0
        if(gStatusbar_T_Watch->gps.fixedType.value() > gStatusbar_T_Watch->gps.fixedType.noFix)
        {
            lv_label_set_text_fmt(ui_sbLabelLocationMax, "%s", gStatusbar_T_Watch->gps.fixedType.value() == gStatusbar_T_Watch->gps.fixedType._2D?"2D":"3D");
        }
        else
        {
            lv_label_set_text(ui_sbLabelLocationMax, "Suchend");
        }
    }
    if((!gStatusbar_PM->isReady(POWER_MANAGER_PER_GPS)) && (!gStatusbar_PM->isActive(POWER_MANAGER_PER_GPS)))     // If GPS off
    {
        lv_label_set_text(ui_sbLabelLocationMax,"Standort");
    }

    // Small ICON on minimization
    if(gStatusbar_PM->isReady(POWER_MANAGER_PER_GPS))
    {
        if (toggle == false)
        {
            toggle = true;
        }

        // If at least a 2D fix is available
        if((gStatusbar_T_Watch->gps.fixedType.value() > gStatusbar_T_Watch->gps.fixedType.noFix) && gStatusbar_PM->isActive(POWER_MANAGER_PER_GPS))
        {
           lv_img_set_src(ui_mainImgLocationMin, &ui_img_icons_mainiconsminimized_location_location_on_png);
        }
        // as long no fix is available
        else if((gStatusbar_T_Watch->gps.fixedType.value() == gStatusbar_T_Watch->gps.fixedType.noFix) && gStatusbar_PM->isActive(POWER_MANAGER_PER_GPS))
        {
            lv_img_set_src(ui_mainImgLocationMin, &ui_img_icons_mainiconsminimized_location_location_nofix_png);
        }
        // if gps is not active at all, show that location is off
        else
        {
            lv_img_set_src(ui_mainImgLocationMin, &ui_img_icons_mainiconsminimized_location_location_off_png);
        }
    }
    else
    {
        if (toggle)
        {
            // If deactivated show, deactivated icon
            lv_img_set_src(ui_mainImgLocationMin, &ui_img_icons_mainiconsminimized_location_locactiondeactivated_png);
            toggle = false;
        }
    }
}

void Kernel::GuiServiceClass::StatusbarClass::updateBluetoothIcon(void)
{
    static bool toggle = false;

    // Big ICON on maximation
    // If Bluetooth is ready but not actively used
    if(gStatusbar_PM->isReady(POWER_MANAGER_ESP_BLUETOOTH) && !(gStatusbar_PM->isActive(POWER_MANAGER_ESP_BLUETOOTH)))        // If GPS in standby
    {
        lv_label_set_text(ui_sbLabelBluetoothMax,"Standby");                                                          // Update string to standby
    }
    // If Bluetooth is ready and used
    if(gStatusbar_PM->isReady(POWER_MANAGER_ESP_BLUETOOTH) && (gStatusbar_PM->isActive(POWER_MANAGER_ESP_BLUETOOTH)))         // If GPS active
    {
        String name;
        Kernel::BluetoothServiceClass::getInstance()->getConnectedRemoteName(name);
        lv_label_set_text_fmt(ui_sbLabelBluetoothMax,name.c_str());
    }
    if((!gStatusbar_PM->isReady(POWER_MANAGER_ESP_BLUETOOTH)) && (!gStatusbar_PM->isActive(POWER_MANAGER_ESP_BLUETOOTH)))     // If GPS off
    {
        lv_label_set_text(ui_sbLabelBluetoothMax,"Bluetooth");
    }


    // Small ICON on minimization
    if(gStatusbar_PM->isReady(POWER_MANAGER_ESP_BLUETOOTH))
    {
        if (toggle == false)
        {
            toggle = true;
        }

        // If bluetooth on and not actively used
        if(gStatusbar_PM->isReady(POWER_MANAGER_ESP_BLUETOOTH) && !gStatusbar_PM->isActive(POWER_MANAGER_ESP_BLUETOOTH))
        {
            lv_img_set_src(ui_mainImgBluetoothMin, &ui_img_icons_mainiconsminimized_bluetooth_bluetoothstandby_png);                     
        }
        // If active and connected
        else
        {
            lv_img_set_src(ui_mainImgBluetoothMin, &ui_img_icons_mainiconsminimized_bluetooth_bluetooth_png);            
        }
    }
    else
    {
        if (toggle)
        {
            // If Bluetooth off, show deactivated icon
            lv_img_set_src(ui_mainImgBluetoothMin, &ui_img_icons_mainiconsminimized_bluetooth_bluetoothoff_png);            
            toggle = false;        
        }
    }
}
