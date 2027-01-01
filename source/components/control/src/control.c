// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      control.c
//      Purpose :   Control of the Intellivision from the PC, over the serial link.
//      Date :      19th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A program on the PC (source/scripts/control.py) sends commands over the serial
//      link : on the board the USB-C port the log uses, in the runtime a TCP port (-control).
//      They are done by CTLUpdate(), between the Intellivision's frames. (From the C65 emulator's.)
//
//      A command is a line of text : a word, then its arguments, separated by spaces. Every
//      number, and every name or data, is in hex (names and data as two digits a byte), so
//      nothing needs quoting. The reply is a line : "OK", perhaps followed by a space and
//      the answer, or "ERR" and a message.
//
//      HELLO                       Start : the log is turned off. OK INTVCONTROL <version>
//      BYE                         End : the log is turned on again (also after 10s silence).
//      STATUS                      OK <paused> <frames to run> <frame count>
//      DIR <dir>                   OK <entries> : each <D or F>:<size>:<name>, comma separated
//      READ <file> <offset> <n>    OK <data> : up to n bytes (n up to 4096) from offset
//      WRITE <file> <offset> <data>   Write into an existing file (extending it at its end)
//      CREATE <file>               A new empty file (replacing any)
//      DELETE <file>               Delete a file, or an empty directory
//      RENAME <old> <new>
//      MKDIR <dir>
//      CART [<file>]               Put a cartridge (on the storage) in, and reset ; alone, take it out
//      GETCART                     OK <name> : its file (none : OK and no name)
//      REGS                        OK <r0> ... <r7> <flags> : flags bits S Z O C I D (5-0)
//      SETREG <reg> <value>        R0-R7
//      PEEK <address> <n>          OK <words> : up to 2048 words (4 digits each), with no effect on the hardware
//      POKE <address> <words>      As if the CPU did
//      HOLD <player> <value> <frames>   What a hand controller (0 left, 1 right) puts on its port : 0 bits are
//                                  pressed, FF is nothing. 0 frames : until changed
//      ECS [n], VOICE [n], SKIP [n]   The ECS's hardware, the Intellivoice, and going past the title : 1 or 0.
//                                  OK <n>. Changing one resets
//      RUN <frames>                Run that many frames, then pause
//      RESET                       Reset the Intellivision (the cartridge stays in)
//      PAUSE, RESUME               Stop and start it
//      KEYS <modifiers> [codes]    Hold these USB keys (hex pairs, 6 at most), until the next KEYS
//      MENU                        OK, and if the menu is open the row chosen and its text, 40 x 20
//      SOUND                       OK <data> : the last 10ms played, 16 bit samples, left, right
//      LINE <y>                    OK <count><colour>... : a line of the display (720), count 3
//                                  digits, colour 6 (red, green, blue) ; or = as the one above
//      SPEED [n]                   Speed : 1-16 times, 0 flat out. OK <speed>
//      STATS                       OK <us> <cycles> <us busy> <frames> <drawn> <free memory>
//      PROFILE                     OK <cycles a second> <machine> <video> <control> <menu> <update> : the main loop's
//                                  time, in cycles, totals
//      TASKS                       OK <name>:<core>:<us>, ... since the last TASKS (the board)
//

#include <string.h>
#include <ctype.h>
#include "control_module.h"
#include "cpu_module.h"
#include "intv_module.h"
#include "keyboard_module.h"
#include "sound_module.h"
#include "storage_module.h"
#include "display_module.h"

#define VERSION         (1)
#define MAX_DATA        (4096)                                                      // Bytes a command or reply carries
#define LINE_SIZE       (DSP_WIDTH * 9 + 64)                                        // (A LINE, with every pixel different)
#define TIMEOUT_MS      (10000)                                                     // Silence : the log comes back.
#define TIME_SLICE_MS   (20)                                                        // Longest CTLUpdate() runs for

static char command[LINE_SIZE];                                                     // The line coming in
static int commandLength = 0;
static char reply[LINE_SIZE];                                                       // The line going out
static uint8_t data[MAX_DATA];
static bool connected = false;
static uint32_t lastCommand;

// *******************************************************************************************
//
//                                      Arguments
//
// *******************************************************************************************

static char *arguments[4];
static int argumentCount;

#define CTL_OWN_Zero
#define CTL_OWN_Report
#define CTL_OWN_Profile
#define CTL_OWN_Network
#define CTL_NO_Zero
#define CTL_NO_Report
#define CTL_NO_Network
static bool waiting = false;                                                        // For the ROMs : there is no machine
static const CTLMENU *menu = NULL;
#include "control_shared.h"

