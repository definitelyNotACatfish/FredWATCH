SET(SOURCES screens/ui_flashLight.c
    ui.c
    components/ui_comp_hook.c
    ui_helpers.c
    images/ui_img_flashlight_png.c
    fonts/ui_font_robotoFlashLightDefault.c)

add_library(ui ${SOURCES})
