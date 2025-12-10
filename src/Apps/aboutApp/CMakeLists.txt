SET(SOURCES screens/ui_aboutApp.c
    ui.c
    components/ui_comp_hook.c
    ui_helpers.c
    images/ui_img_about_png.c
    fonts/ui_font_robotoAboutapp.c)

add_library(ui ${SOURCES})