// *******************************************************************************************
//
//                                      Intellivision commands
//
// *******************************************************************************************

static void _Cartridge(void) {
    char name[FS_MAXFILENAMESIZE+1];
    if (argumentCount < 2) { INVInsertCartridge(NULL);_Reply("OK");return; }
    if (!_Name(1,name)) { _Error("name",0);return; }
    if (!INVInsertCartridge(name)) { _Error("not a cartridge",0);return; }
    _Reply("OK");
}

static void _GetCartridge(void) {
    const char *name = INVGetCartridge();
    _Reply("OK");
    if (name != NULL) { strcat(reply," ");_AddHex((const uint8_t *)name,strlen(name)); }
}

static void _Registers(void) {
    _Reply("OK");
    for (int i = 0;i < 8;i++) _AddText(" %04X",cpu1610.r[i]);
    _AddText(" %02X",(cpu1610.s << 5) | (cpu1610.z << 4) | (cpu1610.o << 3) | (cpu1610.c << 2) | (cpu1610.intEnable << 1) | cpu1610.doubleByte);
}

static void _SetRegister(void) {
    uint32_t value;
    if (argumentCount < 3 || !_Number(2,&value)) { _Error("arguments",0);return; }
    const char *r = arguments[1];
    if (toupper(r[0]) != 'R' || r[1] < '0' || r[1] > '7' || r[2] != '\0') { _Error("register",0);return; }
    cpu1610.r[r[1] - '0'] = value;
    _Reply("OK");
}

static void _Peek(void) {
    uint32_t address,count;
    if (!_Number(1,&address) || !_Number(2,&count) || count > MAX_DATA / 2) { _Error("arguments",0);return; }
    for (uint32_t i = 0;i < count;i++) {
        const uint16_t w = INVPeek(address + i);
        data[i * 2] = w >> 8;data[i * 2 + 1] = w & 0xFF;
    }
    _Reply("OK ");
    _AddHex(data,count * 2);
}

static void _Poke(void) {
    uint32_t address;
    const int count = _Bytes(2,data,MAX_DATA);
    if (!_Number(1,&address) || count < 0 || (count & 1)) { _Error("arguments",0);return; }
    for (int i = 0;i < count;i += 2) CPUWrite(address + i / 2,(data[i] << 8) | data[i + 1]);
    _Reply("OK");
}

static void _Hold(void) {
    uint32_t player,value,frames;
    if (!_Number(1,&player) || player > 1 || !_Number(2,&value) || value > 0xFF || !_Number(3,&frames)) { _Error("arguments",0);return; }
    INVHoldControls(player,value,frames);
    _Reply("OK");
}

//
//      ECS, VOICE and SKIP.
//
static void _Setting(int (*get)(void),void (*set)(int)) {
    uint32_t n;
    if (argumentCount > 1) {
        if (!_Number(1,&n) || n > 1) { _Error("arguments",0);return; }
        if ((int)n != get()) set(n);
    }
    _Reply("OK");_AddText(" %X",get());
}

static void _Speed(void) {
    uint32_t n;
    if (argumentCount > 1) {
        if (!_Number(1,&n) || n > INV_MAX_SPEED) { _Error("arguments",0);return; }
        INVSetSpeed(n);
    }
    _Reply("OK");_AddText(" %X",INVGetSpeed());
}

static void _AddHex64(int64_t v) {                                                  // " <hex>", or " -1"
    int n = strlen(reply);
    if (v < 0) snprintf(reply + n,LINE_SIZE - n," -1");
    else snprintf(reply + n,LINE_SIZE - n," %llX",(unsigned long long)v);
}

static void _Statistics(void) {
    _Reply("OK");
    _AddHex64(COMClockMicroseconds());_AddHex64(cpu1610.cycles);_AddHex64(invBusyMicroseconds);
    _AddText(" %X",INVGetFrameCount());_AddText(" %X",INVGetFramesDrawn());_AddText(" %X",COMGetFreeSystemMemory());
}

static void _Profile(void) {
    _Reply("OK");
    _AddText(" %X",INVCycleRate());
    for (int i = 0;i < PROF_COUNT;i++) _AddHex64(invProfile[i]);
}

void CTLSetMenu(const CTLMENU *m) { menu = m; }

