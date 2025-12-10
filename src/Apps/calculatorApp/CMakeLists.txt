SET(SOURCES screens/ui_calcAppRoot.c
    ui.c
    components/ui_comp_hook.c
    ui_helpers.c
    ui_events.cpp
    images/ui_img_back_png.c
    images/ui_img_rootsign_png.c
    images/ui_img_calculator_png.c
    fonts/ui_font_robotoCloseButton.c
    fonts/ui_font_robotoDefaultCalcApp.c)

add_library(ui ${SOURCES})
