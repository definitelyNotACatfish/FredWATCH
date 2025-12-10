SET(SOURCES screens/ui_gpsApp.c
    ui.c
    components/ui_comp_hook.c
    ui_helpers.c
    ui_events.cpp
    images/ui_img_951089634.c
    fonts/ui_font_robotoGpsDefault.c)

add_library(ui ${SOURCES})
