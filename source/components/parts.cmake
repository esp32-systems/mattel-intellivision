# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      parts.cmake
#       Purpose :   What the library is made of, on the board and on the PC.
#       Date :      11th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       Each part is a directory here, or in source/shared : systems or parts. They are in the order that their
#       include files are looked for. source/shared/environment/parts.cmake uses this.
#
set(LIBRARY_PARTS common display usb hid keyboard sound storage roms cpu1610 stic ay8914 sp0256 intellivision network control)
set(LIBRARY_DEBUGGER cpu1610/debugger)
