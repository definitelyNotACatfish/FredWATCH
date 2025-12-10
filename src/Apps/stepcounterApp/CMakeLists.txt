SET(SOURCES screens/ui_stepcounterApp.c
    ui.c
    components/ui_comp_hook.c
    ui_helpers.c
    images/ui_img_step_png.c
    fonts/ui_font_stepcounterAppClose.c
    fonts/ui_font_stepcounterAppDefault.c
    fonts/ui_font_stepcounterAppLabelChart.c)

add_library(ui ${SOURCES})
