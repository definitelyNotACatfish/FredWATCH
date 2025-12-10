// $Author: FKSN $
// $Change: $
// $DateTime: 22.08.2023 $
//
// Creator: 
// Compiler: PlatformIO 
//-----------------------------------------------------------------------------

#ifndef WALLPAPER_LOADER_H_
#define WALLPAPER_LOADER_H_

//==============================================================================
// Includes
//------------------------------------------------------------------------------
#include "../GuiService.hpp"
#include "../ui.h"

//==============================================================================
// Global Defines
//------------------------------------------------------------------------------

#define ENABLE_WALLPAPER_LOADER_DEBUG_OUTPUT

#ifdef ENABLE_WALLPAPER_LOADER_DEBUG_OUTPUT
    #define GUI_WALLPAPER_LOADER_LOG(fmt,...) (LOG(fmt,##__VA_ARGS__))
    #define GUI_WALLPAPER_LOADER_FLUSH() LOG_FLUSH()
#else
    #define GUI_WALLPAPER_LOADER_LOG(fmt,...)
    #define GUI_WALLPAPER_LOADER_FLUSH()
#endif


//==============================================================================
// Functions
//------------------------------------------------------------------------------
class Kernel::GuiServiceClass::WallpaperLoaderClass
{
    ////////////////////////////////////////
    // Private
    ////////////////////////////////////////
    private:
    static Kernel::GuiServiceClass::WallpaperLoaderClass *_instance;
    WallpaperLoaderClass();

    char *_wallpaperImageData;                                                      // Pointer to the external RAM location needs to be static, where the data for _wallpaperImage lies


    ////////////////////////////////////////
    // Public
    ////////////////////////////////////////
    public:    
    bool load(const char *pathToImage);

    lv_color_t fontColor;                                                          // Font color based on average background image color
    lv_img_dsc_t wallpaperImage;                                                   // Main wallpaper image, needs to be static to avoid memory overflow


    WallpaperLoaderClass(WallpaperLoaderClass const&) = delete;                    // We don't want Constructor outside
    void operator=(WallpaperLoaderClass const&)  = delete;                         // We don't want new accessible
    static class Kernel::GuiServiceClass::WallpaperLoaderClass *getInstance()      // Get the current _instance
    {
        if (!_instance)
            _instance = new Kernel::GuiServiceClass::WallpaperLoaderClass();
        return _instance;
    }
};




#endif


