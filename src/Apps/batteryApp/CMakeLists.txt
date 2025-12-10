SET(SOURCES screens/ui_batteryApp.c
    ui.c
    components/ui_comp_hook.c
    ui_helpers.c
    images/ui_img_batteryblank_png.c
    images/ui_img_batteryinsert_png.c
    images/ui_img_batterysymbol_png.c
    fonts/ui_font_batteryAppDefault.c)

add_library(ui ${SOURCES})
