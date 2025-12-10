# This programm uses addr2line from ESP to create human readable backtraces from programcounter:stackpointer pairs
# FKSN 12.03.2022
import os

elf_file = 'C:/Users/Frederik/Desktop/localGit/FredWATCH/.pio/build/ttgo-t-watch/firmware.elf'
addr2line = 'C:/Users/Frederik/.platformio/packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-addr2line.exe'

traceroute = ''

# Build the call string
call = addr2line + " -f -a -p" + " -e " + elf_file + " " + traceroute

print(os.system(call))



