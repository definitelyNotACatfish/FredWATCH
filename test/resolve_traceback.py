# This programm uses addr2line from ESP to create human readable backtraces from programcounter:stackpointer pairs
# FKSN 12.03.2022
import os

elf_file = './firmware.elf'
addr2line = 'C:/Users/Frederik/.platformio/packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-addr2line.exe'

traceroute = '0x4008569C:0x3FFBE960 0x400963F9:0x3FFBE980 0x4009CD05:0x3FFBE9A0 0x401DC5F8:0x3FFBEA10 0x40086D59:0x3FFBEA40 0x401E20CE:0x3FFDA090 0x401E3F82:0x3FFDA100 0x401FDE5A:0x3FFDA1A0 0x4015C2A2:0x3FFDA220 0x40128997:0x3FFDA290 0x40128AB2:0x3FFDA2B0 0x40128B27:0x3FFDA350 '

# Build the call string
call = addr2line + " -f -a -p" + " -e " + elf_file + " " + traceroute

print(os.system(call))



