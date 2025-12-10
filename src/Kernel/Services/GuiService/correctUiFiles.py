# Replace wrong instructions with correct ones

import os



# Open function to open the file "ui_mainscreen.c"
path = "./screens/ui_mainscreen.c"
file1 = open(path)

# Reading from file
stream = file1.read()
file1.close()

# Replace wrong opa for labels
stream = stream.replace("lv_obj_set_style_opa(ui_mainLabelTimeHours,","lv_obj_set_style_text_opa(ui_mainLabelTimeHours,")
stream = stream.replace("lv_obj_set_style_opa(ui_mainLabelDate,","lv_obj_set_style_text_opa(ui_mainLabelDate,")
stream = stream.replace("lv_obj_set_style_opa(ui_mainLabelStepcounter,","lv_obj_set_style_text_opa(ui_mainLabelStepcounter,")
stream = stream.replace("lv_obj_set_style_opa(ui_mainLabelTimeSeconds,","lv_obj_set_style_text_opa(ui_mainLabelTimeSeconds,")
stream = stream.replace("lv_obj_set_style_opa(ui_mainLabelTimeMinutes,","lv_obj_set_style_text_opa(ui_mainLabelTimeMinutes,")
stream = stream.replace("lv_obj_set_style_opa(ui_mainLabelDateDay,","lv_obj_set_style_text_opa(ui_mainLabelDateDay,")

# Replace wrong opa for images
stream = stream.replace("lv_obj_set_style_opa(ui_mainImgWifiMin,","lv_obj_set_style_text_opa(ui_mainImgWifiMin,")
stream = stream.replace("lv_obj_set_style_opa(ui_mainImgLocationMin,","lv_obj_set_style_text_opa(ui_mainImgLocationMin,")
stream = stream.replace("lv_obj_set_style_opa(ui_mainImgBluetoothMin,","lv_obj_set_style_text_opa(ui_mainImgBluetoothMin,")
stream = stream.replace("lv_obj_set_style_opa(ui_mainImgStepcounterMin,","lv_obj_set_style_text_opa(ui_mainImgStepcounterMin,")
stream = stream.replace("lv_obj_set_style_opa(ui_mainImgBatteryMin,","lv_obj_set_style_text_opa(ui_mainImgBatteryMin,")

if os.path.exists(path):
    os.remove(path)
else:
    print("Can not delete the file " + path + " as it doesn't exists")

file1 = open(path,"x")
file1.write(stream)
file1.close()

print(path + " updated!")







path = "./screens/ui_appsScreen.c"
file1 = open(path)

# Reading from file
stream = file1.read()
file1.close()


# add appList list
replacement = """
    ui_appsScreen = lv_obj_create(NULL);

    /*Create a apps list*/
    appList = lv_list_create(ui_appsScreen);
    lv_obj_add_flag(appList,LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_clear_flag(appList,LV_OBJ_FLAG_SCROLL_ELASTIC);
    lv_obj_set_style_border_width(appList, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(appList, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(appList, 245, LV_STATE_DEFAULT);
    lv_obj_set_width(appList, 240);
    lv_obj_set_height(appList, 240);
    lv_obj_set_x(appList, 0);
    lv_obj_set_y(appList, 0);
    lv_obj_set_align(appList, LV_ALIGN_TOP_MID);
"""
stream = stream.replace("ui_appsScreen = lv_obj_create(NULL);",replacement)

if os.path.exists(path):
    os.remove(path)
else:
    print("Can not delete the file " + path + " as it doesn't exists")

file1 = open(path,"x")
file1.write(stream)
file1.close()

print(path + " updated!")









path = "./screens/ui_notificationScreen.c"
file1 = open(path)

# Reading from file
stream = file1.read()
file1.close()


