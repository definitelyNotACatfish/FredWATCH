//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "LvglInit.h"
#include "hal/driver/esp-idf-st7789-master/src/st7789.h"


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
LvglInitClass *LvglInitClass::_instance = 0;                                                  // Initialize the _instance with 0, important, that the getInstance() can create one
lv_disp_draw_buf_t LvglInitClass::lvgl_draw_buf;                                              // Draw buffer infos for lvgl
lv_color_t *LvglInitClass::lvgl_buf = NULL;                                                   // Draw buffer pointer
lv_disp_drv_t LvglInitClass::disp_drv;                                                        // Display driver lvgl
lv_indev_drv_t LvglInitClass::indev_drv;                                                      // Touch driver lvgl
lv_fs_drv_t LvglInitClass::fs_drv;                                                            // File system driver lvgl
File32 LvglInitClass::Files[LVGL_INIT_MAX_FILES];                                             // Max number of files open

//==============================================================================
// Functions
//------------------------------------------------------------------------------

bool LvglInitClass::begin()
{
    lv_init();   // Init LV self
    lvgl_buf = (lv_color_t*) heap_caps_malloc(LVGL_BUFFER_SIZE_IN_PIXEL * sizeof(lv_color_t), MALLOC_CAP_INTERNAL);

    memset(lvgl_buf, 0, sizeof(LVGL_BUFFER_SIZE_IN_PIXEL * sizeof(lv_color_t)));

    // Size in px count is buffer in pixel count so bytes/size of color per pixel
    lv_disp_draw_buf_init( &lvgl_draw_buf, lvgl_buf, NULL, LVGL_BUFFER_SIZE_IN_PIXEL);

    // Initialize the display
    lv_disp_drv_init( &disp_drv );

    // Set resolution of screen and callback to draw pixel on screen
    disp_drv.hor_res = LVGL_INIT_X_RESOLUTION;
    disp_drv.ver_res = LVGL_INIT_Y_RESOLUTION;
    disp_drv.flush_cb = flushToDisplay;
    disp_drv.monitor_cb = monitorCb;
    disp_drv.draw_buf = &lvgl_draw_buf;
    lv_disp_drv_register( &disp_drv );

    // Initialize the (dummy) input device driver and touch input callback
    lv_indev_drv_init( &indev_drv );
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = LVGL_touchpad_read;
    lv_indev_drv_register( &indev_drv );

    // Init file system SD on T-Watch HAL
    lv_fs_drv_init(&fs_drv);                     /*Basic initialization*/
    fs_drv.letter = 'C';                         /*An uppercase letter to identify the drive */
    fs_drv.ready_cb = NULL;                      /*Callback to tell if the drive is ready to use */
    fs_drv.open_cb = FS_Open;                    /*Callback to open a file */
    fs_drv.close_cb = FS_Close;                  /*Callback to close a file */
    fs_drv.read_cb = FS_Read;                    /*Callback to read a file */
    fs_drv.write_cb = NULL;                      /*Callback to write a file */
    fs_drv.seek_cb = FS_Seek;                    /*Callback to seek in a file (Move cursor) */
    fs_drv.tell_cb = FS_Tell;                    /*Callback to tell the cursor position  */

    fs_drv.dir_open_cb = NULL;         /*Callback to open directory to read its content */
    fs_drv.dir_read_cb = NULL;         /*Callback to read a directory's content */
    fs_drv.dir_close_cb = NULL;       /*Callback to close a directory */

    fs_drv.user_data = NULL;             /*Any custom data if required*/

    lv_fs_drv_register(&fs_drv);                 /*Finally register the drive*/

    // Allocate screenshot buffer
    uint32_t screenMirrorDataSize = LVGL_INIT_X_RESOLUTION * LVGL_INIT_Y_RESOLUTION * sizeof(lv_color_t);
    screenMirrorData = (lv_color_t*) ps_malloc(screenMirrorDataSize);
    memset(&screenMirrorData[0], 0, screenMirrorDataSize);
    
    return true;
}


void LvglInitClass::flushToDisplay(lv_disp_drv_t * drv, const lv_area_t * area, lv_color_t * color_map)
{
    uint32_t endY = lv_area_get_height(area);
    uint32_t endX = lv_area_get_width(area);
    uint32_t positionInScreenMirrorData = 0;

    // LVGL_INIT_LOG("LVGL Init: x1 %u, y1 %u, x2 %u, y2 %u, endX %u, endY %u", area->x1, area->y1, area->x2, area->y2, endX, endY);

    // Can be allways on, doesn't take much compute time
    for(uint32_t iy = 0; iy < endY; iy++)
    {
        positionInScreenMirrorData = (((iy + area->y1) * LVGL_INIT_Y_RESOLUTION) + area->x1);
        
        memcpy((void*)&_instance->screenMirrorData[positionInScreenMirrorData], 
                    (void*)&color_map[iy * endX],
                    endX * sizeof(lv_color_t));
    }

    lcdDrawRectBlob(&HalTWatch::getInstance()->currentDisplayConfig, area->x1, area->y1, area->x2, area->y2, &color_map->full);
    lv_disp_flush_ready(drv);
}


