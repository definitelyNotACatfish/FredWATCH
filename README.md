# Table of content
- [Table of content](#table-of-content)
- [Introduction](#introduction)
- [Hardware](#hardware)
- [Installation / Build](#installation--build)
- [First impressions](#first-impressions)
- [Debugging / Testing](#debugging--testing)
- [Functional concept](#functional-concept)
  - [Program flow](#program-flow)
    - [Setup()](#setup)
    - [Loop()](#loop)
  - [Custom panic handler](#custom-panic-handler)
  - [HAL](#hal)
  - [Kernel](#kernel)
    - [Power Manager](#power-manager)
    - [Display rendering](#display-rendering)
    - [Services](#services)
      - [Basic Wifi handler](#basic-wifi-handler)
      - [Basic Bluetooth handler](#basic-bluetooth-handler)
      - [FTP server](#ftp-server)
      - [Firmware OTA update server](#firmware-ota-update-server)
      - [Config debug interface](#config-debug-interface)
      - [TimeSync service](#timesync-service)
      - [Stepcounter](#stepcounter)
      - [CycleTimeMonitor](#cycletimemonitor)
      - [GUI service](#gui-service)
      - [Battery lifetime optimizer](#battery-lifetime-optimizer)
      - [GPS satellite updater](#gps-satellite-updater)
      - [UptimeCounter](#uptimecounter)
      - [VersionInfo](#versioninfo)
      - [Webserver](#webserver)
      - [VNC server](#vnc-server)
      - [System notification service](#system-notification-service)
    - [App handler](#app-handler)
  - [Apps](#apps)
- [Software](#software)
  - [Notes / Issues](#notes--issues)
    - [Notes](#notes)
  - [External repositores](#external-repositores)
  - [LVGL configuration](#lvgl-configuration)
  - [PNG loader](#png-loader)
- [SD card](#sd-card)
  - [Configuration files](#configuration-files)
  - [Wallpapers for background](#wallpapers-for-background)
- [Runtime tests](#runtime-tests)
- [Contribute](#contribute)
- [Feedback](#feedback)
- [License](#license)

# Introduction
This is the **FredWATCH**!

An open source smartwatch, using the hardware of the LILYGO® T-Watch 2020 V2. Aim of the project is, to provide an environment to an easy access for smart watch app development. Main focus is on privacy and open source software, basically to see what the watch is doing. The watch is fully customizeable and call me paranoid, but I like the idea to exaclty know, what the watch is doing. (Data belongs to you and so on....)

# Hardware
Take a look for the hardware of the watch at [Aliexpress](https://de.aliexpress.com/item/1005002264354524.html?spm=a2g0o.productlist.0.0.17672315DY2iuJ&algo_pvid=15fd4d20-0afa-4ed5-a100-690fbcf83093&algo_exp_id=15fd4d20-0afa-4ed5-a100-690fbcf83093-0&pdp_ext_f=%7B%22sku_id%22%3A%2212000024728795355%22%7D&pdp_npi=2%40dis%21EUR%2149.86%2149.86%21%21%219.75%21%21%402101e9d316661995270382980e91e6%2112000024728795355%21sea&curPageLogUid=g7XdhmAD3xWk), or at [LILYGO®](https://www.lilygo.cc/products/t-watch-2020-v2?variant=42361663324341).

Following modifications were done:
- I'm still trying to find an proper GPS cable, where the center wire does not break through bending
- I had to exchange the battery with an other one, because mine was half dead. Funny to know is the capacity rating of the battery is wrong, it says 380mAh, but if you unwrap the black protection foil, you can read on the cell itself, its just 280 mAh
- I 3D printed a new backplate case, because the newer battery with more capacity won't fit

# Installation / Build
The software is written in C++, using Platform IO. In order to get the project running, follow these steps:
1. Download the latest repository of the FredWATCH and unzip it
2. Make sure you have at least ***Espressif 32 platform V5.1.0*** installed via Platform IO
3. Copy the contend of the folder [sdCardContent](./sdCardContent) to an FAT32 formatted sd card and insert it into the watch (Support up to 64GB should be fine)
4. Open the project in Platform IO
5. Press "Upload and Monitor", the upload takes some time
6. The watch should now boot and show FredWATCH on the screen, after 5s or so, the main menu should pop up

# First impressions
![main.png](./doc/readmeSources/main.png)![status.png](./doc/readmeSources/status.png)![calendar.png](./doc/readmeSources/calendar.png)![apps.png](./doc/readmeSources/apps.png)

# Debugging / Testing
The watch provides a config and debug interface for easier debugging:
1. Using the serial port to get the debug output from every software piece if the DEBUG defines in header files have been set. It is also possible to send commands to the watch
2. Using TCP Port 5555 (default port) to send the same commands like via serial. The output from DEBUG defines is **not** send via TCP!

You can send anything via TCP or serial to trigger the config interface. For example you can send:
```bash
Help\n
```
**Important:** Always send a NewLine ("\n") at the end of the message to trigger the command interface.

An example response for an unknown command is:
```bash
Received Serial command: Help
Entered command unknown, list of available commands:
- Info                                                        // Read system information

- Date [1-31].[1-12].[2000-2099] [0-23]:[0-59]:[0-59]         // Set or read time from RTC
- WIFI                                                        // Read current WIFI information
- CycleTimeMonitor [1-0xffffffff]                             // Read or set cycle time monitor in seconds
```
A command lists of all available comands with options. The config interface can be expanded if needed.

# Functional concept
Writing a flexible software for an smartwatch is no easy approch, but I did my best to make the software as flexible as possible. This are the main concepts I follow:
1. Everything is in flow: The whole software is as most as I can written in unblocking code. So everything is "just" a big loop
2. Every service has a begin() and a loop(). The loop() is always state machine based
3. Every app has a begin(), loop() and stop(). The loop() is always state machine based
4. To have the best power efficiency, every unused non system relevant IC is automatically shut down, or turned off via the integrated PowerManager
5. Changeable configs are stored on JSONs on the SD card to make it easily configurable
6. The watch is not continously running. In fact it has an adjustable interval like 20s, where it periodically turns on, does its stuff and goes back to sleep.
   Unfortunaly I can't keep Bluetooth or WIFI connections established during sleep, because the ESP32 can't do that. Notifications or so, have also an delay of 20s for example

## Program flow
### Setup()
1. The HAL begins and inits all other peripherals like display, sensors and so on
2. The Kernel starts
   1. Draw boot logo
   2. Set wakeup sources
   3. Load all services and call their begin()
   4. Call the apphandler


### Loop()
1. Loop the HAL
2. Loop the services
3. Loop the apps
4. Loop the power manager


## Custom panic handler
By default the panic handler only prints its log via UART. A panic/exception happens normally, when UART is not connected, so I wrapped the esp_panic_handler and save the data to RTC_SLOW_NOINIT. On the next boot the program has access to the SD again and then the data is written into a crash log file. Files are located under [/logs/crashs/](./sdCardContent/logs/crashs/).


## HAL
Hardware abstcration of firmware to T-Watch v2 2020. Every element can be accessed via HAL and the HAL must allways be used.

## Kernel
### Power Manager
Handles all power to the different peripherals. An Service can subscribe, unsubscribe, activate or deactivate a peripheral. If at least one service held the peripheral active, it is powered till the last service has unsubscribed. It also provides an mechanism to register functions which can be executed before and after wakeup of the sleep.

### Display rendering
The rendereing is currently done in the Kernel loop.

### Services
#### Basic Wifi handler
Handles the wifi connection, automatically connects to an available network and loads the settings from [wifi.jsn](./sdCardContent/system/services/wifi/wifi.jsn).
On reconnect it tries to connect to last connected WIFI, if it fails it scans for networks. If it founds an connectable visible network, it tries to connect to.
If it does not find an visible one, it will try to connect to an hidden network. If that fails, it will fall back in idle mode and it starts from the beginning.

**Notes:**
- WIFI_FAST_SCAN is a must, if not used, the connection takes 3s instead of 100ms
- WPA3 is not recommended to use in the Router to connect to, the connection takes ages, because of the new encryption used.
  Got Feedback from Espressif: Arround 2 seconds is normal for an ESP32 to join a WPA3 network

#### Basic Bluetooth handler
Handles the bluetooth interface. Currently only activate or deactivate possible. Loads settings from [bluetoth.jsn](./sdCardContent/system/services/bluetoth/bluetoth.jsn)

#### FTP server
Basic FTP server to upload and download files and directorys from/to sd card. Loads settings from [ftp.jsn](./sdCardContent/system/services/ftp/ftp.jsn)

#### Firmware OTA update server
Basic OTA server to upload firmware via WIFI. Loads settings from [fwOta.jsn](./sdCardContent/system/services/fwOta/fwOta.jsn)
Check settings file to set password and port for uploading. MDNS is disabled in ArduinoOTA, because MDNS is configured in WIFI service.
To use platform.io to upload OTA make sure that in [platformio.ini](./platformio.ini) the upload looks like this and comment out serial part:
```ini
;Serial
;upload_port = COM3
;upload_speed = 921600

;OTA
upload_port = 192.168.178.73
upload_protocol = espota
upload_flags =  
    --auth=PASSWORD or if not use, comment it out
```
#### Config debug interface
Basic config debug interface to test stuff via serial or TCP. See also [Debugging / Testing](#debugging--testing)

#### TimeSync service
Automatically syncs time and date via NTP or GPS and manages daylight saving time. Loads settings from [time.jsn](./services/timeSync/timeSync.jsn)
The service can be triggered manually or with an fixed interval. If no interface is active, it will use an retry value. If at least one interface is active, but receives no answer, it will run out in an timeout and uses the retry vaule. If the retry fails 3 times a row, it will extend the retry time.
<br>NTP or GPS can be dissabled in config json if not wanted. Also an NTP server has to be assigned in config json.
When an valid time has been received, it will be converted to local time using timezone and daylight saving if enabled.

#### Stepcounter
Automatically logs the count from the stepcounter per day in [stepcntr.jsn](./sdCardContent/system/services/stepcntr/stepcntr.jsn). The JSON traces the data of a whole year. The data is collected over an day and also over reboots. The actual counter is stored in memory buffer bytes in AXP202. If an day passes, the counter will be written for the last day in format ("%02_%02_", day, month), so a entry looks like:
```json
{
   "lastWriteTimestampStart2000": 0,
   "02_11_":8634,
   "03_11_":34242
}
```
In [stepcntr.jsn](./sdCardContent/system/services/stepcntr/stepcntr.jsn) also the weight, steplength and height is inserted for an estimation of calories burned and walked distance:
```json
{
   "weightKg": 106.8,
   "heightCm": 185,
   "stepLengthCm": 67,
}
```

#### CycleTimeMonitor
Runs in the background and provides continously performance data how the monitored inverval went.

#### GUI service
The GUI is build using the SquarLine Studio editor from [squareline.io](https://squareline.io/). The editor project is under [guiService](./lvglProjects/Kernel/services/guiService), the exported project is in the [GuiService](./src/Kernel/Services/GuiService) folder. The editor still lacks in some missing options, so I created the [correctUiFiles.py](./src/Kernel/Services/GuiService/correctUiFiles.py) which has to be run each time the project has been exported from the editor.
<br>
The concept is so, that everything possible that can be done in the editor is done there and the rest is done in GUI class.

#### Battery lifetime optimizer
Before starting here, the battery is by HAL only charged to 4.1V instead of 4.2V. So the maximum charge here can be 100%, but its more important to stop at 15% and shut down. If seen some videos about battery lifetime extension and two mainfactors are that batteries don't like it to get fully charged and fully discharged. So I implemented a basic battery monitor service, where I can set a border for charging and discharging. The default values are
100% and 15% of the battery capacity. This values are stored in the [settings](./sdCardContent/system/services/btryOpt/btryOpt.jsn) JSON.
<br>**NOTE: If the maximum discharge is reached, the watch will be forced to shutdown.**

#### GPS satellite updater
When WIFI is connected, GPS is on and and USB cable is connected the updater fetches the current position using an IP to location service. The rough location is then send together with the current time to the GPS module and should help getting faster location.

#### UptimeCounter
Counts the millis since the system started, is internal a uint64_t so it will overflow in 213503982334 days, so I guess I will never encounter an overflow in my lifetime.

#### VersionInfo
Provides a central place for software versioning and library versions.

#### Webserver
Basic webserver loading files from SD card, can be used for anything.

#### VNC server
Basic vnc server to connect to the watch remotely.

#### System notification service
Service to send push notifications into a queue. The queue is currently consumed from the GUI service and shown on the right home screen.

### App handler
App handler like the name implies, handles the begin, loop and stop of registered apps from the appList. At the moment one app at the time can run in foreground.

## Apps
Apps are high level applications, running on the watch and contain a GUI. On start of the watch, installed apps are automatically registering in the app list, which can be opened by swiping to top on the home screen.
<br>**Note: An app is only running, if its GUI is visible on the watch. If you want an background program, use [services](#services) instead. While the app runs, the watch GUI is mostly disabled**

1. App starts by clicking on it in list, calling apps begin() and loads its GUI. After that their loop() is called automatically. On stop everthing should be destroyed
2. There are two ways to stop an app:
   - Stopping the app by pressing the button long, until the normal watch GUI appears
   - If the app wants to stop, it can call the appHandler to stop:
      ```c++
      // Tell the apphandler, that I want to stop your app
      Kernel::appHandlerClass::getInstance()->stopApp();
      ```
3. The watch goes back to sleep with the same timeout configured in the GUI service


# Software
## Notes / Issues
### Notes
- Limit of LDO2 for backlight is only safe between 2900 and 2500 mV, more than 2900mV draws to much current
- To reduce power consumption after programming via USB, remove it, active USB costs 1mA in standby
- Wakeup via gpio level change flags does not work, the implementation works, but has a limit. If it happens to fast, it will stall
  
## External repositores
The watch uses several hardware drivers from others repositories. Some drivers have been used directly from the [Github](https://github.com/Xinyuan-LilyGO/TTGO_TWatch_Library) repository from LILYGO® and I tried to integrate the most recent drivers available. For some ICs, I had to use what I found (I didn't want to write the drives by myself, because I don't have the time anymore for that).

Most of the driver where I could not use the recent ones, or which I had to extend by some functionalities can be found under "<PrjojectRoot>/src/HAL/driver".
Every other driver can be found under "<PrjojectRoot>/.pio/libdeps/ttgo-t-watch".
**When changing custom drivers in "<PrjojectRoot>/src/HAL/driver/" be aware to apply the tweaks again!**

## LVGL configuration
[LVGL](https://lvgl.io) is an open source graphics library used to display the GUI and only needs two functions to interact with lvgl display driver. 
- The abstraction for LVGL to the system is done in [LVGL_Init.cpp](./src/HAL/driver/LVGL/LVGL_Init.cpp)
- The filesystem for the SD card is integrated, but has not been used, because its way to slow. So everything needed to render, is done from RAM, or external RAM
- In [lv_conf.h](./src/HAL/driver/LVGL/lv_conf.h), the basic configuration of LVGL is done

LVGL has a performance monitor and can enabled by changing this line in [lv_conf.h](./src/HAL/driver/LVGL/lv_conf.h)
```c
/*1: Show CPU usage and FPS count in the right bottom corner*/
#define LV_USE_PERF_MONITOR    1
```

The default weekday settings for widgets and stuff are also done in [lv_conf.h](./src/HAL/driver/LVGL/lv_conf.h):
```c
# if LV_CALENDAR_WEEK_STARTS_MONDAY
#  define LV_CALENDAR_DEFAULT_DAY_NAMES {"Mo", "Di", "Mi", "Do", "Fr", "Sa", "So"}
# else
#  define LV_CALENDAR_DEFAULT_DAY_NAMES {"So", "Mo", "Di", "Mi", "Do", "Fr", "Sa"}
# endif

# define LV_CALENDAR_DEFAULT_MONTH_NAMES {"Januar", "Februar", "März",  "April", "Mai",  "Juni", "Juli", "August", "September", "Oktober", "November", "Dezember"}
```

**Note:** By default every widget, form and stuff is enabled. If it consumes to much time to compile, it can be disabled in [lv_conf.h](./src/HAL/driver/LVGL/lv_conf.h).

Remapped the symbols for up, down, left, right to ascii chars, that every font can render it in [lv_conf.h](./src/HAL/driver/LVGL/lv_conf.h):
```C++
// Up, down, left, right are originally from font awesome. Add custom utf8 numbers to <>V^
// Sign  unicode   unicode binary       uft8 binary                   utf8 hex
// €  -> U+20AC 	 00100000 10101100 	  11100010 10000010 10101100 	  E2 82 AC 
// https://de.wikipedia.org/wiki/UTF-8
#define LV_SYMBOL_UP "\x18\x64"     //"^"
#define LV_SYMBOL_LEFT "\xc0\xbc"   // "<"
#define LV_SYMBOL_RIGHT "\xc0\xbe"  // ">"
#define LV_SYMBOL_DOWN "\xc1\xb6"   //"v"
```

## PNG loader
I have seen that LVGL also uses this library, but my version here is newer, so I stick with it. Also if I enable it in LVGL some extra handlers for png file decoding are automatically added.

# SD card
**Note: SD card with configs is mandatory to boot. If not, errors are shown in log and the watch may not function correctly!**
## Configuration files
On the SD card are several config files in JSON format in order to provide easy exchangeable date for the watch. See [sdCardcontent](./sdCardContent/) for further documentation. 
**Note:** In order to provide consistend data while development, the [sdCardContent](./sdCardContent/) is the master folder and I merge them from there to the SD card on the watch.

Here are some example paths to configs:<br>
"sd_card/system/config":
- [system.jsn](./sdCardContent/system/config/system.jsn): System configuration settings

"sd_card/system/services/*.jsn":
- See different services folders for configs

"sd_card/system/services/gui/":
- [gui.jsn](./sdCardContent/system/services/gui/gui.jsn): GUI settings

## Wallpapers for background
Wallpapers can be added in folder [wallpapr](./sdCardContent/system/services/gui/wallpapr/) in the gui service folder. Currently its possible to load RGB888 png files and LVGL bin format files directly. PNG files with format RGB888 will be automatically scaled by software to RGB565.

Converting image to bin:
1. Create an picture with size 240x240 pixel
2. Goto [LVGL online converter](https://lvgl.io/tools/imageconverter)
3. Select the file you want to convert
4. Color format is *CF_TRUE_COLOR_CHROMA*
5. Output format is *Binary RGB565*
6. Leave options unchecked
7. Convert
8. Copy file to folder "system/services/gui/wallpapr" on sd card, filename must be in 8.3 format (eg.: test1234.bin)

PNG files:
1. Create an image to 240x240 pixels with 24bpp (RGB888)
2. Copy file to folder "system/services/gui/wallpapr" on sd card, filename must be in 8.3 format (eg.: test1234.png)


# Runtime tests
I already did several battery runtime tests with my software, in regards of different usage behavior and the the watch has not to hide himself:

Test case|Wakeup time interval|WIFI|Bluetooth|GPS|Result
:-----------------|:-----:|:---:|:---:|:---:|---:
Only standby, display off|20s|No|No|No|3 days
Normal usage as watch|20s|No|No|No|2 days
Normal usage as watch<br>Wifi, Ble and GPS in auto standby|20s|Active|Active|Active|2 days
Display continuous active with GPS usage|20s|No|No|Active|1 h
Only standby, but GPS active|20s|No|No|Active|2 h

**Note:**
Wakeup Time interval: To save energy, the dual cores of the watch are not running continuously, in fact the watch has a certain interval they wake up, does something and go to sleep (But interrupts can wake them up also!)


# Contribute
If you want to contribute, feel free to do it.

# Feedback
If you have any feedback, please let me know

# License
The software is published under GNU GENERAL PUBLIC LICENSE, see the [copy](./LICENSE) here.

I absolutely take no warranty that this thing may transform into an Decepticon.

If you find this software, or part of it useful and see me in public, you may buy me a beer.
