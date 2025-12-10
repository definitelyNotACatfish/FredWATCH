SET(SOURCES screens/ui_touchPadTesterApp.c
    ui.c
    components/ui_comp_hook.c
    ui_helpers.c
    ui_events.cpp
    images/ui_img_pencil_png.c
    fonts/ui_font_robotoTouchPadTester.c
    fonts/ui_font_robotoTouchPad.c)

add_library(ui ${SOURCES})