void LvglInitClass::monitorCb(lv_disp_drv_t * disp_drv, uint32_t time, uint32_t px)
{
//   LVGL_INIT_LOG("LVGL Init: %d px refreshed in %d ms\n", px ,time);
}


void LvglInitClass::LVGL_touchpad_read( lv_indev_drv_t * indev_driver, lv_indev_data_t * data )
{
    //LVGL_INIT_LOG("LVGL INIT: Reading touch");

    // If touched save coordinates in pointer variable and state
    if(HalTWatch::getInstance()->touch.getTouched())
    {
        uint16_t x,y;
        HalTWatch::getInstance()->touch.getPoint(x,y);
        data->state = LV_INDEV_STATE_PR;
        //get the coordinates according to the display rotation
        data->point.x = LVGL_INIT_X_RESOLUTION-x;
        data->point.y = LVGL_INIT_Y_RESOLUTION-y;
    }
    else
    {   // If not touched, save only state
        data->state = LV_INDEV_STATE_REL;
    }
}


void *LvglInitClass::FS_Open(struct _lv_fs_drv_t * drv, const char * path, lv_fs_mode_t mode)
{
    LVGL_INIT_LOG("lvglInit: Open \"%s\"",path);

    // Check if file exist
    if(HalTWatch::getInstance()->sdCard.exists(path)==false)
    {
        LVGL_INIT_LOG("lvglInit: Open \"%s\" not exist",path);
        return NULL;
    }

    // Search for next free file handler
    for(uint32_t u=0;u<LVGL_INIT_MAX_FILES;u++)
    {
        // If a file is open then it's variable is true, else false
        if(!Files[u])
        {
            if(mode == LV_FS_MODE_RD){Files[u] = HalTWatch::getInstance()->sdCard.open(path, FILE_READ);}
            if(mode == LV_FS_MODE_WR){Files[u] = HalTWatch::getInstance()->sdCard.open(path, FILE_WRITE);}
            if(mode == (LV_FS_MODE_WR | LV_FS_MODE_RD)){Files[u] = HalTWatch::getInstance()->sdCard.open(path, FILE_WRITE);}

            LVGL_INIT_LOG("lvglInit: Found \"%s\", size: %u, handler id: %u",path,Files[u].fileSize(), u);

            return &Files[u];
        }
    }

    // If no free file handler has been found return NULL
    return NULL;
}


lv_fs_res_t LvglInitClass::FS_Close(struct _lv_fs_drv_t * drv, void * file_p)
{
    LVGL_INIT_LOG("lvglInit: File close");

    //CLose the file and reset the file pointer to Nullptr
    ((SdFile *)file_p)->close();

    return LV_FS_RES_OK;
}


lv_fs_res_t LvglInitClass::FS_Read(struct _lv_fs_drv_t * drv, void * file_p, void * buf, uint32_t btr, uint32_t * br)
{
    LVGL_INIT_LOG("lvglInit: File Bytes to read %u", btr);
    LVGL_INIT_LOG("lvglInit: Read size: %u",((SdFile*)file_p)->fileSize());

    *br = ((SdFile*) file_p)->read((uint8_t *)buf,(size_t) btr);

    LVGL_INIT_LOG("lvglInit: File read %u bytes", *br);

    return LV_FS_RES_OK;
}


lv_fs_res_t LvglInitClass::FS_Seek(struct _lv_fs_drv_t * drv, void * file_p, uint32_t pos, lv_fs_whence_t whence)
{
    LVGL_INIT_LOG("lvglInit: File seek position %u, mode %u", pos, whence);

    ((SdFile *)file_p)->seekSet(pos);

    return LV_FS_RES_OK;
}


lv_fs_res_t LvglInitClass::FS_Tell(struct _lv_fs_drv_t * drv, void * file_p, uint32_t * pos_p)
{
    *pos_p = ((SdFile *)file_p)->curPosition();          // Cast file_p as a File pointer, return the value of position into the pos_p

    LVGL_INIT_LOG("lvglInit: File tell position: %u", *pos_p);

    return LV_FS_RES_OK;
}