static void _Menu(void) {
    _Reply("OK");
    if (menu == NULL || !menu->isOpen()) return;
    _AddText(" %X ",menu->selected());
    for (int row = 0;row < menu->rows;row++) _AddHex((const uint8_t *)menu->text(row),menu->columns);
}

static void _Run(void) {
    uint32_t frames;
    if (!_Number(1,&frames)) { _Error("arguments",0);return; }
    INVRunFrames(frames);
    INVDrawNextFrame();                                                              // (So a picture is of now.)
    _Reply("OK");
}

// *******************************************************************************************
//
//                                      Commands
//
// *******************************************************************************************

static void _Execute(void) {
    argumentCount = 0;                                                              // Split into words.
    char *p = command;
    while (*p != '\0' && argumentCount < 4) {
        while (*p == ' ') p++;
        if (*p == '\0') break;
        arguments[argumentCount++] = p;
        while (*p != ' ' && *p != '\0') p++;
        if (*p == ' ') *p++ = '\0';
    }
    if (argumentCount == 0) return;                                                 // (Blank : no reply.)
    char *word = arguments[0];
    for (char *q = word;*q != '\0';q++) *q = toupper(*q);
    if (strcmp(word,"HELLO") == 0) {
        connected = true;COMSetLogging(false);
        snprintf(reply,LINE_SIZE,"OK INTVCONTROL %d",VERSION);
    } else if (!connected) {                                                        // Anything else first : ignored.
        return;
    } else if (waiting && strcmp(word,"STATUS") == 0) { _Reply("OK 1 0 0");         // Paused
    } else if (waiting && !_IsForFiles(word)) { _Error("it isn't ready",0);
    } else if (strcmp(word,"BYE") == 0) { _Reply("OK"); }
    else if (strcmp(word,"STATUS") == 0) { _Reply("OK");_AddText(" %d",INVIsPaused());_AddText(" %X",INVFramesLeft());_AddText(" %X",INVGetFrameCount()); }
    else if (strcmp(word,"CART") == 0) _Cartridge();
    else if (strcmp(word,"GETCART") == 0) _GetCartridge();
    else if (strcmp(word,"MENU") == 0) _Menu();
    else if (strcmp(word,"REGS") == 0) _Registers();
    else if (strcmp(word,"SETREG") == 0) _SetRegister();
    else if (strcmp(word,"PEEK") == 0) _Peek();
    else if (strcmp(word,"POKE") == 0) _Poke();
    else if (strcmp(word,"HOLD") == 0) _Hold();
    else if (strcmp(word,"ECS") == 0) _Setting(INVGetECS,INVSetECS);
    else if (strcmp(word,"VOICE") == 0) _Setting(INVGetVoice,INVSetVoice);
    else if (strcmp(word,"SKIP") == 0) _Setting(INVGetSkip,INVSetSkip);
    else if (strcmp(word,"RUN") == 0) _Run();
    else if (strcmp(word,"SPEED") == 0) _Speed();
    else if (strcmp(word,"STATS") == 0) _Statistics();
    else if (strcmp(word,"PROFILE") == 0) _Profile();
    else if (strcmp(word,"RESET") == 0) { INVReset();_Reply("OK"); }
    else if (strcmp(word,"PAUSE") == 0) { INVPause(true);INVDrawNextFrame();_Reply("OK"); }
    else if (strcmp(word,"RESUME") == 0) { INVPause(false);_Reply("OK"); }
    else if (_SharedCommand(word)) { }
    else _Error("unknown command",0);
    strcat(reply,"\n");
    COMSerialWriteBlock((const uint8_t *)reply,strlen(reply));
    if (strcmp(word,"BYE") == 0) { connected = false;COMSetLogging(true); }
}

/**
 * @brief      Do any commands that have come in, for up to 20ms.
 */
void CTLUpdate(void) {
    uint32_t start = COMClock();
    int c;
    while (COMClock() - start < TIME_SLICE_MS && (c = COMSerialRead()) >= 0) {
        if (c == '\n' || c == '\r') {
            command[commandLength] = '\0';
            if (commandLength > 0) {
                _Execute();
                lastCommand = COMClock();                                           // (Afterwards, as some take a while.)
            }
            commandLength = 0;
        } else if (commandLength < LINE_SIZE - 1) {
            command[commandLength++] = c;
        }
    }
    if (connected && COMClock() - lastCommand > TIMEOUT_MS) {                       // Gone quiet : the log back.
        connected = false;COMSetLogging(true);
    }
}
