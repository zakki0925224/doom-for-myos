#include <ctype.h>
#include <stdio.h>
#include <syscalls.h>
#include <window.h>

#include "doomgeneric.h"
#include "doomkeys.h"

static uint32_t init_ticks_ms = 0;
static component_descriptor* cdesc = NULL;
static unsigned char pressed_keys[256];  // key code -> doom key sent on press

#define KEYQUEUE_SIZE 16
#define TIMER_TICK_MS 10

static unsigned short s_keyQueue[KEYQUEUE_SIZE];
static unsigned int s_KeyQueueWriteIndex = 0;
static unsigned int s_KeyQueueReadIndex = 0;

static unsigned char convertToDoomKey(char key) {
    key = tolower(key);

    switch (key) {
        case '\n':
            return KEY_ENTER;
        case 'e':
            return KEY_ESCAPE;
        case 'a':
            return KEY_LEFTARROW;
        case 'd':
            return KEY_RIGHTARROW;
        case 'w':
            return KEY_UPARROW;
        case 's':
            return KEY_DOWNARROW;
        case ' ':
            return KEY_USE;
        case 'i':
            return KEY_FIRE;
        case 'o':
            return KEY_RSHIFT;
        default:
            return key;
    }
}

static unsigned char keyEventToDoomKey(const key_event* key) {
    switch (key->code) {
        case KEY_CODE_ESC:
            return KEY_ESCAPE;
        case KEY_CODE_ENTER:
            return KEY_ENTER;
        case KEY_CODE_TAB:
            return KEY_TAB;
        case KEY_CODE_BACKSPACE:
            return KEY_BACKSPACE;
        case KEY_CODE_SPACE:
            return KEY_USE;
        case KEY_CODE_CURSOR_UP:
            return KEY_UPARROW;
        case KEY_CODE_CURSOR_DOWN:
            return KEY_DOWNARROW;
        case KEY_CODE_CURSOR_LEFT:
            return KEY_LEFTARROW;
        case KEY_CODE_CURSOR_RIGHT:
            return KEY_RIGHTARROW;
        case KEY_CODE_LCTRL:
        case KEY_CODE_RCTRL:
            return KEY_FIRE;
        case KEY_CODE_LSHIFT:
        case KEY_CODE_RSHIFT:
            return KEY_RSHIFT;
        case KEY_CODE_LALT:
        case KEY_CODE_RALT:
            return KEY_LALT;
        case KEY_CODE_F1:
            return KEY_F1;
        case KEY_CODE_F2:
            return KEY_F2;
        case KEY_CODE_F3:
            return KEY_F3;
        case KEY_CODE_F4:
            return KEY_F4;
        case KEY_CODE_F5:
            return KEY_F5;
        case KEY_CODE_F6:
            return KEY_F6;
        case KEY_CODE_F7:
            return KEY_F7;
        case KEY_CODE_F8:
            return KEY_F8;
        case KEY_CODE_F9:
            return KEY_F9;
        case KEY_CODE_F10:
            return KEY_F10;
        case KEY_CODE_F11:
            return KEY_F11;
        case KEY_CODE_F12:
            return KEY_F12;
        default:
            break;
    }

    if (key->c > 0 && key->c < 0x80) {
        return convertToDoomKey((char)key->c);
    }
    return 0;
}

static void addKeyToQueue(int pressed, unsigned char doomKey) {
    unsigned short keyData = (pressed << 8) | doomKey;

    s_keyQueue[s_KeyQueueWriteIndex] = keyData;
    s_KeyQueueWriteIndex++;
    s_KeyQueueWriteIndex %= KEYQUEUE_SIZE;
}

void DG_Init() {
    // tick
    init_ticks_ms = (uint32_t)sys_uptime();

    // window
    cdesc = create_component_window("DOOM", 0, 0, DOOMGENERIC_RESX + 8, DOOMGENERIC_RESY + 30);
    if (cdesc == NULL) {
        printf("Failed to create window\n");
        return;
    }

    if (create_component_image(cdesc, DOOMGENERIC_RESX, DOOMGENERIC_RESY, PIXEL_FORMAT_BGRA, (char*)DG_ScreenBuffer) == NULL) {
        printf("Failed to add image to window\n");
        return;
    }
}

static void handleKey(const key_event* key) {
    unsigned char code = key->code & 0xff;

    if (key->pressed) {
        unsigned char doomKey = keyEventToDoomKey(key);
        if (doomKey == 0) {
            return;
        }
        pressed_keys[code] = doomKey;
        addKeyToQueue(1, doomKey);
    } else if (pressed_keys[code] != 0) {
        addKeyToQueue(0, pressed_keys[code]);
        pressed_keys[code] = 0;
    }
}

void DG_DrawFrame() {
    wm_event event;
    while (get_window_event(&event) == 1) {
        switch (event.type) {
            case WM_EVENT_CLOSE:
                exit(0);
                break;
            case WM_EVENT_KEY:
                handleKey(&event.key);
                break;
            default:
                break;
        }
    }
}

void DG_SleepMs(uint32_t ms) {
    if (ms < TIMER_TICK_MS) {
        sys_yield();
        return;
    }

    sys_sleep(ms);
}

uint32_t DG_GetTicksMs() {
    return (uint32_t)sys_uptime() - init_ticks_ms;
}

int DG_GetKey(int* pressed, unsigned char* doomKey) {
    if (s_KeyQueueReadIndex == s_KeyQueueWriteIndex)
        return 0;

    unsigned short keyData = s_keyQueue[s_KeyQueueReadIndex];
    s_KeyQueueReadIndex++;
    s_KeyQueueReadIndex %= KEYQUEUE_SIZE;

    *pressed = keyData >> 8;
    *doomKey = keyData & 0xff;

    return 1;
}

void DG_SetWindowTitle(const char* title) {
}

int main(int argc, char** argv) {
    doomgeneric_Create(argc, argv);

    while (1)
        doomgeneric_Tick();

    return 0;
}