# add notificationList list
replacement = """
    ui_notificationScreen = lv_obj_create(NULL);

    /*Create a apps list*/
    notificationList = lv_list_create(ui_notificationScreen);
    lv_obj_add_flag(notificationList,LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_clear_flag(notificationList,LV_OBJ_FLAG_SCROLL_ELASTIC);
    lv_obj_set_style_border_width(notificationList, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(notificationList, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(notificationList, 245, LV_STATE_DEFAULT);
    lv_obj_set_width(notificationList, 240);
    lv_obj_set_height(notificationList, 240);
    lv_obj_set_x(notificationList, 0);
    lv_obj_set_y(notificationList, 0);
    lv_obj_set_align(notificationList, LV_ALIGN_TOP_MID);
"""
stream = stream.replace("ui_notificationScreen = lv_obj_create(NULL);",replacement)

if os.path.exists(path):
    os.remove(path)
else:
    print("Can not delete the file " + path + " as it doesn't exists")

file1 = open(path,"x")
file1.write(stream)
file1.close()

print(path + " updated!")









# Open function to open the file "ui.c"
path = "./ui.c"
file1 = open(path)

# Reading from file
stream = file1.read()
file1.close()


# add appList variables
replacement = """
lv_obj_t *ui_appsScreen;
// Add appList, to access it from ui_events.cpp
lv_obj_t * appList;

"""
stream = stream.replace("lv_obj_t *ui_appsScreen;",replacement)


# add notificationScreen variables
replacement = """
lv_obj_t *ui_notificationScreen;
// Add notificationList as extern, to access it from ui_events.cpp
lv_obj_t *notificationList;

"""
stream = stream.replace("lv_obj_t *ui_notificationScreen;",replacement)


# Add transparancy to all screens
replacement = """
    lv_disp_load_scr( ui_leftScreen);

    // Additional settings loaded because Studio does not implement them
    lv_obj_set_style_bg_opa(ui_mainScreen, LV_OPA_TRANSP, LV_STATE_DEFAULT);                    // Make background transparent
    lv_obj_set_style_bg_opa(ui_notificationScreen, LV_OPA_TRANSP, LV_STATE_DEFAULT);                    // Make background transparent
    lv_obj_set_style_bg_opa(ui_leftScreen, LV_OPA_TRANSP, LV_STATE_DEFAULT);                    // Make background transparent
    lv_obj_set_style_bg_opa(ui_appsScreen, LV_OPA_TRANSP, LV_STATE_DEFAULT);                    // Make background transparent
    lv_obj_set_style_bg_opa(ui_statusbarScreen, LV_OPA_TRANSP, LV_STATE_DEFAULT);                    // Make background transparent
"""

stream = stream.replace("lv_disp_load_scr( ui_leftScreen);",replacement)


if os.path.exists(path):
    os.remove(path)
else:
    print("Can not delete the file " + path + " as it doesn't exists")

file1 = open(path,"x")
file1.write(stream)
file1.close()

print(path + " updated!")







# Open function to open the file "ui.h"
path = "./ui.h"
file1 = open(path)

# Reading from file
stream = file1.read()
file1.close()

stream = stream.replace("#include \"lvgl.h\"","#include \"hal/driver/LVGL/lvgl/lvgl.h\"")

# add appList variables
replacement = """
extern lv_obj_t *ui_appsScreen;

// Add appList as extern, to access it from ui_events.cpp
extern lv_obj_t *appList;

"""
stream = stream.replace("extern lv_obj_t *ui_appsScreen;",replacement)


# add notificationScreen variables
replacement = """
extern lv_obj_t *ui_notificationScreen;

// Add notificationList as extern, to access it from ui_events.cpp
extern lv_obj_t *notificationList;

"""
stream = stream.replace("extern lv_obj_t *ui_notificationScreen;",replacement)



if os.path.exists(path):
    os.remove(path)
else:
    print("Can not delete the file " + path + " as it doesn't exists")

file1 = open(path,"x")
file1.write(stream)
file1.close()

print(path +" updated!")
