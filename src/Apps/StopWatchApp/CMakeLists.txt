SET(SOURCES screens/ui_StopWatchRoot.c
    screens/ui_StopWatchTimer.c
    ui.c
    components/ui_comp_hook.c
    ui_helpers.c
    ui_events.cpp
    images/ui_img_start_png.c
    images/ui_img_reset_png.c
    images/ui_img_clock_png.c
    images/ui_img_stop_png.c
    fonts/ui_font_RobotoCloseButton.c
    fonts/ui_font_RobotoNumbersRoller.c
    fonts/ui_font_RobotoNumbersStopWatch.c
    fonts/ui_font_RobotoStepWatchDefault.c)

add_library(ui ${SOURCES})
