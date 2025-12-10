# Replace wrong instructions with correct ones

import os








# Open function to open the file "ui.c"
path = "./ui.c"
file1 = open(path)

# Reading from file
stream = file1.read()
file1.close()

# Remove ui_helper.h
stream = stream.replace("#include \"ui_helpers.h\"","")

# Remove ui_comp.h
stream = stream.replace("#include \"ui_comp.h\"","")
stream = stream.replace("void ui_init( void )","void ui_init_aboutApp(void)")

if os.path.exists(path):
    os.remove(path)
else:
    print("Can not delete the file UI.c as it doesn't exists")

file1 = open(path,"x")
file1.write(stream)
file1.close()

print("UI.c updated!")














# Open function to open the file "ui.h"
path = "./ui.h"
file1 = open(path)

# Reading from file
stream = file1.read()
file1.close()


# Remove ui_helper.h
stream = stream.replace("#include \"ui_helpers.h\"","")

stream = stream.replace("#include \"lvgl.h\"","#include \"hal/driver/LVGL/lvgl/lvgl.h\"")
stream = stream.replace("void ui_init(void);","void ui_init_aboutApp(void);")

if os.path.exists(path):
    os.remove(path)
else:
    print("Can not delete the file ui.h as it doesn't exists")

file1 = open(path,"x")
file1.write(stream)
file1.close()

print("ui.h updated!")









# Open function to open the file "ui_aboutApp.c"
path = "./screens/ui_aboutApp.c"
file1 = open(path)

# Reading from file
stream = file1.read()
file1.close()

replacement = """
ui_aboutApp = lv_obj_create(NULL);
lv_obj_add_flag(ui_aboutApp, LV_OBJ_FLAG_SCROLLABLE);
"""

stream = stream.replace("ui_aboutApp = lv_obj_create(NULL);",replacement)

if os.path.exists(path):
    os.remove(path)
else:
    print("Can not delete the file " + path + ", it doesn't exists")

file1 = open(path,"x")
file1.write(stream)
file1.close()

print(path + " updated!")










if os.path.exists("./ui_helpers.c"):
    os.remove("./ui_helpers.c")
else:
    print("Can not delete the file ./ui_helpers.c as it doesn't exists")









if os.path.exists("./ui_helpers.h"):
    os.remove("./ui_helpers.h")
else:
    print("Can not delete the file ./ui_helpers.h as it doesn't exists")