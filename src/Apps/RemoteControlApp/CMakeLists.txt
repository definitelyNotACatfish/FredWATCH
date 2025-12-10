SET(SOURCES screens/ui_remoteControlAppRoot.c
    screens/ui_ScanUpnp.c
    ui.c
    components/ui_comp_hook.c
    ui_helpers.c
    images/ui_img_remoteimage_png.c
    images/ui_img_refreshupnp_png.c
    images/ui_img_remotecontrolicon_png.c
    fonts/ui_font_robotoRemoteControlDefault.c)

add_library(ui ${SOURCES})
