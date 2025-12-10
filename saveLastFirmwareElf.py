src = ".pio/build/ttgo-t-watch/firmware.elf"
dst = "test/firmware.elf"

from shutil import copyfile
copyfile(src, dst)