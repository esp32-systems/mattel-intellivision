#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      machine.py
#       Purpose :   What belongs to the Intellivision in control.py.
#       Date :      27th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       control.py is the same in every emulator. The settings, and what they do, are at its start.
#
# *******************************************************************************************
# *******************************************************************************************

from control import *

NAME = "the Intellivision"
GREETING = "INTVCONTROL"
ROMS = "mattel-intellivision"
HAS = "try sound regs joy menu"
FRAME_RATE = 1e6 / 16688   # 59.92 frames a second
PARTS = [("machine","the CPU, the STIC and the Intellivoice"),("video","drawing the lines that have changed"),
         ("control","control.py's commands"),
         ("menu","the menu and the special keys"),("update","COMUpdate : USB and keyboard polling")]
REGISTERS = ["R{0}".format(i) for i in range(8)] + ["FLAGS"]
REGISTER_ROW = 9
FLAGS = ("FLAGS","SZOCID")
START_DIRECTORY = "/software/mattel-intellivision"

DIRECTIONS = "n nne ne ene e ese se sse s ssw sw wsw w wnw nw nnw".split()      # The disc
CONTROLS = dict(zip(DIRECTIONS,(0xFB,0xEB,0xE9,0xF9,0xFD,0xED,0xEC,0xFC,0xFE,0xEE,0xE6,0xF6,0xF7,0xE7,0xE3,0xF3)))
CONTROLS.update(zip("0 1 2 3 4 5 6 7 8 9 clear enter".split(),(0xB7,0x7E,0xBE,0xDE,0x7D,0xBD,0xDD,0x7B,0xBB,0xDB,0x77,0xD7)))
CONTROLS.update({ "top":0x5F,"ll":0x9F,"lr":0x3F })

JOYSTICK = { name:0xFF - value for name,value in CONTROLS.items() }

@Command("cart [name | -]","what cartridge is in, or change it","media",(0,1))
def Cart(link,storage,words,args):
    if words and words[0] != "?":                                               # (? once asked what is in.)
        link.Command("CART",*([] if words[0].lower() in ("-","none") else [ Name(words[0]) ]),timeout = 60)
    ShowIn("cartridge",Text(link.Command("GETCART")))

@Command("start <file>","put in a cartridge that is on the storage, and start it","media",(1,1))
def Start(link,storage,words,args):
    link.Command("CART",Name(words[0]),timeout = 60)

def Joystick(link,player,bits):                                                 # What is on the port : a 0 is pressed
    link.Command("HOLD",player,"{0:X}".format(0xFF - (bits & 0xFF)),"0")

@Command("peek <address> [count]","show memory, as the CPU sees it : words of 16 bits","memory",(1,2))
def Peek(link,storage,words,args):
    address,count = Number(words[0]),Number(words[1]) if len(words) > 1 else 0x40
    text = "".join(link.Command("PEEK","{0:X}".format(address + i),"{0:X}".format(min(count - i,CHUNK // 2))) for i in range(0,count,CHUNK // 2))
    for i in range(0,count,8):
        print("{0:04X}  {1}".format((address + i) & 0xFFFF," ".join(text[j * 4:j * 4 + 4] for j in range(i,min(i + 8,count)))))

@Command("poke <address> <word> ...","change memory","memory",(2,MANY))
def Poke(link,storage,words,args):
    link.Command("POKE","{0:X}".format(Number(words[0])),"".join("{0:04X}".format(Number(w) & 0xFFFF) for w in words[1:]))

Setting("ecs","the ECS's hardware ; changing it resets")
Setting("voice","the Intellivoice ; changing it resets")
Setting("skip","go past the title screen without a key ; changing it resets")
