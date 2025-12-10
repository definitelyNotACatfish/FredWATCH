SET(SOURCES screens/ui_wifiApp.c
    ui.c
    components/ui_comp_hook.c
    ui_helpers.c
    images/ui_img_wifiicon_png.c
    fonts/ui_font_robotoWifiApp.c
    fonts/ui_font_robotoWifiAppCloseButton.c)

add_library(ui ${SOURCES})
