SET(SOURCES screens/ui_weatherApp.c
    screens/ui_weatherAppRight.c
    screens/ui_weatherAppLeft.c
    screens/ui_weatherAppBottom.c
    ui.c
    components/ui_comp_hook.c
    ui_helpers.c
    ui_events.cpp
    images/ui_img_weathercodeicons_noicon_png.c
    images/ui_img_sunrise_png.c
    images/ui_img_sunset_png.c
    images/ui_img_refresh_png.c
    images/ui_img_wind_png.c
    images/ui_img_rain_png.c
    images/ui_img_weathercodeicons_thunderstormhail_png.c
    images/ui_img_weathercodeicons_clearnight_png.c
    images/ui_img_weathercodeicons_cloudynight_png.c
    images/ui_img_weathercodeicons_drizzle_png.c
    images/ui_img_weathercodeicons_foggy_png.c
    images/ui_img_weathercodeicons_heavycloudysun_png.c
    images/ui_img_weathercodeicons_lightcloudysun_png.c
    images/ui_img_weathercodeicons_rain_png.c
    images/ui_img_weathercodeicons_snow_png.c
    images/ui_img_weathercodeicons_snowshower_png.c
    images/ui_img_weathercodeicons_sunny_png.c
    images/ui_img_weathercodeicons_sunnydrizzle_png.c
    images/ui_img_weathercodeicons_thunderstorm_png.c
    images/ui_img_weathercodeicons_windy_png.c
    images/ui_img_weathericon_png.c
    fonts/ui_font_robotoBoldXbutton.c
    fonts/ui_font_robotoDateForecast.c
    fonts/ui_font_robotoDefault.c
    fonts/ui_font_robotoTemperature.c)

add_library(ui ${SOURCES})
