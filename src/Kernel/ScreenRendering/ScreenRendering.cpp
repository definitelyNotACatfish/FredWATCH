// $Author: FKSN $
// $DateTime: 24.05.2024 $
//
// Creator: Frederik
// Compiler: Arduino PlattfromIO
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include <Arduino.h>
#include "ScreenRendering.h"
#include "HAL/HalTWatch.hpp"
#include "Kernel/Services/UptimeCounterService/UptimeCounterService.hpp"
#include "Kernel/PowerManager/PowerManager.hpp"
#include "HelperLibraries/lodepng-master/lodepng.h"
#include "Kernel/bootLogo/ui.h"

//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::ScreenRendering *Kernel::ScreenRendering::_instance = 0;                                                         // Initialize the _instance with 0, important, that the getInstance() can create one
uint64_t Kernel::ScreenRendering::_runNextLvglTimerHandler = 0;

//==============================================================================
// Functions
//------------------------------------------------------------------------------
void Kernel::ScreenRendering::suspendRenderTask(void)
{
    // Task can finish
    _suspendTask = true;

    // Wait till finished
    while(_suspendTask)
    {
        SCREEN_RENDERING_LOG("Screen rendering: Wait to suspense render Task");
    }

    SCREEN_RENDERING_LOG("Screen rendering: Suspend render task");
}


void Kernel::ScreenRendering::restartRenderTask(void)
{
    _suspendTask = false;
    vTaskResume(_taskHandleGui);
    SCREEN_RENDERING_LOG("Screen rendering: Restart render task");
}


void Kernel::ScreenRendering::renderScreenTask( void * parameter )
{
    TickType_t xLastWakeTime;               // Counter for vTaskDelayUtil

    for(;;)
    {
        // As soon display is needed, update it
        if(Kernel::PowerManagerClass::getInstance()->isReady(POWER_MANAGER_PER_DISP_TOUCH) 
            && Kernel::PowerManagerClass::getInstance()->isActive(POWER_MANAGER_PER_DISP_TOUCH))
        {
            if(_runNextLvglTimerHandler < Kernel::UptimeCounterServiceClass::getInstance()->getUptimeInMilliSeconds())
            {
                _runNextLvglTimerHandler = Kernel::UptimeCounterServiceClass::getInstance()->getUptimeInMilliSeconds();
                xSemaphoreTake(_renderMutex,portMAX_DELAY);  // Take the render mutex and do the rendering
                _runNextLvglTimerHandler += lv_timer_handler();
                xSemaphoreGive(_renderMutex);                // Release the mutex
            }
        }

        // Wait the time configured in LVGL conf
        vTaskDelayUntil(&xLastWakeTime,pdMS_TO_TICKS(1));

        // If task can be suspended, do it
        if(_suspendTask)
        {            
            // Suspend the task if not needed anymore and reset value
            _suspendTask = false;
            vTaskSuspend(NULL);     
        }
    }
}


void Kernel::ScreenRendering::renderLoop(void)
{
    // As soon display is needed, update it
    if(Kernel::PowerManagerClass::getInstance()->isReady(POWER_MANAGER_PER_DISP_TOUCH) 
            && Kernel::PowerManagerClass::getInstance()->isActive(POWER_MANAGER_PER_DISP_TOUCH))
    {
        if(_runNextLvglTimerHandler < Kernel::UptimeCounterServiceClass::getInstance()->getUptimeInMilliSeconds())
        {
            _runNextLvglTimerHandler = Kernel::UptimeCounterServiceClass::getInstance()->getUptimeInMilliSeconds();
            _runNextLvglTimerHandler += lv_timer_handler();
        }
    }
}


