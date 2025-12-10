# Replace wrong instructions with correct ones

import os


# Open function to open the file "ui.c"
path = "./ui.c"
file1 = open(path)

# Reading from file
stream = file1.read()
file1.close()

# Remove ui_comp.h
stream = stream.replace("#include \"ui_comp.h\"","")

# Change ui_init to ui_init1
stream = stream.replace("void ui_init(void)","void ui_init_weatherApp(void)")

# add weatherListHourly variables
replacement = """
lv_obj_t * ui_weatherAppRight;
// Add weatherListHourly, to access it from ui_events.cpp
lv_obj_t * weatherListHourly;

"""
stream = stream.replace("lv_obj_t * ui_weatherAppRight;",replacement)


if os.path.exists(path):
    os.remove(path)
else:
    print("Can not delete the file UI.c as it doesn't exists")

file1 = open(path,"x")
file1.write(stream)
file1.close()

print("UI.c updated!")



# Open function to open the file "./screens/ui_weatherAppRight.c"
path = "./screens/ui_weatherAppRight.c"
file1 = open(path)

# Reading from file
stream = file1.read()
file1.close()

# add weatherListHourly list
replacement = """
    ui_weatherAppRight = lv_obj_create(NULL);

    /*Create a apps list*/
    weatherListHourly = lv_list_create(ui_weatherAppRight);
    lv_obj_add_flag(weatherListHourly,LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_clear_flag(weatherListHourly,LV_OBJ_FLAG_SCROLL_ELASTIC);
    lv_obj_set_style_border_width(weatherListHourly, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(weatherListHourly, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(weatherListHourly, 245, LV_STATE_DEFAULT);
    lv_obj_set_width(weatherListHourly, 240);
    lv_obj_set_height(weatherListHourly, 240);
    lv_obj_set_x(weatherListHourly, 0);
    lv_obj_set_y(weatherListHourly, 0);
    lv_obj_set_align(weatherListHourly, LV_ALIGN_TOP_LEFT);
"""

stream = stream.replace("ui_weatherAppRight = lv_obj_create(NULL);",replacement)

if os.path.exists(path):
    os.remove(path)
else:
    print("Can not delete the file ./screens/ui_weatherAppRight.c as it doesn't exists")

file1 = open(path,"x")
file1.write(stream)
file1.close()

print("./screens/ui_weatherAppRight.c updated!")



# Open function to open the file "ui.h"
path = "./ui.h"
file1 = open(path)

# Reading from file
stream = file1.read()
file1.close()

stream = stream.replace("#include \"lvgl.h\"","#include \"hal/driver/LVGL/lvgl/lvgl.h\"")
stream = stream.replace("void ui_init(void);","void ui_init_weatherApp(void);")

# add weatherListHourly variables
replacement = """
extern lv_obj_t * ui_weatherAppRight;

// Add weatherListHourly as extern, to access it from ui_events.cpp
extern lv_obj_t * weatherListHourly;

"""
stream = stream.replace("extern lv_obj_t * ui_weatherAppRight;",replacement)


if os.path.exists(path):
    os.remove(path)
else:
    print("Can not delete the file ui.h as it doesn't exists")

file1 = open(path,"x")
file1.write(stream)
file1.close()

print("ui.h updated!")



if os.path.exists("./ui_helpers.c"):
    os.remove("./ui_helpers.c")
else:
    print("Can not delete the file ./ui_helpers.c as it doesn't exists")
