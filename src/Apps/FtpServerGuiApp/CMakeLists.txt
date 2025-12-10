SET(SOURCES screens/ui_ftpGuiServerApp.c
    ui.c
    components/ui_comp_hook.c
    ui_helpers.c
    ui_events.cpp
    images/ui_img_ftpicon_png.c
    fonts/ui_font_robotoftpServerGui.c)

add_library(ui ${SOURCES})
