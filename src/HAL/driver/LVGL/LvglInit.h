//-----------------------------------------------------------------------------
//
/// @file
/// @brief This file contains the implementation of LVGL_INIT
///
/// <please insert here the optional more detail description>
///
//-----------------------------------------------------------------------------
// $Header: c:\Users\FKSN\Desktop\ESP32_Smart_Watch\ESPSmartWatch\src\HAL\driver\LVGL\LVGL_INIT.cpp $
// $Author: FKSN $
// $Change: $
// $DateTime: Saturday October 2nd 2021 $
//
// Creator: 
// Compiler: Arudino
//-----------------------------------------------------------------------------

#ifndef LVGL_INIT_H_
#define LVGL_INIT_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "HAL/driver/LVGL/lv_conf.h"
#include "HAL/driver/LVGL/lvgl/lvgl.h"
#include "HAL/HalTWatch.hpp"

//==============================================================================
// Defines
//------------------------------------------------------------------------------
#define LVGL_INIT_DEBUG                                                   // If defined print debug

#ifdef LVGL_INIT_DEBUG                                                      // If defined, rout GUI_LOG to LOG output, if not just let it go in void
    #define LVGL_INIT_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define LVGL_INIT_FLUSH() LOG_FLUSH()
#else
    #define LVGL_INIT_LOG(fmt,...)
    #define LVGL_INIT_FLUSH()
#endif

#define LVGL_INIT_LVGL_LINE        240                                     // Number of pre rendered display lines in buffer
#define LVGL_INIT_X_RESOLUTION     240                                     // In Pixel
#define LVGL_INIT_Y_RESOLUTION     240                                     // In Pixel
#define LVGL_BUFFER_SIZE_IN_PIXEL   120 * LVGL_INIT_X_RESOLUTION            // Buffer is pixel
#define LVGL_INIT_SCREENSHOTS_PATH  (char*)"/system/scrnshts"              // Path to screenshots

#define LVGL_INIT_MAX_FILES        5                                       // Max number of files, LVGL can use at the same time

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------



//==============================================================================
// Functions
//------------------------------------------------------------------------------
class LvglInitClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static LvglInitClass *_instance;                                                                      // Create a single _instance for the watch class
    LvglInitClass(){};					                                        						  // Constructor is private    

    static lv_color_t *lvgl_buf;                                                                          // Draw buffer pointer
    static lv_disp_draw_buf_t lvgl_draw_buf;                                                              // Draw buffer infos for lvgl

    static void LVGL_display_flush( lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p );    // lvgl write the display
    static void LVGL_touchpad_read( lv_indev_drv_t * indev_driver, lv_indev_data_t * data );              // lvgl read the touchpad
    static void monitorCb(lv_disp_drv_t * disp_drv, uint32_t time, uint32_t px);                          // Called after every refresh cycle, to tell elapse time for flushing and renderin
    static void flushToDisplay(lv_disp_drv_t * drv, const lv_area_t * area, lv_color_t * color_map);
    
    static File32 Files[LVGL_INIT_MAX_FILES];                                                             // Max number of files open
    static void *FS_Open(struct _lv_fs_drv_t * drv, const char * path, lv_fs_mode_t mode);                // FS Open file
    static lv_fs_res_t FS_Close(struct _lv_fs_drv_t * drv, void * file_p);                                // FS Close file
    static lv_fs_res_t FS_Read(struct _lv_fs_drv_t * drv, void * file_p, void * buf, uint32_t btr, uint32_t * br); // FS Read file
    static lv_fs_res_t FS_Seek(struct _lv_fs_drv_t * drv, void * file_p, uint32_t pos, lv_fs_whence_t whence);  // FS Seek
    static lv_fs_res_t FS_Tell(struct _lv_fs_drv_t * drv, void * file_p, uint32_t * pos_p);                     // FS Tell

    static lv_disp_drv_t disp_drv;                                                                        // Display driver
    static lv_indev_drv_t indev_drv;                                                                      // Iput device driver
    static lv_fs_drv_t fs_drv;                                                                            // File system driver
  

    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:
    bool begin(void);                                                                                     // Initializes the LVGL

    LvglInitClass (LvglInitClass const&) = delete;      							                      // We don't want Constructor outside
    void operator=(LvglInitClass const&) = delete;   							                          // We don't want new accessible
    static class LvglInitClass *getInstance()                                                             // Get the current _instance
    {
        if (!_instance)
            _instance = new LvglInitClass();
        return _instance;
    }

    lv_color_t *screenMirrorData;
    uint32_t displayHeight(){return LVGL_INIT_Y_RESOLUTION;}
    uint32_t displayWidth(){return LVGL_INIT_X_RESOLUTION;}
};




#endif // LVGL_INIT_H_ //


