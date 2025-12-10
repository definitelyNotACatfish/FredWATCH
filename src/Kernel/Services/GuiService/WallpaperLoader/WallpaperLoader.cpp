// $Author: FKSN $
// $Change: $
// $DateTime: 22.08.2023 $
//
// Creator: 
// Compiler: PlatformIO 
//-----------------------------------------------------------------------------


//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "WallpaperLoader.hpp"
#include "hal/HalTWatch.hpp"
#include "HelperLibraries/lodepng-master/lodepng.h"


//==============================================================================
// Global Variables
//------------------------------------------------------------------------------
Kernel::GuiServiceClass::WallpaperLoaderClass *Kernel::GuiServiceClass::WallpaperLoaderClass::_instance = 0;


//==============================================================================
// Functions
//------------------------------------------------------------------------------
Kernel::GuiServiceClass::WallpaperLoaderClass::WallpaperLoaderClass()
{
    _wallpaperImageData = (char*) ps_malloc(HAL_DISPLAY_WIDTH * HAL_DISPLAY_HEIGHT * sizeof(lv_color_t));    // Allocate RAM for background image
}

bool Kernel::GuiServiceClass::WallpaperLoaderClass::load(const char *pathToImage)
{
    File32 file = HalTWatch::getInstance()->sdCard.open(pathToImage);              // Open image
    
    if(!file)
    {
        // file could not be opened
        GUI_WALLPAPER_LOADER_LOG("Wallpaper Loader: Loading wallpaper failed, could not find file \"%s\"", pathToImage);
        lv_disp_set_bg_image(lv_disp_get_default(),NULL);
        lv_disp_set_bg_color(lv_disp_get_default(),lv_color_black());                // If no file found, set background to black
        return false;
    }

    // Set the right vaulues for the picture
    wallpaperImage.header.always_zero = 0;
    wallpaperImage.header.w = HAL_DISPLAY_WIDTH;
    wallpaperImage.header.h = HAL_DISPLAY_HEIGHT;
    wallpaperImage.data_size = HAL_DISPLAY_WIDTH * HAL_DISPLAY_HEIGHT * sizeof(lv_color_t);
    wallpaperImage.header.cf = LV_IMG_CF_TRUE_COLOR;
    wallpaperImage.data = (uint8_t*) &_wallpaperImageData[0];

    // Filename to compare to and make it lowerCase
    char fn[255] = {0};
    file.getName(fn, sizeof(fn) - 1);
    String filename(fn);
    filename.toLowerCase();

    if(filename.endsWith(".bin"))
    {
        GUI_SERVICE_LOG("GUI Service: Loading bin file \"%s\", size: %u", fn ,file.size());

        file.readBytes((char*)&_wallpaperImageData[0],4);                          // Dump the first 4 bytes which contain no raw image data
        file.readBytes((char*)&_wallpaperImageData[0],file.size()-4);              // Read the rest of the file into memory
        file.close();          // close file
    }
    else if(filename.endsWith(".png"))
    {
        GUI_SERVICE_LOG("GUI Service: Loading PNG file \"%s\", size: %u", fn, file.size());

        unsigned int w,h;                                                            // throw away variables, but useful for debugging
        char *pngDataRaw = (char*) ps_malloc(file.size());                           // Allocate RAM for background image
        char *pngDataUncompressed = NULL;                                            // uncompresssed image pointer, no need to allocate memory, is done by lodepng

        if(!pngDataRaw)
        {
            GUI_SERVICE_LOG("GUI Service: PNG loading failed, could not allocate RAM memory");
            return false;
        }

        file.readBytes(pngDataRaw,file.size());                                            // Read file into buffer
        uint8_t error = lodepng_decode_memory((unsigned char **)&pngDataUncompressed, &w, &h, (const unsigned char*) &pngDataRaw[0],file.size(),LCT_RGB,8);
        
        // On error clear memory and set background to black
        if(error)
        {
            GUI_SERVICE_LOG("GUI Service: PNG decoder error \"%s\"",lodepng_error_text(error)); //if there's an error, display it
            lv_disp_set_bg_image(lv_disp_get_default(),NULL);
            lv_disp_set_bg_color(lv_disp_get_default(),lv_color_black());                // If no file found, set background to black
        
            free(pngDataRaw);                                                            // Free memory from unencoded data
            if(pngDataUncompressed){free(pngDataUncompressed);}                          // Free memory from uncompressed data if existing
            return false;
        }

        for(uint32_t f=0,i=0;f<(HAL_DISPLAY_HEIGHT*HAL_DISPLAY_WIDTH*sizeof(lv_color_t));f+=sizeof(lv_color_t), i+=3)     // go throuth every 57600*16Bit values
        {
            // Seems that LVGL RGB565 is LSB first
            // convert MSB RGB888 to LSB RGB565
            uint16_t rgb565 = ((pngDataUncompressed[i] >> 3) << 11) | ((pngDataUncompressed[i+1] >> 2) << 5) | (pngDataUncompressed[i+2] >> 3);
            
            #ifdef LV_COLOR_16_SWAP
                // RGB565 is MSB first but the display driver sends them LSB first
                _wallpaperImageData[f] = (rgb565>>8) & 0xff;
                _wallpaperImageData[f+1] = rgb565 & 0xff;
            #else
                _wallpaperImageData[f+1] = (rgb565>>8) & 0xff;
                _wallpaperImageData[f] = rgb565 & 0xff;
            #endif
        }
    
        free(pngDataRaw);                                                            // Free memory from unencoded data
        if(pngDataUncompressed)
            { free(pngDataUncompressed); }                          // Free memory from uncompressed data if existing
    }
    else
    {
        GUI_SERVICE_LOG("GUI Service: Loading wallpaper failed, entered file format is not supported \"%s\"", fn);
        lv_disp_set_bg_image(lv_disp_get_default(),NULL);
        lv_disp_set_bg_color(lv_disp_get_default(),lv_color_black());                // If no file found, set background to black
        return false;
    }

    // Set loaded image as wallpaper
    lv_disp_set_bg_image(lv_disp_get_default(), &wallpaperImage);
    lv_disp_set_bg_opa(lv_disp_get_default(), LV_OPA_COVER);

    
    // Calc average of image
    uint32_t averageColorUint=0;
    for(uint32_t h=0; h < (HAL_DISPLAY_HEIGHT * HAL_DISPLAY_WIDTH * sizeof(lv_color_t)); h += sizeof(lv_color_t))
    {
        #ifdef LV_COLOR_16_SWAP
            // Switch from "GB RG" to "RG GB"
            uint16_t value = (_wallpaperImageData[h+1]<<8) | _wallpaperImageData[h];
        #else
            // "RG GB"
            uint16_t value = (_wallpaperImageData[h]<<8) | _wallpaperImageData[h+1];
        #endif

        // If value is black, change it to white, else use the actual value;
        // If the picture is mostly dark, it will also make the font to dark, so with this trick I can avoid it
        averageColorUint += value == lv_color_black().full ? lv_color_white().full : value;
    }
    averageColorUint /= (HAL_DISPLAY_HEIGHT * HAL_DISPLAY_WIDTH);
    
    // Switch from "RG GB" to "GB RG"
    #ifdef LV_COLOR_16_SWAP
        averageColorUint = (averageColorUint<<8) | (averageColorUint>>8);
    #endif

    // Change the weight of the colors 
    lv_color_t averageColor;
    averageColor.full = averageColorUint;
    averageColor.ch.red /= 3;
    averageColor.ch.green_h /= 3;
    averageColor.ch.green_h /= 3;
    averageColor.ch.blue /= 3;

    // Calculate average color based off white
    fontColor.full = lv_color_white().full - averageColor.full;
    GUI_WALLPAPER_LOADER_LOG("Wallpaper: Calc average value: 0x%04x, new font color: 0x%04x",averageColor.full, fontColor.full);

    return true;
}