bool Kernel::ScreenRendering::takeScreenshot(const char *filename)
{
    // // Suspend render task
    // suspendRenderTask();

    // provide output parameters for PNG conversion
    char *pngComressedData = 0;
    uint32_t outSize = 0;
    LodePNGState pngState;
    uint8_t error = 0;         
    uint32_t height = LvglInitClass::getInstance()->displayHeight();
    uint32_t width = LvglInitClass::getInstance()->displayWidth();                                                                 
    lv_color_t tmp;
    DateTime dt = HalTWatch::getInstance()->currentRtcTimestamp;

    // Build RGB888 from RGB565
    uint32_t screenshotPixelCount = height * width;
    uint8_t *pngDataUncompressed = (uint8_t*) ps_malloc(screenshotPixelCount*3);                         // Allocate RAM for uncompressed image data
    for(uint32_t f=0, i=0; f < screenshotPixelCount; f++, i+=3)                                          // build RGB565 to RGB888
    {   
        tmp = LvglInitClass::getInstance()->screenMirrorData[f];

        pngDataUncompressed[i] = tmp.ch.red<<3;                                                          // R corrected
        pngDataUncompressed[i+1] = ((tmp.ch.green_h<<3)|tmp.ch.green_l)<<2;                              // G corrected
        pngDataUncompressed[i+2] = tmp.ch.blue<<3;                                                       // B corrected
    }

    // Provide infos for raw input
    lodepng_state_init(&pngState);
    pngState.info_raw.bitdepth = 8;
    pngState.info_raw.colortype = LCT_RGB;

    // Encode the picture to png
    error = lodepng_encode((unsigned char **)&pngComressedData,&outSize,(const unsigned char*)pngDataUncompressed,width,height,&pngState);
    SCREEN_RENDERING_LOG("Screen rendering: png encoder status: \"%s\", compressed size: %u, width: %u, height: %u",lodepng_error_text(error), outSize, width, height);


    // Save the file
    String filePath(LVGL_INIT_SCREENSHOTS_PATH);
    filePath.concat("/");
    filePath.concat(filename);

    File32 filePNG = HalTWatch::getInstance()->sdCard.open(filePath.c_str(), O_WRITE | O_CREAT | O_APPEND);
    if(!filePNG)
    {
        SCREEN_RENDERING_LOG("Screen rendering: Could not create file for screenshot");
        // // Resume rendering task
        // vTaskResume(_taskHandleGui);
        return false;
    }
    filePNG.write((uint8_t *)pngComressedData, outSize);
    filePNG.timestamp(T_CREATE | T_ACCESS | T_WRITE, dt.year(), dt.month(), dt.day(), dt.hour(), dt.minute(), dt.second());
    filePNG.close();

    // Free the memory
    if(pngDataUncompressed != NULL)
    {
        free(pngDataUncompressed);
    }
    if(pngComressedData != NULL) // not sure if png decoder already freed it, so just in case do it if not done
    {
        free(pngComressedData);
    }

    SCREEN_RENDERING_LOG("Screen rendering: Screenshot taken and saved as png file \"%s\"",filename);
    
    // // Resume render task
    // restartRenderTask();

    return true;
}


// Draw logo does override the settings in PowerManagerClass, there fore it should be called before initializing it
void Kernel::ScreenRendering::drawLogo(void)
{
    // Load Logo from UI
    // Do not use lvgl generated init, themes are not cleared and fill the RAM
    // This here is the only time the theme is set
    lv_disp_t *dispp = lv_disp_get_default();
    lv_theme_t *theme = lv_theme_default_init(dispp, lv_palette_main(LV_PALETTE_BLUE), lv_palette_main(LV_PALETTE_RED), true, LV_FONT_DEFAULT);
    lv_disp_set_theme(dispp, theme);
    ui_bootScreen_screen_init();
    lv_disp_load_scr(ui_bootScreen);

    // Turn on display and backlight
    HalTWatch::getInstance()->switchDisplay(true);
    HalTWatch::getInstance()->setBacklight(true);

    // Draw display
    lv_obj_invalidate(lv_scr_act());
    lv_refr_now(lv_disp_get_default());    
    
    // Vibrate for 750ms and wait
    // Vibration is reset in Hal as soon it it loaded
    HalTWatch::getInstance()->vibrate(HAL_PATTERN_750_MS_ALERT_100);
    delay(2000);

    // Clear screen
    lv_disp_set_theme(dispp, theme);
    lv_disp_load_scr(lv_obj_create(NULL));
    lv_obj_invalidate(lv_scr_act());
    lv_refr_now(lv_disp_get_default());

    // Delete boot screen
    lv_obj_del(ui_bootScreen);

    // Turn off display and backlight
    HalTWatch::getInstance()->switchDisplay(false);
    HalTWatch::getInstance()->setBacklight(false);
}

